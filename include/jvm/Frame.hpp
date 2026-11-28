#pragma once

#include "bytecode_viewer/ClassStructures.hpp"
#include "bytecode_viewer/ConstantPool.hpp"

#include <vector>

#include "jvm/Value.hpp"

struct ClassRuntime; // Definida em MethodArea.hpp
struct MethodInfo;   // Definida em ClassStructures.hpp (redeclarada por clareza)

/*
 * Frame.hpp
 * Frame de execução de um método Java.
 *
 * Conforme a diretriz do professor, o frame contém apenas: vetor de
 * variáveis locais (tamanho max_locals), pilha de operandos (tamanho
 * max_stack), ponteiro para o constant pool da classe, PC e ponteiro para
 * o CodeAttribute do método em execução (sem copiar o bytecode). Os
 * tamanhos nunca são fixos: vêm do atributo Code de cada método.
 */

/**
 * @brief  Estado de execução de um método Java ativo.
 *
 * @details Um frame é criado a cada invocação de método e destruído no
 *          return. As variáveis locais recebem `this` (métodos de
 *          instância) seguido dos argumentos; a pilha de operandos começa
 *          vazia. `opPc` guarda o pc da instrução em despacho, usado pela
 *          busca de handlers de exceção (a JVM define os ranges da
 *          exception_table em relação ao pc da instrução que falhou).
 */
struct Frame {
    std::vector<Slot> locals;          ///< Variáveis locais (size == max_locals).
    std::vector<Slot> stack;           ///< Pilha de operandos (reserve(max_stack)).
    const ConstantPool *cp;            ///< Constant pool da classe dona do método.
    const CodeAttribute *code;         ///< Atributo Code apontado (sem cópia do bytecode).
    const MethodInfo *method;          ///< Método em execução (para mensagens de erro).
    ClassRuntime *cls;                 ///< Classe dona do método.
    u4 pc;                             ///< Contador de programa (índice no vetor code).
    u4 opPc;                           ///< pc da instrução em despacho (para exceções).

    /**
     * @brief  Constrói um frame vazio; campos são preenchidos pelo interpretador.
     */
    Frame()
        : cp(nullptr), code(nullptr), method(nullptr), cls(nullptr), pc(0), opPc(0) {}

    /** Empilha um slot cru na pilha de operandos. */
    void push(Slot v) { stack.push_back(v); }

    /** Desempilha um slot cru da pilha de operandos. */
    Slot pop() { Slot v = stack.back(); stack.pop_back(); return v; }

    /** Empilha um int (categoria 1) como um slot. */
    void pushInt(int32_t v) { push(static_cast<Slot>(static_cast<uint32_t>(v))); }

    /** Desempilha um int (categoria 1) de um slot. */
    int32_t popInt() { return static_cast<int32_t>(pop()); }

    /** Empilha um float (categoria 1) como um slot. */
    void pushFloat(float f) { push(floatToSlot(f)); }

    /** Desempilha um float (categoria 1) de um slot. */
    float popFloat() { return slotToFloat(pop()); }

    /** Empilha uma referência (categoria 1) como um slot. */
    void pushRef(Ref r) { push(r); }

    /** Desempilha uma referência (categoria 1) de um slot. */
    Ref popRef() { return pop(); }

    /** Empilha um long (categoria 2) em dois slots: primeiro hi, depois lo. */
    void pushLong(int64_t v) {
        Slot hi = 0, lo = 0;
        longToSlots(v, hi, lo);
        push(hi);
        push(lo);
    }

    /** Desempilha um long (categoria 2): primeiro lo, depois hi. */
    int64_t popLong() {
        Slot lo = pop();
        Slot hi = pop();
        return slotsToLong(hi, lo);
    }

    /** Empilha um double (categoria 2) em dois slots: primeiro hi, depois lo. */
    void pushDouble(double d) {
        Slot hi = 0, lo = 0;
        doubleToSlots(d, hi, lo);
        push(hi);
        push(lo);
    }

    /** Desempilha um double (categoria 2): primeiro lo, depois hi. */
    double popDouble() {
        Slot lo = pop();
        Slot hi = pop();
        return slotsToDouble(hi, lo);
    }
};
