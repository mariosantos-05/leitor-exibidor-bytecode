#include "jvm/Interpreter.hpp"

/*
 * Instructions_Compare.cpp
 * Comparações de categoria 2 e de referências.
 *
 * lcmp devolve -1/0/1. fcmpl/fcmpg (e dcmpl/dcmpg) diferem apenas no
 * tratamento de NaN: l devolve -1, g devolve +1.
 */

/**
 * @brief  Executa lcmp: compara dois longs, empilha -1/0/1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lcmp(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushInt(v1 < v2 ? -1 : (v1 > v2 ? 1 : 0));
}

/**
 * @brief  Compara dois floats com a política de NaN dada.
 * @param[in,out] f      Frame corrente.
 * @param[in] nanResult  -1 (fcmpl) ou +1 (fcmpg) quando há NaN.
 */
static void floatCompare(Interpreter &vm, Frame &f, int nanResult) {
    (void)vm;
    const float v2 = f.popFloat();
    const float v1 = f.popFloat();
    if (v1 != v1 || v2 != v2) { // NaN em qualquer lado
        f.pushInt(nanResult);
        return;
    }
    f.pushInt(v1 < v2 ? -1 : (v1 > v2 ? 1 : 0));
}

/**
 * @brief  Executa fcmpl: compara floats; NaN → -1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fcmpl(Frame &f) {
    floatCompare(*this, f, -1);
}

/**
 * @brief  Executa fcmpg: compara floats; NaN → +1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fcmpg(Frame &f) {
    floatCompare(*this, f, 1);
}

/**
 * @brief  Compara dois doubles com a política de NaN dada.
 * @param[in,out] f      Frame corrente.
 * @param[in] nanResult  -1 (dcmpl) ou +1 (dcmpg) quando há NaN.
 */
static void doubleCompare(Frame &f, int nanResult) {
    const double v2 = f.popDouble();
    const double v1 = f.popDouble();
    if (v1 != v1 || v2 != v2) { // NaN em qualquer lado
        f.pushInt(nanResult);
        return;
    }
    f.pushInt(v1 < v2 ? -1 : (v1 > v2 ? 1 : 0));
}

/**
 * @brief  Executa dcmpl: compara doubles; NaN → -1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dcmpl(Frame &f) {
    doubleCompare(f, -1);
}

/**
 * @brief  Executa dcmpg: compara doubles; NaN → +1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dcmpg(Frame &f) {
    doubleCompare(f, 1);
}
