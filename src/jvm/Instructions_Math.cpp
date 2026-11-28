#include "jvm/Interpreter.hpp"

#include <cmath>
#include <cstdint>

/*
 * Instructions_Math.cpp
 * Aritmética, shifts e operações bit a bit (int/long/float/double).
 *
 * Regras anti-UB (obrigatórias): overflow de int/long via aritmética
 * unsigned; idiv/irem por zero → ArithmeticException "/ by zero";
 * MIN_VALUE / -1 = MIN_VALUE e MIN_VALUE % -1 = 0; shifts mascarados
 * (& 31 / & 63); fdiv/ddiv por zero NÃO lançam (Inf/NaN); frem/drem
 * usam std::fmod.
 */

namespace {

/// Soma de int32 com wraparound (sem UB).
int32_t iadd32(int32_t a, int32_t b) {
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}

/// Subtração de int32 com wraparound.
int32_t isub32(int32_t a, int32_t b) {
    return static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b));
}

/// Multiplicação de int32 com wraparound.
int32_t imul32(int32_t a, int32_t b) {
    return static_cast<int32_t>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b));
}

/// Soma de int64 com wraparound.
int64_t ladd64(int64_t a, int64_t b) {
    return static_cast<int64_t>(static_cast<uint64_t>(a) + static_cast<uint64_t>(b));
}

/// Subtração de int64 com wraparound.
int64_t lsub64(int64_t a, int64_t b) {
    return static_cast<int64_t>(static_cast<uint64_t>(a) - static_cast<uint64_t>(b));
}

/// Multiplicação de int64 com wraparound.
int64_t lmul64(int64_t a, int64_t b) {
    return static_cast<int64_t>(static_cast<uint64_t>(a) * static_cast<uint64_t>(b));
}

} // namespace

/**
 * @brief  Executa iadd: soma os dois ints do topo (wraparound 32 bits).
 * @details Desempilha value2 e value1, soma via uint32_t (sem UB) e
 *          empilha o resultado.
 * @param[in,out] f  Frame corrente.
 * @return     Nada (resultado empilhado).
 * @see Interpreter::execute (chamadora via tabela de handlers)
 */
void Interpreter::op_iadd(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    f.pushInt(iadd32(v1, v2));
}

