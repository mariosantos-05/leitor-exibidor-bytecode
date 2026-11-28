/*
 * test_jvm.cpp
 * Testes unitários das estruturas da JVM: conversões de slots, parser de
 * descritores (argSlots/returnSlots/returnTypeChar) e formatação de
 * floats/doubles igual ao Java (Natives::javaToString).
 */

#include "jvm/Natives.hpp"
#include "jvm/Value.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

/// Verifica se um teste passou; imprime e aborta em caso de falha.
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::cerr << "FALHOU: " << #cond << " (linha " << __LINE__ << ")\n"; \
            std::exit(1);                                                     \
        }                                                                    \
    } while (0)

/**
 * @brief  Testa as conversões de bits entre slots e tipos primitivos.
 */
static void testConversoesDeSlots() {
    // float <-> slot (bits idênticos)
    const float f = 3.14159f;
    const Slot sf = floatToSlot(f);
    CHECK(slotToFloat(sf) == f);

    // long <-> slots (hi no índice menor)
    Slot hi = 0, lo = 0;
    longToSlots(-1234567890123456789LL, hi, lo);
    CHECK(slotsToLong(hi, lo) == -1234567890123456789LL);
    longToSlots(0x1122334455667788LL, hi, lo);
    CHECK(hi == 0x11223344u);
    CHECK(lo == 0x55667788u);

    // double <-> slots
    const double d = 2.718281828;
    doubleToSlots(d, hi, lo);
    CHECK(slotsToDouble(hi, lo) == d);

    // Referências: 0 é null; ponteiros registrados são estáveis.
    CHECK(toRef(nullptr) == 0);
    CHECK(fromRef(0) == nullptr);
    CHECK(fromRef(999999) == nullptr);
}

/**
 * @brief  Testa o parser de descritores de método.
 */
static void testArgSlots() {
    CHECK(argSlots("()V") == 0);
    CHECK(argSlots("(I)I") == 1);
    CHECK(argSlots("(IJLjava/lang/String;)V") == 4); // int(1) + long(2) + ref(1)
    CHECK(argSlots("([Ljava/lang/String;[I[J)V") == 3);
    CHECK(argSlots("([[I)I") == 1);
    CHECK(argSlots("(DD)D") == 4);
    CHECK(argSlots("(Ljava/lang/Object;)Z") == 1);

    CHECK(returnSlots("()V") == 0);
    CHECK(returnSlots("()I") == 1);
    CHECK(returnSlots("()J") == 2);
    CHECK(returnSlots("()D") == 2);
    CHECK(returnSlots("()[I") == 1);
    CHECK(returnSlots("()Ljava/lang/String;") == 1);

    CHECK(returnTypeChar("(I)V") == 'V');
    CHECK(returnTypeChar("(I)J") == 'J');
    CHECK(returnTypeChar("([I)[I") == '[');
    CHECK(returnTypeChar("(I)Ljava/lang/String;") == 'L');
}

/**
 * @brief  Testa a formatação de floats igual ao Float.toString do Java.
 */
static void testFormatacaoFloat() {
    CHECK(Natives::javaToString(1.0f) == "1.0");
    CHECK(Natives::javaToString(0.1f) == "0.1");
    CHECK(Natives::javaToString(3.14159f) == "3.14159");
    CHECK(Natives::javaToString(100.0f) == "100.0");
    CHECK(Natives::javaToString(0.001f) == "0.001");
    CHECK(Natives::javaToString(1e7f) == "1.0E7");
    CHECK(Natives::javaToString(1e-4f) == "1.0E-4");
    CHECK(Natives::javaToString(-0.0f) == "-0.0");
    CHECK(Natives::javaToString(0.0f) == "0.0");
    CHECK(Natives::javaToString(1.0f / 0.0f) == "Infinity");
    CHECK(Natives::javaToString(-1.0f / 0.0f) == "-Infinity");
    CHECK(Natives::javaToString(0.0f / 0.0f) == "NaN");
    CHECK(Natives::javaToString(3.4028235e38f) == "3.4028235E38"); // Float.MAX_VALUE
    CHECK(Natives::javaToString(123456.79f) == "123456.79");
}

/**
 * @brief  Testa a formatação de doubles igual ao Double.toString do Java.
 */
static void testFormatacaoDouble() {
    CHECK(Natives::javaToString(1.0) == "1.0");
    CHECK(Natives::javaToString(0.1) == "0.1");
    CHECK(Natives::javaToString(100.0 / 3.0) == "33.333333333333336");
    CHECK(Natives::javaToString(1e7) == "1.0E7");
    CHECK(Natives::javaToString(1e-4) == "1.0E-4");
    CHECK(Natives::javaToString(-0.0) == "-0.0");
    CHECK(Natives::javaToString(2.0 / 0.0) == "Infinity");
    CHECK(Natives::javaToString(0.0 / 0.0) == "NaN");
    CHECK(Natives::javaToString(1.23e-5) == "1.23E-5");
    CHECK(Natives::javaToString(1234567.0) == "1234567.0");
    CHECK(Natives::javaToString(1.7976931348623157e308) == "1.7976931348623157E308");
}

int main() {
    testConversoesDeSlots();
    testArgSlots();
    testFormatacaoFloat();
    testFormatacaoDouble();
    std::cout << "test_jvm: todos os testes passaram\n";
    return 0;
}
