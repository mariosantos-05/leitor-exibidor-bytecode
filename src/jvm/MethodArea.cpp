#include "jvm/MethodArea.hpp"

#include <stdexcept>

#include "jvm/Frame.hpp"
#include "jvm/Interpreter.hpp"
#include "jvm/Runtime.hpp"

/**
 * @brief  Cria a área apontando para o diretório do classpath.
 * @details Apenas guarda o diretório; as classes são carregadas sob
 *          demanda por load().
 */
MethodArea::MethodArea(const std::string &classpathDir)
    : dir_(classpathDir) {}

/**
 * @brief  Devolve uma classe já carregada, ou nullptr.
 * @param[in] className  Nome interno da classe.
 * @return     ClassRuntime registrada, ou nullptr.
 */
ClassRuntime *MethodArea::findLoaded(const std::string &className) {
    std::map<std::string, ClassRuntime *>::const_iterator it = classes_.find(className);
    return it == classes_.end() ? nullptr : it->second;
}

/**
 * @brief  Registra uma classe sintética criada por Natives.cpp.
 * @details Insere na tabela interna, substituindo uma entrada anterior
 *          se houver (não ocorre na prática: o registro é feito uma vez).
 * @return     O próprio ponteiro registrado.
 */
ClassRuntime *MethodArea::registerSynthetic(ClassRuntime *c) {
    classes_[c->name] = c;
    return c;
}

/**
 * @brief  Carrega (ou recupera) uma classe pelo nome interno.
 *
 * @details Algoritmo: se já está registrada, devolve. Se o nome começa
 *          com "java/", cria uma classe sintética vazia (superclasse
 *          java/lang/Object) — as sintéticas "de verdade" (String,
 *          StringBuilder, exceções etc.) já foram registradas antes por
 *          Natives::registerAll. Caso contrário, lê `<dir>/<nome>.class`
 *          com ClassReader, carrega a superclasse primeiro (recursão),
 *          registra as interfaces e calcula o layout de campos.
 *
 * @return     ClassRuntime da classe carregada.
 * @throws std::runtime_error se o arquivo não existir ou for inválido.
 */
ClassRuntime *MethodArea::load(const std::string &className) {
    ClassRuntime *cached = findLoaded(className);
    if (cached != nullptr) {
        return cached;
    }

    if (className.rfind("java/", 0) == 0) {
        // Classe da API não simulada: sintética vazia. Qualquer método
        // chamado nela cairá no erro "nativa nao suportada".
        ClassRuntime *c = new ClassRuntime();
        c->name = className;
        c->synthetic = true;
        c->initialized = true;
        if (className != "java/lang/Object") {
            c->super = load("java/lang/Object");
        }
        return registerSynthetic(c);
    }

    const std::string path = dir_ + "/" + className + ".class";
    ClassReader reader;
    ClassFile *cf = new ClassFile();
    try {
        *cf = reader.readFile(path);
    } catch (const std::exception &) {
        delete cf;
        throw std::runtime_error("Erro: classe nao encontrada ou invalida: " + path);
    }

    ClassRuntime *c = new ClassRuntime();
    c->name = className;
    c->cf = cf;

    // Superclasse primeiro (java/lang/Object é sintética).
    if (cf->super_class != 0) {
        c->super = load(cf->superClassName());
    }

    // Interfaces declaradas (nomes internos).
    for (std::size_t i = 0; i < cf->interfaces.size(); ++i) {
        c->interfaceNames.push_back(cf->constant_pool.className(cf->interfaces[i]));
    }

    layoutFields(c);
    return registerSynthetic(c);
}

/**
 * @brief  Calcula o layout de campos de uma classe lida do disco.
 *
 * @details Algoritmo: percorre os campos do ClassFile na ordem de
 *          declaração. Campos static recebem slotIndex a partir de 0 no
 *          vetor `statics`; campos de instância recebem slotIndex a
 *          partir de instanceSlotBase (total herdado). long/double
 *          consomem 2 slots. Por fim, aplica os atributos ConstantValue
 *          dos campos static (preparação, antes do `<clinit>`).
 *
 */