/**
 * @brief  Executa ladd: soma dois longs (wraparound 64 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ladd(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushLong(ladd64(v1, v2));
}

/**
 * @brief  Executa fadd: soma dois floats.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fadd(Frame &f) {
    const float v2 = f.popFloat();
    const float v1 = f.popFloat();
    f.pushFloat(v1 + v2);
}

/**
 * @brief  Executa dadd: soma dois doubles.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dadd(Frame &f) {
    const double v2 = f.popDouble();
    const double v1 = f.popDouble();
    f.pushDouble(v1 + v2);
}

/**
 * @brief  Executa isub: subtrai int do topo do segundo (wraparound).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_isub(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    f.pushInt(isub32(v1, v2));
}

/**
 * @brief  Executa lsub: subtrai longs (wraparound 64 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lsub(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushLong(lsub64(v1, v2));
}

/**
 * @brief  Executa fsub: subtrai floats.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fsub(Frame &f) {
    const float v2 = f.popFloat();
    const float v1 = f.popFloat();
    f.pushFloat(v1 - v2);
}

/**
 * @brief  Executa dsub: subtrai doubles.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dsub(Frame &f) {
    const double v2 = f.popDouble();
    const double v1 = f.popDouble();
    f.pushDouble(v1 - v2);
}

/**
 * @brief  Executa imul: multiplica dois ints (wraparound 32 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_imul(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    f.pushInt(imul32(v1, v2));
}

/**
 * @brief  Executa lmul: multiplica dois longs (wraparound 64 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lmul(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushLong(lmul64(v1, v2));
}

/**
 * @brief  Executa fmul: multiplica dois floats.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fmul(Frame &f) {
    const float v2 = f.popFloat();
    const float v1 = f.popFloat();
    f.pushFloat(v1 * v2);
}

/**
 * @brief  Executa dmul: multiplica dois doubles.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dmul(Frame &f) {
    const double v2 = f.popDouble();
    const double v1 = f.popDouble();
    f.pushDouble(v1 * v2);
}

/**
 * @brief  Executa idiv: divisão inteira com exceção e caso MIN/-1.
 * @details Divisor 0 → ArithmeticException "/ by zero";
 *          INT32_MIN / -1 = INT32_MIN (sem UB).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_idiv(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v2 == 0) {
        throwJava("java/lang/ArithmeticException", "/ by zero");
        return;
    }
    if (v1 == INT32_MIN && v2 == -1) {
        f.pushInt(INT32_MIN);
        return;
    }
    f.pushInt(v1 / v2);
}

/**
 * @brief  Executa ldiv: divisão long com exceção e caso MIN/-1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ldiv(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    if (v2 == 0) {
        throwJava("java/lang/ArithmeticException", "/ by zero");
        return;
    }
    if (v1 == INT64_MIN && v2 == -1) {
        f.pushLong(INT64_MIN);
        return;
    }
    f.pushLong(v1 / v2);
}

/**
 * @brief  Executa fdiv: divisão de floats (NÃO lança; dá Inf/NaN).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fdiv(Frame &f) {
    const float v2 = f.popFloat();
    const float v1 = f.popFloat();
    f.pushFloat(v1 / v2);
}

/**
 * @brief  Executa ddiv: divisão de doubles (Inf/NaN, sem exceção).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ddiv(Frame &f) {
    const double v2 = f.popDouble();
    const double v1 = f.popDouble();
    f.pushDouble(v1 / v2);
}

/**
 * @brief  Executa irem: resto inteiro com exceção e caso MIN/-1.
 * @details Divisor 0 → ArithmeticException "/ by zero";
 *          INT32_MIN % -1 = 0.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_irem(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v2 == 0) {
        throwJava("java/lang/ArithmeticException", "/ by zero");
        return;
    }
    if (v1 == INT32_MIN && v2 == -1) {
        f.pushInt(0);
        return;
    }
    f.pushInt(v1 % v2);
}

/**
 * @brief  Executa lrem: resto long com exceção e caso MIN/-1.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lrem(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    if (v2 == 0) {
        throwJava("java/lang/ArithmeticException", "/ by zero");
        return;
    }
    if (v1 == INT64_MIN && v2 == -1) {
        f.pushLong(0);
        return;
    }
    f.pushLong(v1 % v2);
}

/**
 * @brief  Executa frem: resto de floats (std::fmod; NaN, sem exceção).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_frem(Frame &f) {
    const float v2 = f.popFloat();
    const float v1 = f.popFloat();
    f.pushFloat(std::fmod(v1, v2));
}

/**
 * @brief  Executa drem: resto de doubles (std::fmod).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_drem(Frame &f) {
    const double v2 = f.popDouble();
    const double v1 = f.popDouble();
    f.pushDouble(std::fmod(v1, v2));
}

/**
 * @brief  Executa ineg: nega o int do topo (wraparound, sem UB).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ineg(Frame &f) {
    const int32_t v = f.popInt();
    f.pushInt(static_cast<int32_t>(0u - static_cast<uint32_t>(v)));
}

/**
 * @brief  Executa lneg: nega o long do topo (wraparound 64 bits).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lneg(Frame &f) {
    const int64_t v = f.popLong();
    f.pushLong(static_cast<int64_t>(0ull - static_cast<uint64_t>(v)));
}

/**
 * @brief  Executa fneg: nega o float do topo (troca o bit de sinal).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fneg(Frame &f) {
    f.pushFloat(-f.popFloat());
}

/**
 * @brief  Executa dneg: nega o double do topo.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dneg(Frame &f) {
    f.pushDouble(-f.popDouble());
}

/**
 * @brief  Executa ishl: shift left de int com máscara de 5 bits.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ishl(Frame &f) {
    const int32_t s = f.popInt();
    const uint32_t a = static_cast<uint32_t>(f.popInt());
    f.pushInt(static_cast<int32_t>(a << (s & 31)));
}

/**
 * @brief  Executa lshl: shift left de long com máscara de 6 bits.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lshl(Frame &f) {
    const int32_t s = f.popInt();
    const uint64_t a = static_cast<uint64_t>(f.popLong());
    f.pushLong(static_cast<int64_t>(a << (s & 63)));
}

/**
 * @brief  Executa ishr: shift right aritmético de int (sem UB).
 * @details Implementado via complemento para evitar shift negativo.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ishr(Frame &f) {
    const int32_t s = f.popInt() & 31;
    const int32_t a = f.popInt();
    if (a < 0) {
        f.pushInt(static_cast<int32_t>(~((~static_cast<uint32_t>(a)) >> s)));
    } else {
        f.pushInt(a >> s);
    }
}

/**
 * @brief  Executa lshr: shift right aritmético de long.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lshr(Frame &f) {
    const int32_t s = f.popInt() & 63;
    const int64_t a = f.popLong();
    if (a < 0) {
        f.pushLong(static_cast<int64_t>(~((~static_cast<uint64_t>(a)) >> s)));
    } else {
        f.pushLong(a >> s);
    }
}

/**
 * @brief  Executa iushr: shift right lógico de int (sem sinal).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iushr(Frame &f) {
    const int32_t s = f.popInt();
    const uint32_t a = static_cast<uint32_t>(f.popInt());
    f.pushInt(static_cast<int32_t>(a >> (s & 31)));
}

/**
 * @brief  Executa lushr: shift right lógico de long.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lushr(Frame &f) {
    const int32_t s = f.popInt();
    const uint64_t a = static_cast<uint64_t>(f.popLong());
    f.pushLong(static_cast<int64_t>(a >> (s & 63)));
}

/**
 * @brief  Executa iand: AND bit a bit de ints.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iand(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    f.pushInt(v1 & v2);
}

/**
 * @brief  Executa land: AND bit a bit de longs.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_land(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushLong(v1 & v2);
}

/**
 * @brief  Executa ior: OR bit a bit de ints.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ior(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    f.pushInt(v1 | v2);
}

/**
 * @brief  Executa lor: OR bit a bit de longs.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lor(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushLong(v1 | v2);
}

/**
 * @brief  Executa ixor: XOR bit a bit de ints.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ixor(Frame &f) {
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    f.pushInt(v1 ^ v2);
}

/**
 * @brief  Executa lxor: XOR bit a bit de longs.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lxor(Frame &f) {
    const int64_t v2 = f.popLong();
    const int64_t v1 = f.popLong();
    f.pushLong(v1 ^ v2);
}
