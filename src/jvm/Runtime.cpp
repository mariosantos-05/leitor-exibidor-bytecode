#include "jvm/Runtime.hpp"

#include <cstring>
#include <map>

#include "jvm/MethodArea.hpp"

// Classes sintéticas usadas na criação de Strings/StringBuilders.
namespace {
ClassRuntime *g_stringClass = nullptr;      ///< ClassRuntime de java/lang/String.
ClassRuntime *g_sbClass = nullptr;          ///< ClassRuntime de java/lang/StringBuilder.
ClassRuntime *g_arrayClass = nullptr;       ///< ClassRuntime de java/lang/Object (classe dos arrays).
std::map<std::string, Ref> g_interned;      ///< Tabela de interning de literais.
std::map<std::string, Ref> g_classObjs;     ///< Objetos-classe internados (ldc/getClass).
} // namespace

/**
 * @brief  Registra as ClassRuntime sintéticas usadas para criar Strings.
 * @details Guarda ponteiros globais para que internString/newString possam
 *          preencher o campo `cls` dos objetos criados.
 */
void runtimeSetStringClasses(ClassRuntime *stringClass, ClassRuntime *sbClass) {
    g_stringClass = stringClass;
    g_sbClass = sbClass;
}

/**
 * @brief  Registra a classe dos arrays (java/lang/Object).
 * @details Chamada na inicialização do interpretador; o construtor de
 *          Array usa este ponteiro para que invokevirtual/invokeinterface
 *          despachem os métodos de Object em receptores array.
 */
void runtimeSetArrayClass(ClassRuntime *arrayClass) {
    g_arrayClass = arrayClass;
}

/**
 * @brief  Cria (ou recupera) a string internada correspondente ao literal.
 * @details Consulta a tabela de interning; se o literal ainda não existe,
 *          cria uma JString e registra o Ref. Literais iguais compartilham
 *          o mesmo objeto, como no pool de strings da JVM real.
 * @return     Ref da JString internada.
 */
Ref internString(const std::string &value) {
    std::map<std::string, Ref>::const_iterator it = g_interned.find(value);
    if (it != g_interned.end()) {
        return it->second;
    }
    const Ref r = toRef(new JString(g_stringClass, value));
    g_interned[value] = r;
    return r;
}

/**
 * @brief  Cria uma string sintética NÃO internada (runtime).
 * @details Usada por concat, valueOf, toString e afins: cada chamada
 *          devolve um objeto novo, como na JVM.
 * @return     Ref da nova JString.
 */
Ref newString(const std::string &value) {
    return toRef(new JString(g_stringClass, value));
}

/**
 * @brief  Cria um StringBuilder/StringBuffer sintético com valor inicial.
 * @return     Ref da nova JStringBuilder.
 */
Ref newStringBuilder(ClassRuntime *cls, const std::string &value) {
    return toRef(new JStringBuilder(cls, value));
}

/**
 * @brief  Cria (ou recupera) o objeto-classe internado do nome dado.
 * @details Mesma semântica da JVM real: getClass() e ldc de classe
 *          devolvem o MESMO objeto para o mesmo tipo.
 */
Ref classObject(ClassRuntime *classClass, const std::string &name) {
    std::map<std::string, Ref>::const_iterator it = g_classObjs.find(name);
    if (it != g_classObjs.end()) {
        return it->second;
    }
    const Ref r = toRef(new ClassObj(classClass, name));
    g_classObjs[name] = r;
    return r;
}

/**
 * @brief  Constrói o array com `data` zerado no tamanho adequado.
 * @details O vetor data é criado com length * arrayElemSize(elemType)
 *          bytes já zerados (std::vector<uint8_t> inicializa com 0).
 *          A classe do array é java/lang/Object (injetada pelo setter):
 *          checkcast/instanceof tratam arrays pelo elemType ANTES da
 *          classe, então o cls só afeta o despacho dos métodos de Object.
 */
Array::Array(char et, const std::string &ec, int32_t len)
    : HeapObj(HK_ARRAY, g_arrayClass), elemType(et), elemClass(ec), length(len),
      data(static_cast<std::size_t>(len > 0 ? len : 0) * arrayElemSize(et), 0) {
}

