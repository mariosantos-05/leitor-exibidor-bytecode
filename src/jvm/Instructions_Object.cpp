#include "jvm/Interpreter.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>

/*
 * Instructions_Object.cpp
 * Campos, objetos, casts e exceções.
 *
 * getstatic/putstatic acessam o vetor statics do DONO do campo (que pode
 * ser uma superclasse); getfield/putfield usam o slotIndex absoluto no
 * vetor fields do objeto. new aloca o objeto zerado (sem rodar `<init>` —
 * o invokespecial seguinte cuida disso). checkcast/instanceof usam
 * isInstance (classes, interfaces e arrays).
 */

/**
 * @brief  Resolve um Fieldref do constant pool (sem inicializar a classe).
 *
 * @details Algoritmo: lê a entrada Fieldref (classe + NameAndType),
 *          carrega a classe indicada e procura o campo por nome+descritor
 *          subindo a hierarquia. NÃO roda `<clinit>` aqui: a
 *          inicialização empilha frames e invalida a referência do
 *          frame corrente — os handlers chamam ensureInitialized no
 *          momento certo e re-adquirem o frame via frames_.back().
 *
 * @return     Descrição do campo (slotIndex/isStatic/descriptor).
 */
const FieldSlotInfo *Interpreter::resolveField(Frame &f, u2 index, ClassRuntime **owner) {
    const CpInfo &entry = f.cp->at(index);
    const std::string clsName = f.cp->className(entry.index1);
    const CpInfo &nat = f.cp->at(entry.index2);
    const std::string name = f.cp->utf8(nat.index1);
    const std::string desc = f.cp->utf8(nat.index2);

    ClassRuntime *cls = area_.load(clsName);
    const FieldSlotInfo *fs = area_.findField(cls, name, desc, owner);
    if (fs == nullptr) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: campo nao encontrado: %s.%s %s\n",
                     dottedName(clsName).c_str(), name.c_str(), desc.c_str());
        std::exit(4);
    }
    return fs;
}

/**
 * @brief  Empilha o valor de um campo a partir de um vetor de slots.
 * @details long/double ocupam dois slots: empilha hi e depois lo.
 */
void Interpreter::pushFieldValue(Frame &f, const std::vector<Slot> &vec,
                                const FieldSlotInfo *fs) {
    f.push(vec[static_cast<std::size_t>(fs->slotIndex)]);
    if (fs->descriptor == "J" || fs->descriptor == "D") {
        f.push(vec[static_cast<std::size_t>(fs->slotIndex) + 1]);
    }
}

/**
 * @brief  Desempilha o valor de um campo e grava no vetor de slots.
 * @details Para long/double desempilha lo e hi (ordem inversa da pilha).
 */
void Interpreter::popFieldValue(Frame &f, std::vector<Slot> &vec, const FieldSlotInfo *fs) {
    if (fs->descriptor == "J" || fs->descriptor == "D") {
        const Slot lo = f.pop();
        const Slot hi = f.pop();
        vec[static_cast<std::size_t>(fs->slotIndex)] = hi;
        vec[static_cast<std::size_t>(fs->slotIndex) + 1] = lo;
    } else {
        vec[static_cast<std::size_t>(fs->slotIndex)] = f.pop();
    }
}

/**
 * @brief  Executa getstatic: empilha o valor de um campo de classe.
 *
 * @details Algoritmo: resolve o Fieldref (inicializando a classe dona na
 *          primeira utilização ativa), confere que é static e empilha o
 *          valor do vetor statics do DONO (campos herdados ficam na mãe).
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::resolveField
 */
void Interpreter::op_getstatic(Frame &f) {
    const u2 index = readU2(f);
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = resolveField(f, index, &owner);
    if (!fs->isStatic) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: getstatic em campo nao estatico: %s.%s\n",
                     dottedName(owner->name).c_str(), fs->name.c_str());
        std::exit(4);
    }
    // Utilização ativa: roda <clinit> (pode realocar frames_ — re-adquire).
    area_.ensureInitialized(owner, *this);
    pushFieldValue(frames_.back(), owner->statics, fs);
}