void MethodArea::layoutFields(ClassRuntime *c) {
    const ClassFile &cf = *c->cf;
    int staticSlot = 0;
    int instSlot = c->super != nullptr ? c->super->instanceSlotCount : 0;
    c->instanceSlotBase = instSlot;

    for (std::size_t i = 0; i < cf.fields.size(); ++i) {
        const FieldInfo &fi = cf.fields[i];
        FieldSlotInfo slot;
        slot.name = cf.constant_pool.utf8(fi.name_index);
        slot.descriptor = cf.constant_pool.utf8(fi.descriptor_index);
        slot.isStatic = (fi.access_flags & 0x0008) != 0;
        const int width = (slot.descriptor == "J" || slot.descriptor == "D") ? 2 : 1;
        slot.slotIndex = slot.isStatic ? staticSlot : instSlot;
        if (slot.isStatic) {
            staticSlot += width;
        } else {
            instSlot += width;
        }
        c->ownFields.push_back(slot);
    }

    c->instanceSlotCount = instSlot;
    c->statics.assign(static_cast<std::size_t>(staticSlot), 0);

    // Preparação: ConstantValue de campos static final (javac emite para
    // constantes primitivas e String inicializadas com literais).
    for (std::size_t i = 0; i < cf.fields.size(); ++i) {
        const FieldInfo &fi = cf.fields[i];
        if (!(fi.access_flags & 0x0008) || !(fi.access_flags & 0x0010)) {
            continue; // Só static final.
        }
        for (std::size_t a = 0; a < fi.attributes.size(); ++a) {
            const AttributeInfo &attr = fi.attributes[a];
            if (cf.constant_pool.utf8(attr.name_index) != "ConstantValue" ||
                attr.info.size() < 2) {
                continue;
            }
            const u2 cpIndex = static_cast<u2>((attr.info[0] << 8) | attr.info[1]);
            const FieldSlotInfo *slot = nullptr;
            for (std::size_t f = 0; f < c->ownFields.size(); ++f) {
                if (c->ownFields[f].isStatic &&
                    c->ownFields[f].name == cf.constant_pool.utf8(fi.name_index)) {
                    slot = &c->ownFields[f];
                    break;
                }
            }
            if (slot == nullptr) {
                continue;
            }
            const CpInfo &entry = cf.constant_pool.at(cpIndex);
            switch (entry.tag) {
                case 3: // Integer
                    c->statics[static_cast<std::size_t>(slot->slotIndex)] =
                        static_cast<Slot>(static_cast<uint32_t>(cf.constant_pool.getInt(cpIndex)));
                    break;
                case 4: // Float
                    c->statics[static_cast<std::size_t>(slot->slotIndex)] =
                        floatToSlot(cf.constant_pool.getFloat(cpIndex));
                    break;
                case 5: { // Long (2 slots)
                    Slot hi = 0, lo = 0;
                    longToSlots(cf.constant_pool.getLong(cpIndex), hi, lo);
                    c->statics[static_cast<std::size_t>(slot->slotIndex)] = hi;
                    c->statics[static_cast<std::size_t>(slot->slotIndex) + 1] = lo;
                    break;
                }
                case 6: { // Double (2 slots)
                    Slot hi = 0, lo = 0;
                    doubleToSlots(cf.constant_pool.getDouble(cpIndex), hi, lo);
                    c->statics[static_cast<std::size_t>(slot->slotIndex)] = hi;
                    c->statics[static_cast<std::size_t>(slot->slotIndex) + 1] = lo;
                    break;
                }
                case 8: // String (internada, para == funcionar)
                    c->statics[static_cast<std::size_t>(slot->slotIndex)] =
                        internString(cf.constant_pool.utf8(entry.index1));
                    break;
                default:
                    break;
            }
        }
    }
}

