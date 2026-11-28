#include "jvm/Interpreter.hpp"

/*
 * Instructions_Stack.cpp
 * Manipulação da pilha de operandos.
 *
 * Todas as formas operam por SLOTS de 32 bits: com a pilha slot a slot,
 * as formas cat1/cat2 da especificação viram movimentos simples de slots
 * (dup2 = duplicar 2 slots, etc.).
 */

/**
 * @brief  Executa pop: descarta o slot do topo.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_pop(Frame &f) {
    f.pop();
}

/**
 * @brief  Executa pop2: descarta os dois slots do topo (categoria 2).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_pop2(Frame &f) {
    f.pop();
    f.pop();
}

/**
 * @brief  Executa dup: duplica o slot do topo.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dup(Frame &f) {
    const Slot v = f.stack.back();
    f.push(v);
}

/**
 * @brief  Executa dup_x1: duplica o topo e insere 2 posições abaixo.
 * @details ..., v2, v1 → ..., v1, v2, v1 (slots individuais).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dup_x1(Frame &f) {
    const Slot v1 = f.pop();
    const Slot v2 = f.pop();
    f.push(v1);
    f.push(v2);
    f.push(v1);
}

/**
 * @brief  Executa dup_x2: duplica o topo e insere 3 posições abaixo.
 * @details ..., v3, v2, v1 → ..., v1, v3, v2, v1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dup_x2(Frame &f) {
    const Slot v1 = f.pop();
    const Slot v2 = f.pop();
    const Slot v3 = f.pop();
    f.push(v1);
    f.push(v3);
    f.push(v2);
    f.push(v1);
}

/**
 * @brief  Executa dup2: duplica os dois slots do topo.
 * @details ..., v2, v1 → ..., v2, v1, v2, v1 (cobre valor de categoria 2
 *          ou dois de categoria 1).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dup2(Frame &f) {
    const Slot v1 = f.stack.back();
    const Slot v2 = f.stack[f.stack.size() - 2];
    f.push(v2);
    f.push(v1);
}

/**
 * @brief  Executa dup2_x1: duplica os 2 slots do topo 3 posições abaixo.
 * @details ..., v3, v2, v1 → ..., v2, v1, v3, v2, v1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dup2_x1(Frame &f) {
    const Slot v1 = f.pop();
    const Slot v2 = f.pop();
    const Slot v3 = f.pop();
    f.push(v2);
    f.push(v1);
    f.push(v3);
    f.push(v2);
    f.push(v1);
}

/**
 * @brief  Executa dup2_x2: duplica os 2 slots do topo 4 posições abaixo.
 * @details ..., v4, v3, v2, v1 → ..., v2, v1, v4, v3, v2, v1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dup2_x2(Frame &f) {
    const Slot v1 = f.pop();
    const Slot v2 = f.pop();
    const Slot v3 = f.pop();
    const Slot v4 = f.pop();
    f.push(v2);
    f.push(v1);
    f.push(v4);
    f.push(v3);
    f.push(v2);
    f.push(v1);
}

/**
 * @brief  Executa swap: troca os dois slots do topo.
 * @details ..., v2, v1 → ..., v1, v2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_swap(Frame &f) {
    const Slot v1 = f.pop();
    const Slot v2 = f.pop();
    f.push(v1);
    f.push(v2);
}
