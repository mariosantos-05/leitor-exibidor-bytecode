#include "jvm/Interpreter.hpp"

/*
 * Instructions_Control.cpp
 * Desvios condicionais, switch e retornos.
 *
 * Fase 1: if*, if_icmp*, goto, return e ireturn implementados. Os
 * switches (com padding), jsr/ret, goto_w e os demais retornos ficam
 * para a fase 2 (delegam para op_unimplemented).
 */

/**
 * @brief  Executa ifeq: desvia se o int do topo é zero.
 * @details Lê o offset com sinal (relativo ao pc da própria instrução,
 *          f.opPc) e desempilha o valor.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifeq(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popInt() == 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa ifne: desvia se o int do topo é diferente de zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifne(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popInt() != 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa iflt: desvia se o int do topo é menor que zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iflt(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popInt() < 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa ifge: desvia se o int do topo é maior ou igual a zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifge(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popInt() >= 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa ifgt: desvia se o int do topo é maior que zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifgt(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popInt() > 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa ifle: desvia se o int do topo é menor ou igual a zero.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifle(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popInt() <= 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_icmpeq: desvia se os dois ints são iguais.
 * @details Desempilha value2 (topo) e value1; compara value1 com value2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_icmpeq(Frame &f) {
    const int16_t off = readS2(f);
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v1 == v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_icmpne: desvia se os ints são diferentes.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_icmpne(Frame &f) {
    const int16_t off = readS2(f);
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v1 != v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_icmplt: desvia se value1 < value2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_icmplt(Frame &f) {
    const int16_t off = readS2(f);
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v1 < v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_icmpge: desvia se value1 >= value2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_icmpge(Frame &f) {
    const int16_t off = readS2(f);
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v1 >= v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_icmpgt: desvia se value1 > value2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_icmpgt(Frame &f) {
    const int16_t off = readS2(f);
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v1 > v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_icmple: desvia se value1 <= value2.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_icmple(Frame &f) {
    const int16_t off = readS2(f);
    const int32_t v2 = f.popInt();
    const int32_t v1 = f.popInt();
    if (v1 <= v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_acmpeq: desvia se as referências são iguais.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_acmpeq(Frame &f) {
    const int16_t off = readS2(f);
    const Ref v2 = f.popRef();
    const Ref v1 = f.popRef();
    if (v1 == v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa if_acmpne: desvia se as referências são diferentes.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_if_acmpne(Frame &f) {
    const int16_t off = readS2(f);
    const Ref v2 = f.popRef();
    const Ref v1 = f.popRef();
    if (v1 != v2) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa goto: desvio incondicional de 16 bits com sinal.
 * @details O destino é opPc + offset (offset relativo à própria instrução).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_goto(Frame &f) {
    const int16_t off = readS2(f);
    f.pc = f.opPc + static_cast<int32_t>(off);
}

/**
 * @brief  Executa goto_w: desvio incondicional de 32 bits com sinal.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_goto_w(Frame &f) {
    const int32_t off = readS4(f);
    f.pc = f.opPc + off;
}

/**
 * @brief  Executa jsr: empilha endereço de retorno e desvia.
 * @details O endereço empilhado é o da instrução seguinte ao jsr
 *          (opPc + 3); o desvio é opPc + offset.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_jsr(Frame &f) {
    const int16_t off = readS2(f);
    f.pushInt(static_cast<int32_t>(f.opPc + 3));
    f.pc = f.opPc + static_cast<int32_t>(off);
}

/**
 * @brief  Executa jsr_w: jsr com offset de 32 bits.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_jsr_w(Frame &f) {
    const int32_t off = readS4(f);
    f.pushInt(static_cast<int32_t>(f.opPc + 5));
    f.pc = f.opPc + off;
}

/**
 * @brief  Executa ret: desvia para o endereço guardado na local.
 * @details Usado com jsr para subrotinas (finally antigo).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ret(Frame &f) {
    const u1 idx = readU1(f);
    f.pc = static_cast<u4>(static_cast<int32_t>(f.locals[idx]));
}

/**
 * @brief  Executa tableswitch: switch de casos densos.
 * @details Algoritmo: pula o padding até alinhar (opPc + 1) em múltiplo
 *          de 4 em relação ao início do Code; lê default, low e high
 *          (s4 cada); desempilha o índice; se low <= idx <= high, lê os
 *          offsets anteriores para posicionar no offset do caso; o
 *          desvio é sempre opPc + offset (default ou caso).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_tableswitch(Frame &f) {
    const u4 pad = (4 - ((f.opPc + 1) % 4)) % 4;
    f.pc += pad;
    const int32_t deflt = readS4(f);
    const int32_t low = readS4(f);
    const int32_t high = readS4(f);
    const int32_t idx = f.popInt();
    int32_t target = deflt;
    if (idx >= low && idx <= high) {
        for (int32_t i = low; i < idx; ++i) {
            readS4(f); // Pula offsets anteriores ao caso.
        }
        target = readS4(f);
    }
    f.pc = f.opPc + target;
}

/**
 * @brief  Executa lookupswitch: switch de casos esparsos.
 * @details Algoritmo: pula o padding (mesma regra do tableswitch), lê
 *          default e npairs (s4) e então npairs pares match/offset.
 *          Percorre os pares até achar a chave; sem casa, desvia para
 *          o default. Desvio sempre opPc + offset.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lookupswitch(Frame &f) {
    const u4 pad = (4 - ((f.opPc + 1) % 4)) % 4;
    f.pc += pad;
    const int32_t deflt = readS4(f);
    const int32_t npairs = readS4(f);
    const int32_t key = f.popInt();
    int32_t target = deflt;
    for (int32_t i = 0; i < npairs; ++i) {
        const int32_t match = readS4(f);
        const int32_t off = readS4(f);
        if (match == key) {
            target = off;
            break;
        }
    }
    f.pc = f.opPc + target;
}

/**
 * @brief  Executa ireturn: retorna int ao chamador.
 * @details Copia o valor ANTES do pop_back (a referência f morre);
 *          empilha no novo topo (chamador), se houver.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ireturn(Frame &f) {
    const Slot v = f.pop();
    frames_.pop_back();
    if (!frames_.empty()) {
        frames_.back().push(v);
    }
}

/**
 * @brief  Executa lreturn: retorna long (2 slots) ao chamador.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lreturn(Frame &f) {
    const Slot lo = f.pop();
    const Slot hi = f.pop();
    frames_.pop_back();
    if (!frames_.empty()) {
        frames_.back().push(hi);
        frames_.back().push(lo);
    }
}

/**
 * @brief  Executa freturn: retorna float ao chamador.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_freturn(Frame &f) {
    const Slot v = f.pop();
    frames_.pop_back();
    if (!frames_.empty()) {
        frames_.back().push(v);
    }
}

/**
 * @brief  Executa dreturn: retorna double (2 slots) ao chamador.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dreturn(Frame &f) {
    const Slot lo = f.pop();
    const Slot hi = f.pop();
    frames_.pop_back();
    if (!frames_.empty()) {
        frames_.back().push(hi);
        frames_.back().push(lo);
    }
}

/**
 * @brief  Executa areturn: retorna referência ao chamador.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_areturn(Frame &f) {
    const Slot v = f.pop();
    frames_.pop_back();
    if (!frames_.empty()) {
        frames_.back().push(v);
    }
}

/**
 * @brief  Executa return: encerra método void (descarta o frame).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_return(Frame &f) {
    (void)f;
    frames_.pop_back();
}

/**
 * @brief  Executa ifnull: desvia se a referência do topo é null.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifnull(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popRef() == 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}

/**
 * @brief  Executa ifnonnull: desvia se a referência não é null.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_ifnonnull(Frame &f) {
    const int16_t off = readS2(f);
    if (f.popRef() != 0) {
        f.pc = f.opPc + static_cast<int32_t>(off);
    }
}