/**
 * @brief  Executa `<clinit>` da superclasse e depois da classe, uma vez.
 *
 * @details Algoritmo: se já inicializada, retorna. Marca initialized
 *          ANTES de executar (evita loop em `<clinit>` recursivo).
 *          Inicializa a superclasse primeiro e então roda o `<clinit>`
 *          ()V da própria classe, se existir, via Interpreter::invokeMethod.
 *
 */
void MethodArea::ensureInitialized(ClassRuntime *c, Interpreter &vm) {
    if (c == nullptr || c->initialized) {
        return;
    }
    c->initialized = true;
    ensureInitialized(c->super, vm);
    if (c->cf == nullptr) {
        return;
    }
    const ClassFile &cf = *c->cf;
    for (std::size_t i = 0; i < cf.methods.size(); ++i) {
        const MethodInfo &m = cf.methods[i];
        if (cf.constant_pool.utf8(m.name_index) == "<clinit>" &&
            cf.constant_pool.utf8(m.descriptor_index) == "()V") {
            std::vector<Slot> noArgs;
            vm.invokeMethod(c, &m, noArgs);
            return;
        }
    }
}

namespace {
/**
 * @brief  Busca nome:desc numa interface e nas superinterfaces dela.
 * @details Métodos default (Java 8) têm Code no ClassFile da interface;
 *          interfaces sintéticas podem ter nativas. A busca é em
 *          profundidade: a própria interface antes das superinterfaces
 *          (o default mais específico sombreia o herdado). O vetor
 *          `visited` evita revisitar interfaces em grafos com losango.
 * @return     Resolução; owner == nullptr se não achou.
 */
MethodRef findInterfaceMethod(MethodArea *area, ClassRuntime *iface,
                              const std::string &name, const std::string &desc,
                              std::vector<std::string> &visited) {
    MethodRef result;
    if (iface == nullptr) {
        return result;
    }
    for (std::size_t i = 0; i < visited.size(); ++i) {
        if (visited[i] == iface->name) {
            return result;
        }
    }
    visited.push_back(iface->name);
    if (iface->cf != nullptr) {
        const ClassFile &cf = *iface->cf;
        for (std::size_t i = 0; i < cf.methods.size(); ++i) {
            const MethodInfo &m = cf.methods[i];
            if (cf.constant_pool.utf8(m.name_index) == name &&
                cf.constant_pool.utf8(m.descriptor_index) == desc) {
                result.info = &m;
                result.owner = iface;
                result.native = nullptr;
                return result;
            }
        }
    }
    std::map<std::string, NativeFn>::const_iterator it =
        iface->nativeMethods.find(name + ":" + desc);
    if (it != iface->nativeMethods.end()) {
        result.info = nullptr;
        result.owner = iface;
        result.native = it->second;
        return result;
    }
    for (std::size_t i = 0; i < iface->interfaceNames.size(); ++i) {
        result = findInterfaceMethod(area, area->load(iface->interfaceNames[i]),
                                     name, desc, visited);
        if (result.owner != nullptr) {
            return result;
        }
    }
    return result;
}
} // namespace

/**
 * @brief  Resolve um método por nome e descritor subindo a hierarquia.
 *
 * @details Algoritmo: para cada classe da cadeia (começando em c), percorre
 *          os métodos do ClassFile comparando nome e descritor; se não
 *          achar, consulta o mapa de nativas da classe. Devolve a primeira
 *          ocorrência encontrada (o método da subclasse sombreia o da
 *          superclasse — base do polimorfismo). Se a cadeia inteira não
 *          achou, procura nos métodos DEFAULT das superinterfaces de cada
 *          classe da cadeia, recursivamente (Java 8): métodos de classe
 *          sombreiam defaults, e defaults mais específicos sombreiam os
 *          herdados. Métodos STATIC de interface são achados na fase da
 *          cadeia (a interface é uma classe como qualquer outra para o
 *          invokestatic).
 *
 * @return     Resolução; owner == nullptr significa não encontrado.
 */
