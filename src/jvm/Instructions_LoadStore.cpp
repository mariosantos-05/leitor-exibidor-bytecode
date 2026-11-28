#include "jvm/Interpreter.hpp"

/*
 * Instructions_LoadStore.cpp
 * Carga e armazenamento em variáveis locais (todos os tipos) + wide/iinc.
 *
 * Fase 1: formas de int e ref implementadas; as demais (long/float/double
 * e wide) delegam para op_unimplemented até a fase 2.
 */

/**
 * @brief  Executa iload: empilha a local de índice de 1 byte.
 * @details Lê o índice e empilha locals[idx] (int, categoria 1).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iload(Frame &f) {
    const u1 idx = readU1(f);
    f.push(f.locals[idx]);
}

/**
 * @brief  Executa lload: empilha long (2 slots) da local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lload(Frame &f) {
    const u1 idx = readU1(f);
    f.push(f.locals[idx]);
    f.push(f.locals[idx + 1]);
}

/**
 * @brief  Executa fload: empilha float da local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fload(Frame &f) {
    const u1 idx = readU1(f);
    f.push(f.locals[idx]);
}

/**
 * @brief  Executa dload: empilha double (2 slots) da local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dload(Frame &f) {
    const u1 idx = readU1(f);
    f.push(f.locals[idx]);
    f.push(f.locals[idx + 1]);
}

/**
 * @brief  Executa aload: empilha referência da local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_aload(Frame &f) {
    const u1 idx = readU1(f);
    f.push(f.locals[idx]);
}

/**
 * @brief  Executa iload_0: empilha locals[0].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iload_0(Frame &f) { f.push(f.locals[0]); }

/**
 * @brief  Executa iload_1: empilha locals[1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iload_1(Frame &f) { f.push(f.locals[1]); }

/**
 * @brief  Executa iload_2: empilha locals[2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iload_2(Frame &f) { f.push(f.locals[2]); }

/**
 * @brief  Executa iload_3: empilha locals[3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iload_3(Frame &f) { f.push(f.locals[3]); }

/**
 * @brief  Executa lload_0: empilha long de locals[0..1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lload_0(Frame &f) {
    f.push(f.locals[0]);
    f.push(f.locals[1]);
}

/**
 * @brief  Executa lload_1: empilha long de locals[1..2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lload_1(Frame &f) {
    f.push(f.locals[1]);
    f.push(f.locals[2]);
}

/**
 * @brief  Executa lload_2: empilha long de locals[2..3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lload_2(Frame &f) {
    f.push(f.locals[2]);
    f.push(f.locals[3]);
}

/**
 * @brief  Executa lload_3: empilha long de locals[3..4].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lload_3(Frame &f) {
    f.push(f.locals[3]);
    f.push(f.locals[4]);
}

/**
 * @brief  Executa fload_0: empilha locals[0] como float.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fload_0(Frame &f) { f.push(f.locals[0]); }

/**
 * @brief  Executa fload_1: empilha locals[1] como float.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fload_1(Frame &f) { f.push(f.locals[1]); }

/**
 * @brief  Executa fload_2: empilha locals[2] como float.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fload_2(Frame &f) { f.push(f.locals[2]); }

/**
 * @brief  Executa fload_3: empilha locals[3] como float.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fload_3(Frame &f) { f.push(f.locals[3]); }

/**
 * @brief  Executa dload_0: empilha double de locals[0..1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dload_0(Frame &f) {
    f.push(f.locals[0]);
    f.push(f.locals[1]);
}

/**
 * @brief  Executa dload_1: empilha double de locals[1..2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dload_1(Frame &f) {
    f.push(f.locals[1]);
    f.push(f.locals[2]);
}

/**
 * @brief  Executa dload_2: empilha double de locals[2..3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dload_2(Frame &f) {
    f.push(f.locals[2]);
    f.push(f.locals[3]);
}

/**
 * @brief  Executa dload_3: empilha double de locals[3..4].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dload_3(Frame &f) {
    f.push(f.locals[3]);
    f.push(f.locals[4]);
}

/**
 * @brief  Executa aload_0: empilha locals[0] (normalmente `this`).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_aload_0(Frame &f) { f.push(f.locals[0]); }

/**
 * @brief  Executa aload_1: empilha locals[1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_aload_1(Frame &f) { f.push(f.locals[1]); }

/**
 * @brief  Executa aload_2: empilha locals[2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_aload_2(Frame &f) { f.push(f.locals[2]); }

/**
 * @brief  Executa aload_3: empilha locals[3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_aload_3(Frame &f) { f.push(f.locals[3]); }

/**
 * @brief  Executa istore: guarda int na local de índice de 1 byte.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_istore(Frame &f) {
    const u1 idx = readU1(f);
    f.locals[idx] = f.pop();
}

/**
 * @brief  Executa lstore: guarda long (2 slots) na local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lstore(Frame &f) {
    const u1 idx = readU1(f);
    f.locals[idx + 1] = f.pop();
    f.locals[idx] = f.pop();
}

/**
 * @brief  Executa fstore: guarda float na local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fstore(Frame &f) {
    const u1 idx = readU1(f);
    f.locals[idx] = f.pop();
}

/**
 * @brief  Executa dstore: guarda double (2 slots) na local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dstore(Frame &f) {
    const u1 idx = readU1(f);
    f.locals[idx + 1] = f.pop();
    f.locals[idx] = f.pop();
}

/**
 * @brief  Executa astore: guarda referência na local.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_astore(Frame &f) {
    const u1 idx = readU1(f);
    f.locals[idx] = f.pop();
}

/**
 * @brief  Executa istore_0: guarda int em locals[0].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_istore_0(Frame &f) { f.locals[0] = f.pop(); }

/**
 * @brief  Executa istore_1: guarda int em locals[1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_istore_1(Frame &f) { f.locals[1] = f.pop(); }

/**
 * @brief  Executa istore_2: guarda int em locals[2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_istore_2(Frame &f) { f.locals[2] = f.pop(); }

/**
 * @brief  Executa istore_3: guarda int em locals[3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_istore_3(Frame &f) { f.locals[3] = f.pop(); }

/**
 * @brief  Executa lstore_0: guarda long em locals[0..1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lstore_0(Frame &f) {
    f.locals[1] = f.pop();
    f.locals[0] = f.pop();
}

/**
 * @brief  Executa lstore_1: guarda long em locals[1..2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lstore_1(Frame &f) {
    f.locals[2] = f.pop();
    f.locals[1] = f.pop();
}

/**
 * @brief  Executa lstore_2: guarda long em locals[2..3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lstore_2(Frame &f) {
    f.locals[3] = f.pop();
    f.locals[2] = f.pop();
}

/**
 * @brief  Executa lstore_3: guarda long em locals[3..4].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_lstore_3(Frame &f) {
    f.locals[4] = f.pop();
    f.locals[3] = f.pop();
}

/**
 * @brief  Executa fstore_0: guarda float em locals[0].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fstore_0(Frame &f) { f.locals[0] = f.pop(); }

/**
 * @brief  Executa fstore_1: guarda float em locals[1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fstore_1(Frame &f) { f.locals[1] = f.pop(); }

/**
 * @brief  Executa fstore_2: guarda float em locals[2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fstore_2(Frame &f) { f.locals[2] = f.pop(); }

/**
 * @brief  Executa fstore_3: guarda float em locals[3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_fstore_3(Frame &f) { f.locals[3] = f.pop(); }

/**
 * @brief  Executa dstore_0: guarda double em locals[0..1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dstore_0(Frame &f) {
    f.locals[1] = f.pop();
    f.locals[0] = f.pop();
}

/**
 * @brief  Executa dstore_1: guarda double em locals[1..2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dstore_1(Frame &f) {
    f.locals[2] = f.pop();
    f.locals[1] = f.pop();
}

/**
 * @brief  Executa dstore_2: guarda double em locals[2..3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dstore_2(Frame &f) {
    f.locals[3] = f.pop();
    f.locals[2] = f.pop();
}

/**
 * @brief  Executa dstore_3: guarda double em locals[3..4].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_dstore_3(Frame &f) {
    f.locals[4] = f.pop();
    f.locals[3] = f.pop();
}

/**
 * @brief  Executa astore_0: guarda referência em locals[0].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_astore_0(Frame &f) { f.locals[0] = f.pop(); }

/**
 * @brief  Executa astore_1: guarda referência em locals[1].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_astore_1(Frame &f) { f.locals[1] = f.pop(); }

/**
 * @brief  Executa astore_2: guarda referência em locals[2].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_astore_2(Frame &f) { f.locals[2] = f.pop(); }

/**
 * @brief  Executa astore_3: guarda referência em locals[3].
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_astore_3(Frame &f) { f.locals[3] = f.pop(); }

/**
 * @brief  Executa iinc: soma constante com sinal à variável local.
 * @details Wraparound via uint32_t (sem UB no overflow do int).
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_iinc(Frame &f) {
    const u1 idx = readU1(f);
    const int8_t delta = readS1(f);
    const uint32_t cur = f.locals[idx];
    f.locals[idx] = static_cast<Slot>(cur + static_cast<uint32_t>(static_cast<int32_t>(delta)));
}

/**
 * @brief  Executa wide: modifica a instrução seguinte com índice de 16 bits.
 * @details Formas: iload/lload/fload/dload/aload e istore/lstore/fstore/
 *          dstore/astore com índice u2; iinc com índice u2 + constante s2;
 *          ret com índice u2. O sub-opcode é lido e despachado aqui.
 * @param[in,out] f  Frame corrente.
 * @return     Nada.
 */