/**
 * @brief  Executa putstatic: grava um campo de classe.
 *
 * @details Algoritmo: resolve o Fieldref, confere que é static e
 *          desempilha o valor (2 slots para long/double) para o vetor
 *          statics do dono.
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::resolveField
 */
void Interpreter::op_putstatic(Frame &f) {
    const u2 index = readU2(f);
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = resolveField(f, index, &owner);
    if (!fs->isStatic) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: putstatic em campo nao estatico: %s.%s\n",
                     dottedName(owner->name).c_str(), fs->name.c_str());
        std::exit(4);
    }
    // Desempilha o valor ANTES do <clinit> (que invalida o frame).
    const bool wide = fs->descriptor == "J" || fs->descriptor == "D";
    Slot hi = 0, lo = 0;
    if (wide) {
        lo = f.pop();
        hi = f.pop();
    } else {
        hi = f.pop();
    }
    area_.ensureInitialized(owner, *this);
    owner->statics[static_cast<std::size_t>(fs->slotIndex)] = hi;
    if (wide) {
        owner->statics[static_cast<std::size_t>(fs->slotIndex) + 1] = lo;
    }
}

/**
 * @brief  Executa getfield: empilha campo de instância.
 *
 * @details Algoritmo: resolve o Fieldref, desempilha a referência do
 *          objeto (null → NullPointerException) e empilha o valor do
 *          slotIndex absoluto no vetor fields do objeto.
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::resolveField
 */
void Interpreter::op_getfield(Frame &f) {
    const u2 index = readU2(f);
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = resolveField(f, index, &owner);
    if (fs->isStatic) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: getfield em campo estatico: %s.%s\n",
                     dottedName(owner->name).c_str(), fs->name.c_str());
        std::exit(4);
    }
    const Ref r = f.popRef();
    if (r == 0) {
        throwJava("java/lang/NullPointerException", "");
        return;
    }
    Object *obj = static_cast<Object *>(fromRef(r));
    pushFieldValue(f, obj->fields, fs);
}

/**
 * @brief  Executa putfield: grava campo de instância.
 *
 * @details Algoritmo: resolve o Fieldref, desempilha o VALOR primeiro
 *          (está no topo) e depois a referência do objeto (null →
 *          NullPointerException), gravando no slotIndex absoluto.
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::resolveField
 */
void Interpreter::op_putfield(Frame &f) {
    const u2 index = readU2(f);
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = resolveField(f, index, &owner);
    if (fs->isStatic) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: putfield em campo estatico: %s.%s\n",
                     dottedName(owner->name).c_str(), fs->name.c_str());
        std::exit(4);
    }
    // O valor está no topo; a referência está logo abaixo.
    const bool wide = fs->descriptor == "J" || fs->descriptor == "D";
    std::vector<Slot> value;
    if (wide) {
        value.push_back(f.pop()); // lo
        value.push_back(f.pop()); // hi
    } else {
        value.push_back(f.pop());
    }
    const Ref r = f.popRef();
    if (r == 0) {
        throwJava("java/lang/NullPointerException", "");
        return;
    }
    Object *obj = static_cast<Object *>(fromRef(r));
    if (wide) {
        obj->fields[static_cast<std::size_t>(fs->slotIndex)] = value[1];
        obj->fields[static_cast<std::size_t>(fs->slotIndex) + 1] = value[0];
    } else {
        obj->fields[static_cast<std::size_t>(fs->slotIndex)] = value[0];
    }
}

/**
 * @brief  Executa new: aloca objeto com campos zerados.
 *
 * @details Algoritmo: lê a classe, carrega e inicializa (utilização
 *          ativa), aloca Object com instanceSlotCount slots zerados e
 *          empilha a referência. O `<init>` NÃO roda aqui — o
 *          invokespecial seguinte cuida disso. StringBuilder e String
 *          sintéticas alocam as estruturas próprias (valor em C++).
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::op_invokespecial
 */