MethodRef MethodArea::resolveMethod(ClassRuntime *c, const std::string &name,
                                    const std::string &desc) {
    MethodRef result;
    for (ClassRuntime *k = c; k != nullptr; k = k->super) {
        if (k->cf != nullptr) {
            const ClassFile &cf = *k->cf;
            for (std::size_t i = 0; i < cf.methods.size(); ++i) {
                const MethodInfo &m = cf.methods[i];
                if (cf.constant_pool.utf8(m.name_index) == name &&
                    cf.constant_pool.utf8(m.descriptor_index) == desc) {
                    result.info = &m;
                    result.owner = k;
                    result.native = nullptr;
                    return result;
                }
            }
        }
        std::map<std::string, NativeFn>::const_iterator it =
            k->nativeMethods.find(name + ":" + desc);
        if (it != k->nativeMethods.end()) {
            result.info = nullptr;
            result.owner = k;
            result.native = it->second;
            return result;
        }
    }
    // Java 8: métodos default das superinterfaces (a classe sombreia o default).
    std::vector<std::string> visited;
    for (ClassRuntime *k = c; k != nullptr; k = k->super) {
        for (std::size_t i = 0; i < k->interfaceNames.size(); ++i) {
            result = findInterfaceMethod(this, load(k->interfaceNames[i]),
                                         name, desc, visited);
            if (result.owner != nullptr) {
                return result;
            }
        }
    }
    return result;
}

/**
 * @brief  Resolve um campo por nome e descritor subindo a hierarquia.
 *
 * @details Algoritmo: para cada classe da cadeia, procura o campo em
 *          ownFields por nome E descritor. O slotIndex devolvido é o
 *          absoluto definido pelo dono — campos herdados não são copiados.
 *
 * @return     Descrição do campo, ou nullptr se não encontrado.
 */
const FieldSlotInfo *MethodArea::findField(ClassRuntime *c, const std::string &name,
                                           const std::string &desc, ClassRuntime **owner) {
    for (ClassRuntime *k = c; k != nullptr; k = k->super) {
        for (std::size_t i = 0; i < k->ownFields.size(); ++i) {
            if (k->ownFields[i].name == name && k->ownFields[i].descriptor == desc) {
                *owner = k;
                return &k->ownFields[i];
            }
        }
    }
    *owner = nullptr;
    return nullptr;
}

/**
 * @brief  Verifica se a classe é subclasse (ou implementadora) do alvo.
 *
 * @details Algoritmo: sobe a cadeia de superclasses; em cada nível,
 *          compara o nome da classe e consulta as interfaces declaradas
 *          (recursivamente) contra o alvo.
 *
 * @return     true se c é do alvo, subclasse ou implementadora.
 */
bool MethodArea::isSubclassOf(ClassRuntime *c, const std::string &targetName) {
    for (ClassRuntime *k = c; k != nullptr; k = k->super) {
        if (k->name == targetName) {
            return true;
        }
        if (implementsInterface(k, targetName)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief  Confere se a classe implementa o alvo (direta ou indiretamente).
 *
 * @details Algoritmo: percorre as interfaces declaradas; se o nome casa,
 *          devolve true; senão carrega a interface e desce na cadeia de
 *          interfaces dela (interface pode estender interface).
 *
 * @return     true se alguma interface (ou ancestral dela) é o alvo.
 */
bool MethodArea::implementsInterface(ClassRuntime *k, const std::string &targetName) {
    for (std::size_t i = 0; i < k->interfaceNames.size(); ++i) {
        const std::string &iname = k->interfaceNames[i];
        if (iname == targetName) {
            return true;
        }
        ClassRuntime *ic = load(iname);
        if (ic != nullptr && implementsInterface(ic, targetName)) {
            return true;
        }
    }
    return false;
}
