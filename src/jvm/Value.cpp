#include "jvm/Value.hpp"

#include <cstring>
#include <map>
#include <vector>

/**
 * @brief  Converte um float nos bits do slot de 32 bits.
 * @details Usa memcpy para reinterpretar os bits sem violar o strict
 *          aliasing do C++.
 * @param[in] f  Valor float a ser empilhado.
 * @return     Os 32 bits do float reinterpretados como Slot.
 */
Slot floatToSlot(float f) {
    Slot s = 0;
    std::memcpy(&s, &f, sizeof(float));
    return s;
}

/**
 * @brief  Converte os bits de um slot de volta para float.
 * @param[in] s  Slot contendo os bits de um float.
 * @return     O valor float representado pelos bits do slot.
 */
float slotToFloat(Slot s) {
    float f = 0.0f;
    std::memcpy(&f, &s, sizeof(float));
    return f;
}

/**
 * @brief  Divide um long em dois slots (hi e lo).
 * @details hi recebe os bits 63..32 e lo os bits 31..0.
 * @param[in]  v   Valor long de 64 bits.
 * @param[out] hi  Recebe os 32 bits altos.
 * @param[out] lo  Recebe os 32 bits baixos.
 */
void longToSlots(int64_t v, Slot &hi, Slot &lo) {
    const uint64_t bits = static_cast<uint64_t>(v);
    hi = static_cast<Slot>(bits >> 32);
    lo = static_cast<Slot>(bits & 0xFFFFFFFFu);
}

/**
 * @brief  Monta um long a partir de dois slots.
 * @param[in] hi  Slot com os 32 bits altos.
 * @param[in] lo  Slot com os 32 bits baixos.
 * @return     O valor long reconstruído.
 */
int64_t slotsToLong(Slot hi, Slot lo) {
    const uint64_t bits = (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);
    return static_cast<int64_t>(bits);
}

/**
 * @brief  Divide um double em dois slots (hi e lo).
 * @details Os bits IEEE 754 do double são divididos como os de um long.
 * @param[in]  d   Valor double a ser empilhado.
 * @param[out] hi  Recebe os 32 bits altos.
 * @param[out] lo  Recebe os 32 bits baixos.
 */
void doubleToSlots(double d, Slot &hi, Slot &lo) {
    uint64_t bits = 0;
    std::memcpy(&bits, &d, sizeof(double));
    hi = static_cast<Slot>(bits >> 32);
    lo = static_cast<Slot>(bits & 0xFFFFFFFFu);
}

/**
 * @brief  Monta um double a partir de dois slots.
 * @param[in] hi  Slot com os 32 bits altos.
 * @param[in] lo  Slot com os 32 bits baixos.
 * @return     O valor double reconstruído.
 */
double slotsToDouble(Slot hi, Slot lo) {
    const uint64_t bits = (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);
    double d = 0.0;
    std::memcpy(&d, &bits, sizeof(double));
    return d;
}

// Tabela global de objetos: índice 0 reservado para null. Nunca é
// compactada nem liberada durante a execução (não há GC no projeto).
namespace {
std::vector<HeapObj *> g_objects;      ///< Objetos registrados; g_objects[0] == null.
std::map<HeapObj *, u4> g_refIndex;    ///< Mapa ponteiro -> índice, evita duplicar refs.
bool g_initialized = false;            ///< Inicialização preguiçosa do slot null.
} // namespace

/**
 * @brief  Registra um objeto na tabela global e devolve a referência.
 * @details Se o ponteiro já foi registrado, devolve o índice existente.
 *          Ponteiro nulo devolve 0 (null). A tabela nunca libera objetos,
 *          conforme a diretriz de simplificação do professor.
 * @param[in] p  Objeto alocado (HeapObj*).
 * @return     Ref (índice na tabela) que cabe em um slot de 32 bits.
 */
Ref toRef(HeapObj *p) {
    if (!g_initialized) {
        g_objects.push_back(nullptr); // Índice 0 reservado para null.
        g_initialized = true;
    }
    if (p == nullptr) {
        return 0;
    }
    std::map<HeapObj *, u4>::const_iterator it = g_refIndex.find(p);
    if (it != g_refIndex.end()) {
        return it->second;
    }
    g_objects.push_back(p);
    const u4 index = static_cast<u4>(g_objects.size() - 1);
    g_refIndex[p] = index;
    return index;
}

/**
 * @brief  Recupera o objeto apontado por uma referência.
 * @param[in] r  Referência Java (0 == null).
 * @return     O ponteiro registrado, ou nullptr para r == 0 ou índice inválido.
 */
HeapObj *fromRef(Ref r) {
    if (!g_initialized || r == 0 || r >= g_objects.size()) {
        return nullptr;
    }
    return g_objects[r];
}

/**
 * @brief  Conta quantos slots um descritor de método usa para argumentos.
 * @details Percorre os tipos entre parênteses: J e D valem 2 slots; tipos
 *          de referência (L...; e [...) valem 1; primitivos de 32 bits valem 1.
 * @param[in] desc  Descritor no formato JVM, ex. "(IJLjava/lang/String;)V".
 * @return     Número de slots ocupados pelos argumentos (sem contar `this`).
 */
int argSlots(const std::string &desc) {
    int count = 0;
    std::size_t i = 0;
    // Localiza o início da lista de argumentos.
    while (i < desc.size() && desc[i] != '(') {
        ++i;
    }
    ++i; // Consome '('.
    while (i < desc.size() && desc[i] != ')') {
        const char c = desc[i];
        if (c == 'J' || c == 'D') {
            count += 2;
            ++i;
        } else if (c == 'L') {
            count += 1;
            while (i < desc.size() && desc[i] != ';') {
                ++i;
            }
            ++i; // Consome ';'.
        } else if (c == '[') {
            count += 1;
            while (i < desc.size() && desc[i] == '[') {
                ++i;
            }
            if (i < desc.size() && desc[i] == 'L') {
                while (i < desc.size() && desc[i] != ';') {
                    ++i;
                }
            }
            ++i; // Consome o tipo base (ou ';').
        } else {
            count += 1;
            ++i;
        }
    }
    return count;
}

/**
 * @brief  Conta quantos slots o valor de retorno de um descritor ocupa.
 * @param[in] desc  Descritor no formato JVM.
 * @return     0 para void, 1 para categoria 1, 2 para long/double.
 */
int returnSlots(const std::string &desc) {
    const char c = returnTypeChar(desc);
    if (c == 'V') {
        return 0;
    }
    if (c == 'J' || c == 'D') {
        return 2;
    }
    return 1;
}

/**
 * @brief  Extrai o caractere de tipo do retorno de um descritor.
 * @details O retorno começa logo após o ')' do descritor; para arrays
 *          devolve '[' e para classes devolve 'L'.
 * @param[in] desc  Descritor no formato JVM.
 * @return     'V', 'I', 'J', 'F', 'D', 'L' ou '['.
 */
char returnTypeChar(const std::string &desc) {
    std::size_t i = 0;
    while (i < desc.size() && desc[i] != ')') {
        ++i;
    }
    if (i >= desc.size()) {
        return 'V';
    }
    return desc[i + 1];
}