void Interpreter::op_new(Frame &f) {
    const u2 index = readU2(f);
    const std::string className = f.cp->className(index);
    ClassRuntime *c = area_.load(className);
    area_.ensureInitialized(c, *this);
    Ref r;
    if (className == "java/lang/StringBuilder" || className == "java/lang/StringBuffer") {
        r = newStringBuilder(c, "");
    } else if (className == "java/lang/String") {
        r = newString("");
    } else {
        r = toRef(new Object(c, c->instanceSlotCount));
    }
    // ensureInitialized pode ter realocado frames_ — re-adquire o frame.
    frames_.back().pushRef(r);
}

/**
 * @brief  Executa checkcast: confere o tipo sem desempilhar.
 *
 * @details Algoritmo: lê a classe alvo, espreita a referência (checkcast
 *          NÃO desempilha) e, se não é null e não é instância do alvo,
 *          lança ClassCastException com mensagem no formato da JVM 8.
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::isInstance
 */
void Interpreter::op_checkcast(Frame &f) {
    const u2 index = readU2(f);
    const std::string target = f.cp->className(index);
    const Ref r = f.stack.empty() ? 0 : f.stack.back();
    if (r == 0) {
        return; // null passa em qualquer cast.
    }
    if (!isInstance(r, target)) {
        HeapObj *obj = fromRef(r);
        std::string runtimeName;
        if (obj != nullptr && obj->kind == HK_ARRAY) {
            // Mensagem da JVM real usa o descritor do array ("[I").
            Array *a = static_cast<Array *>(obj);
            if (a->elemType == 'L') {
                runtimeName = "[L" + a->elemClass + ";";
            } else if (a->elemType == '[') {
                runtimeName = "[" + a->elemClass;
            } else {
                runtimeName = "[" + std::string(1, a->elemType);
            }
        } else if (obj != nullptr && obj->cls != nullptr) {
            runtimeName = dottedName(obj->cls->name);
        } else {
            runtimeName = "?";
        }
        const std::string targetText = target[0] == '[' ? target : dottedName(target);
        throwJava("java/lang/ClassCastException",
                  "class " + runtimeName + " cannot be cast to class " + targetText +
                      " (" + runtimeName + " and " + targetText +
                      " are in unnamed module of loader 'app')");
    }
}

/**
 * @brief  Executa instanceof: empilha 1/0 conforme o tipo.
 *
 * @details Algoritmo: lê a classe alvo, desempilha a referência e
 *          empilha 1 se for instância do alvo (null → 0).
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::isInstance
 */
void Interpreter::op_instanceof(Frame &f) {
    const u2 index = readU2(f);
    const std::string target = f.cp->className(index);
    const Ref r = f.popRef();
    f.pushInt(isInstance(r, target) ? 1 : 0);
}

/**
 * @brief  Executa athrow: lança a exceção Java do topo da pilha.
 *
 * @details Algoritmo: desempilha a referência (null → NullPointerException)
 *          e lança JavaException — o laço converte em desvio para o
 *          handler da exception_table ou em mensagem de não capturada.
 *
 * @param[in,out] f  Frame corrente.
 * @see Interpreter::handleException
 */
void Interpreter::op_athrow(Frame &f) {
    const Ref r = f.popRef();
    if (r == 0) {
        throwJava("java/lang/NullPointerException", "");
        return;
    }
    throw JavaException(r);
}

/**
 * @brief  Executa monitorenter: desempilha e não faz nada.
 * @details Threads estão fora do escopo; apenas confere a referência
 *          (null → NullPointerException, como na JVM real).
 * @param[in,out] f  Frame corrente.
 */
void Interpreter::op_monitorenter(Frame &f) {
    const Ref r = f.popRef();
    if (r == 0) {
        throwJava("java/lang/NullPointerException", "");
    }
}

/**
 * @brief  Executa monitorexit: desempilha e não faz nada.
 * @details Idêntico a monitorenter (no-op do projeto).
 * @param[in,out] f  Frame corrente.
 */
void Interpreter::op_monitorexit(Frame &f) {
    const Ref r = f.popRef();
    if (r == 0) {
        throwJava("java/lang/NullPointerException", "");
    }
}