void Interpreter::op_wide(Frame &f) {
    const u1 op = readU1(f);
    switch (op) {
        case 0x15: { // wide iload
            const u2 idx = readU2(f);
            f.push(f.locals[idx]);
            return;
        }
        case 0x16: { // wide lload
            const u2 idx = readU2(f);
            f.push(f.locals[idx]);
            f.push(f.locals[idx + 1]);
            return;
        }
        case 0x17: { // wide fload
            const u2 idx = readU2(f);
            f.push(f.locals[idx]);
            return;
        }
        case 0x18: { // wide dload
            const u2 idx = readU2(f);
            f.push(f.locals[idx]);
            f.push(f.locals[idx + 1]);
            return;
        }
        case 0x19: { // wide aload
            const u2 idx = readU2(f);
            f.push(f.locals[idx]);
            return;
        }
        case 0x36: { // wide istore
            const u2 idx = readU2(f);
            f.locals[idx] = f.pop();
            return;
        }
        case 0x37: { // wide lstore
            const u2 idx = readU2(f);
            f.locals[idx + 1] = f.pop();
            f.locals[idx] = f.pop();
            return;
        }
        case 0x38: { // wide fstore
            const u2 idx = readU2(f);
            f.locals[idx] = f.pop();
            return;
        }
        case 0x39: { // wide dstore
            const u2 idx = readU2(f);
            f.locals[idx + 1] = f.pop();
            f.locals[idx] = f.pop();
            return;
        }
        case 0x3A: { // wide astore
            const u2 idx = readU2(f);
            f.locals[idx] = f.pop();
            return;
        }
        case 0x84: { // wide iinc
            const u2 idx = readU2(f);
            const int16_t delta = readS2(f);
            const uint32_t cur = f.locals[idx];
            f.locals[idx] =
                static_cast<Slot>(cur + static_cast<uint32_t>(static_cast<int32_t>(delta)));
            return;
        }
        case 0xA9: { // wide ret
            const u2 idx = readU2(f);
            f.pc = static_cast<u4>(static_cast<int32_t>(f.locals[idx]));
            return;
        }
        default:
            op_unimplemented(f);
            return;
    }
}