/**
 * @brief  Devolve o tamanho em bytes de um elemento do tipo dado.
 * @details boolean/byte = 1, char/short = 2, int/float/ref = 4,
 *          long/double = 8.
 * @return     Tamanho em bytes do elemento.
 */
std::size_t arrayElemSize(char elemType) {
    switch (elemType) {
        case 'Z':
        case 'B':
            return 1;
        case 'C':
        case 'S':
            return 2;
        case 'J':
        case 'D':
            return 8;
        default: // 'I', 'F', 'L', '['
            return 4;
    }
}

/*
 * Os acessos abaixo leem/escrevem `data` no endereçamento nativo
 * (little-endian na máquina) usando memcpy — o layout é interno da JVM
 * do projeto, não precisa casar com o formato de memória da JVM real.
 */

/**
 * @brief  Lê elemento byte/boolean com extensão de sinal.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor estendido para int8_t.
 */
int8_t arrayGetB(const Array &a, int32_t i) {
    return static_cast<int8_t>(a.data[static_cast<std::size_t>(i)]);
}

/**
 * @brief  Lê elemento char com extensão zero.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor uint16_t do char.
 */
uint16_t arrayGetC(const Array &a, int32_t i) {
    uint16_t v = 0;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 2], 2);
    return v;
}

/**
 * @brief  Lê elemento short com extensão de sinal.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor estendido para int16_t.
 */
int16_t arrayGetS(const Array &a, int32_t i) {
    int16_t v = 0;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 2], 2);
    return v;
}

/**
 * @brief  Lê elemento int.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor int32_t.
 */
int32_t arrayGetI(const Array &a, int32_t i) {
    int32_t v = 0;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 4], 4);
    return v;
}

/**
 * @brief  Lê elemento float.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor float.
 */
float arrayGetF(const Array &a, int32_t i) {
    float v = 0.0f;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 4], 4);
    return v;
}

/**
 * @brief  Lê elemento long.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor int64_t.
 */
int64_t arrayGetJ(const Array &a, int32_t i) {
    int64_t v = 0;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 8], 8);
    return v;
}

/**
 * @brief  Lê elemento double.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Valor double.
 */
double arrayGetD(const Array &a, int32_t i) {
    double v = 0.0;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 8], 8);
    return v;
}

/**
 * @brief  Lê referência (4 bytes) de array de objetos/arrays.
 * @param[in] a  Array de origem.
 * @param[in] i  Índice do elemento (pressuposto válido).
 * @return     Ref armazenada no elemento.
 */
Ref arrayGetRef(const Array &a, int32_t i) {
    Ref v = 0;
    std::memcpy(&v, &a.data[static_cast<std::size_t>(i) * 4], 4);
    return v;
}

/**
 * @brief  Escreve elemento byte/boolean.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar (truncado para 8 bits).
 */
void arraySetB(Array &a, int32_t i, int8_t v) {
    a.data[static_cast<std::size_t>(i)] = static_cast<uint8_t>(v);
}

/**
 * @brief  Escreve elemento char.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar (16 bits).
 */
void arraySetC(Array &a, int32_t i, uint16_t v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 2], &v, 2);
}

/**
 * @brief  Escreve elemento short.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar (16 bits).
 */
void arraySetS(Array &a, int32_t i, int16_t v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 2], &v, 2);
}

/**
 * @brief  Escreve elemento int.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar (32 bits).
 */
void arraySetI(Array &a, int32_t i, int32_t v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 4], &v, 4);
}

/**
 * @brief  Escreve elemento float.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar.
 */
void arraySetF(Array &a, int32_t i, float v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 4], &v, 4);
}

/**
 * @brief  Escreve elemento long.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar (64 bits).
 */
void arraySetJ(Array &a, int32_t i, int64_t v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 8], &v, 8);
}

/**
 * @brief  Escreve elemento double.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Valor a gravar (64 bits).
 */
void arraySetD(Array &a, int32_t i, double v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 8], &v, 8);
}

/**
 * @brief  Escreve referência (4 bytes) em array de objetos/arrays.
 * @param[in,out] a  Array de destino.
 * @param[in] i  Índice do elemento.
 * @param[in] v  Ref a gravar.
 */
void arraySetRef(Array &a, int32_t i, Ref v) {
    std::memcpy(&a.data[static_cast<std::size_t>(i) * 4], &v, 4);
}
