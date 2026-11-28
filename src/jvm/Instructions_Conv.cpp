#include "jvm/Interpreter.hpp"

#include <cmath>
#include <cstdint>

/*
 * Instructions_Conv.cpp
 * Conversões entre tipos numéricos.
 *
 * float/double → int/long usam a saturação da JVM (NaN → 0, fora da
 * faixa → limites). i2b/i2c/i2s truncam com a extensão correta.
 */

// Saturação float/double -> int32 (recebe double para servir aos dois).
namespace {

/// Satura double para int32 como a JVM (NaN → 0, clamp nos extremos).
int32_t saturateToInt(double v) {
    const double d = v;
    if (std::isnan(d)) {
        return 0;
    }
    if (d >= 2147483647.0) {
        return INT32_MAX;
    }
    if (d <= -2147483648.0) {
        return INT32_MIN;
    }
    return static_cast<int32_t>(d);
}

/// Satura double para int64 como a JVM (NaN → 0, clamp nos extremos).
int64_t saturateToLong(double d) {
    if (std::isnan(d)) {
        return 0;
    }
    if (d >= 9223372036854775807.0) {
        return INT64_MAX;
    }
    if (d <= -9223372036854775808.0) {
        return INT64_MIN;
    }
    return static_cast<int64_t>(d);
}

} // namespace

/**
 * @brief  Executa i2l: converte int em long (extensão de sinal).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_i2l(Frame &f) {
    f.pushLong(static_cast<int64_t>(f.popInt()));
}

/**
 * @brief  Executa i2f: converte int em float.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_i2f(Frame &f) {
    f.pushFloat(static_cast<float>(f.popInt()));
}

/**
 * @brief  Executa i2d: converte int em double.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_i2d(Frame &f) {
    f.pushDouble(static_cast<double>(f.popInt()));
}

/**
 * @brief  Executa l2i: converte long em int (trunca 32 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_l2i(Frame &f) {
    f.pushInt(static_cast<int32_t>(static_cast<uint64_t>(f.popLong()) & 0xFFFFFFFFu));
}

/**
 * @brief  Executa l2f: converte long em float.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_l2f(Frame &f) {
    f.pushFloat(static_cast<float>(f.popLong()));
}

/**
 * @brief  Executa l2d: converte long em double.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_l2d(Frame &f) {
    f.pushDouble(static_cast<double>(f.popLong()));
}

/**
 * @brief  Executa f2i: converte float em int com saturação Java.
 * @details NaN → 0; fora da faixa → INT32_MAX/INT32_MIN.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_f2i(Frame &f) {
    const float v = f.popFloat();
    f.pushInt(saturateToInt(static_cast<double>(v)));
}

/**
 * @brief  Executa f2l: converte float em long com saturação Java.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_f2l(Frame &f) {
    const float v = f.popFloat();
    f.pushLong(saturateToLong(static_cast<double>(v)));
}

/**
 * @brief  Executa f2d: converte float em double.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_f2d(Frame &f) {
    f.pushDouble(static_cast<double>(f.popFloat()));
}

/**
 * @brief  Executa d2i: converte double em int com saturação Java.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_d2i(Frame &f) {
    f.pushInt(saturateToInt(f.popDouble()));
}

/**
 * @brief  Executa d2l: converte double em long com saturação Java.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_d2l(Frame &f) {
    f.pushLong(saturateToLong(f.popDouble()));
}

/**
 * @brief  Executa d2f: converte double em float (arredondamento IEEE).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_d2f(Frame &f) {
    f.pushFloat(static_cast<float>(f.popDouble()));
}

/**
 * @brief  Executa i2b: trunca int para byte com extensão de sinal.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_i2b(Frame &f) {
    f.pushInt(static_cast<int32_t>(static_cast<int8_t>(f.popInt())));
}

/**
 * @brief  Executa i2c: trunca int para char com extensão zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_i2c(Frame &f) {
    f.pushInt(static_cast<int32_t>(static_cast<uint16_t>(f.popInt())));
}

/**
 * @brief  Executa i2s: trunca int para short com extensão de sinal.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_i2s(Frame &f) {
    f.pushInt(static_cast<int32_t>(static_cast<int16_t>(f.popInt())));
}
