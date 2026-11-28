#include "jvm/Interpreter.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "jvm/Natives.hpp"

// Inicialização preguiçosa da tabela estática.
Interpreter::Handler Interpreter::table_[256];

namespace {

/// Preenche table_ uma única vez (chamada pelo construtor).
bool g_tableReady = false;

} // namespace

/**
 * @brief  Cria o interpretador ligado a uma área de métodos.
 * @details Registra as classes sintéticas java/lang na área (Object,
 *          String, StringBuilder, System, PrintStream, Math, Integer e as
 *          exceções), configura o runtime de Strings e inicializa a
 *          tabela de handlers.
 */
Interpreter::Interpreter(MethodArea &area)
    : area_(area) {
    Natives::registerAll(area);
    runtimeSetStringClasses(area.findLoaded("java/lang/String"),
                             area.findLoaded("java/lang/StringBuilder"));
    // Arrays são Objects: clone/getClass/hashCode/equals/toString despacham
    // pela classe Object dos receptores array.
    runtimeSetArrayClass(area.findLoaded("java/lang/Object"));
    initTable();
}

/**
 * @brief  Preenche a tabela estática de handlers (uma vez).
 * @details Zera tudo para op_unimplemented e registra cada opcode
 *          implementado: 201 dos 202 opcodes válidos (0x00–0xC9).
 *          invokedynamic (0xBA) e os opcodes reservados (0xCA–0xFF)
 *          permanecem sem handler.
 */
void Interpreter::initTable() {
    if (g_tableReady) {
        return;
    }
    g_tableReady = true;
    for (int i = 0; i < 256; ++i) {
        table_[i] = &Interpreter::op_unimplemented;
    }
    table_[0x00] = &Interpreter::op_nop;
    table_[0x01] = &Interpreter::op_aconst_null;
    table_[0x02] = &Interpreter::op_iconst_m1;
    table_[0x03] = &Interpreter::op_iconst_0;
    table_[0x04] = &Interpreter::op_iconst_1;
    table_[0x05] = &Interpreter::op_iconst_2;
    table_[0x06] = &Interpreter::op_iconst_3;
    table_[0x07] = &Interpreter::op_iconst_4;
    table_[0x08] = &Interpreter::op_iconst_5;
    table_[0x09] = &Interpreter::op_lconst_0;
    table_[0x0A] = &Interpreter::op_lconst_1;
    table_[0x0B] = &Interpreter::op_fconst_0;
    table_[0x0C] = &Interpreter::op_fconst_1;
    table_[0x0D] = &Interpreter::op_fconst_2;
    table_[0x0E] = &Interpreter::op_dconst_0;
    table_[0x0F] = &Interpreter::op_dconst_1;
    table_[0x10] = &Interpreter::op_bipush;
    table_[0x11] = &Interpreter::op_sipush;
    table_[0x12] = &Interpreter::op_ldc;
    table_[0x13] = &Interpreter::op_ldc_w;
    table_[0x14] = &Interpreter::op_ldc2_w;
    table_[0x15] = &Interpreter::op_iload;
    table_[0x16] = &Interpreter::op_lload;
    table_[0x17] = &Interpreter::op_fload;
    table_[0x18] = &Interpreter::op_dload;
    table_[0x19] = &Interpreter::op_aload;
    table_[0x1A] = &Interpreter::op_iload_0;
    table_[0x1B] = &Interpreter::op_iload_1;
    table_[0x1C] = &Interpreter::op_iload_2;
    table_[0x1D] = &Interpreter::op_iload_3;
    table_[0x1E] = &Interpreter::op_lload_0;
    table_[0x1F] = &Interpreter::op_lload_1;
    table_[0x20] = &Interpreter::op_lload_2;
    table_[0x21] = &Interpreter::op_lload_3;
    table_[0x22] = &Interpreter::op_fload_0;
    table_[0x23] = &Interpreter::op_fload_1;
    table_[0x24] = &Interpreter::op_fload_2;
    table_[0x25] = &Interpreter::op_fload_3;
    table_[0x26] = &Interpreter::op_dload_0;
    table_[0x27] = &Interpreter::op_dload_1;
    table_[0x28] = &Interpreter::op_dload_2;
    table_[0x29] = &Interpreter::op_dload_3;
    table_[0x2A] = &Interpreter::op_aload_0;
    table_[0x2B] = &Interpreter::op_aload_1;
    table_[0x2C] = &Interpreter::op_aload_2;
    table_[0x2D] = &Interpreter::op_aload_3;
    table_[0x2E] = &Interpreter::op_iaload;
    table_[0x2F] = &Interpreter::op_laload;
    table_[0x30] = &Interpreter::op_faload;
    table_[0x31] = &Interpreter::op_daload;
    table_[0x32] = &Interpreter::op_aaload;
    table_[0x33] = &Interpreter::op_baload;
    table_[0x34] = &Interpreter::op_caload;
    table_[0x35] = &Interpreter::op_saload;
    table_[0x36] = &Interpreter::op_istore;
    table_[0x37] = &Interpreter::op_lstore;
    table_[0x38] = &Interpreter::op_fstore;
    table_[0x39] = &Interpreter::op_dstore;
    table_[0x3A] = &Interpreter::op_astore;
    table_[0x3B] = &Interpreter::op_istore_0;
    table_[0x3C] = &Interpreter::op_istore_1;
    table_[0x3D] = &Interpreter::op_istore_2;
    table_[0x3E] = &Interpreter::op_istore_3;
    table_[0x3F] = &Interpreter::op_lstore_0;
    table_[0x40] = &Interpreter::op_lstore_1;
    table_[0x41] = &Interpreter::op_lstore_2;
    table_[0x42] = &Interpreter::op_lstore_3;
    table_[0x43] = &Interpreter::op_fstore_0;
    table_[0x44] = &Interpreter::op_fstore_1;
    table_[0x45] = &Interpreter::op_fstore_2;
    table_[0x46] = &Interpreter::op_fstore_3;
    table_[0x47] = &Interpreter::op_dstore_0;
    table_[0x48] = &Interpreter::op_dstore_1;
    table_[0x49] = &Interpreter::op_dstore_2;
    table_[0x4A] = &Interpreter::op_dstore_3;
    table_[0x4B] = &Interpreter::op_astore_0;
    table_[0x4C] = &Interpreter::op_astore_1;
    table_[0x4D] = &Interpreter::op_astore_2;
    table_[0x4E] = &Interpreter::op_astore_3;
    table_[0x4F] = &Interpreter::op_iastore;
    table_[0x50] = &Interpreter::op_lastore;
    table_[0x51] = &Interpreter::op_fastore;
    table_[0x52] = &Interpreter::op_dastore;
    table_[0x53] = &Interpreter::op_aastore;
    table_[0x54] = &Interpreter::op_bastore;
    table_[0x55] = &Interpreter::op_castore;
    table_[0x56] = &Interpreter::op_sastore;
    table_[0x57] = &Interpreter::op_pop;
    table_[0x58] = &Interpreter::op_pop2;
    table_[0x59] = &Interpreter::op_dup;
    table_[0x5A] = &Interpreter::op_dup_x1;
    table_[0x5B] = &Interpreter::op_dup_x2;
    table_[0x5C] = &Interpreter::op_dup2;
    table_[0x5D] = &Interpreter::op_dup2_x1;
    table_[0x5E] = &Interpreter::op_dup2_x2;
    table_[0x5F] = &Interpreter::op_swap;
    table_[0x60] = &Interpreter::op_iadd;
    table_[0x61] = &Interpreter::op_ladd;
    table_[0x62] = &Interpreter::op_fadd;
    table_[0x63] = &Interpreter::op_dadd;
    table_[0x64] = &Interpreter::op_isub;
    table_[0x65] = &Interpreter::op_lsub;
    table_[0x66] = &Interpreter::op_fsub;
    table_[0x67] = &Interpreter::op_dsub;
    table_[0x68] = &Interpreter::op_imul;
    table_[0x69] = &Interpreter::op_lmul;
    table_[0x6A] = &Interpreter::op_fmul;
    table_[0x6B] = &Interpreter::op_dmul;
    table_[0x6C] = &Interpreter::op_idiv;
    table_[0x6D] = &Interpreter::op_ldiv;
    table_[0x6E] = &Interpreter::op_fdiv;
    table_[0x6F] = &Interpreter::op_ddiv;
    table_[0x70] = &Interpreter::op_irem;
    table_[0x71] = &Interpreter::op_lrem;
    table_[0x72] = &Interpreter::op_frem;
    table_[0x73] = &Interpreter::op_drem;
    table_[0x74] = &Interpreter::op_ineg;
    table_[0x75] = &Interpreter::op_lneg;
    table_[0x76] = &Interpreter::op_fneg;
    table_[0x77] = &Interpreter::op_dneg;
    table_[0x78] = &Interpreter::op_ishl;
    table_[0x79] = &Interpreter::op_lshl;
    table_[0x7A] = &Interpreter::op_ishr;
    table_[0x7B] = &Interpreter::op_lshr;
    table_[0x7C] = &Interpreter::op_iushr;
    table_[0x7D] = &Interpreter::op_lushr;
    table_[0x7E] = &Interpreter::op_iand;
    table_[0x7F] = &Interpreter::op_land;
    table_[0x80] = &Interpreter::op_ior;
    table_[0x81] = &Interpreter::op_lor;
    table_[0x82] = &Interpreter::op_ixor;
    table_[0x83] = &Interpreter::op_lxor;
    table_[0x84] = &Interpreter::op_iinc;
    table_[0x85] = &Interpreter::op_i2l;
    table_[0x86] = &Interpreter::op_i2f;
    table_[0x87] = &Interpreter::op_i2d;
    table_[0x88] = &Interpreter::op_l2i;
    table_[0x89] = &Interpreter::op_l2f;
    table_[0x8A] = &Interpreter::op_l2d;
    table_[0x8B] = &Interpreter::op_f2i;
    table_[0x8C] = &Interpreter::op_f2l;
    table_[0x8D] = &Interpreter::op_f2d;
    table_[0x8E] = &Interpreter::op_d2i;
    table_[0x8F] = &Interpreter::op_d2l;
    table_[0x90] = &Interpreter::op_d2f;
    table_[0x91] = &Interpreter::op_i2b;
    table_[0x92] = &Interpreter::op_i2c;
    table_[0x93] = &Interpreter::op_i2s;
    table_[0x94] = &Interpreter::op_lcmp;
    table_[0x95] = &Interpreter::op_fcmpl;
    table_[0x96] = &Interpreter::op_fcmpg;
    table_[0x97] = &Interpreter::op_dcmpl;
    table_[0x98] = &Interpreter::op_dcmpg;
    table_[0x99] = &Interpreter::op_ifeq;
    table_[0x9A] = &Interpreter::op_ifne;
    table_[0x9B] = &Interpreter::op_iflt;
    table_[0x9C] = &Interpreter::op_ifge;
    table_[0x9D] = &Interpreter::op_ifgt;
    table_[0x9E] = &Interpreter::op_ifle;
    table_[0x9F] = &Interpreter::op_if_icmpeq;
    table_[0xA0] = &Interpreter::op_if_icmpne;
    table_[0xA1] = &Interpreter::op_if_icmplt;
    table_[0xA2] = &Interpreter::op_if_icmpge;
    table_[0xA3] = &Interpreter::op_if_icmpgt;
    table_[0xA4] = &Interpreter::op_if_icmple;
    table_[0xA5] = &Interpreter::op_if_acmpeq;
    table_[0xA6] = &Interpreter::op_if_acmpne;
    table_[0xA7] = &Interpreter::op_goto;
    table_[0xA8] = &Interpreter::op_jsr;
    table_[0xA9] = &Interpreter::op_ret;
    table_[0xAA] = &Interpreter::op_tableswitch;
    table_[0xAB] = &Interpreter::op_lookupswitch;
    table_[0xAC] = &Interpreter::op_ireturn;
    table_[0xAD] = &Interpreter::op_lreturn;
    table_[0xAE] = &Interpreter::op_freturn;
    table_[0xAF] = &Interpreter::op_dreturn;
    table_[0xB0] = &Interpreter::op_areturn;
    table_[0xB1] = &Interpreter::op_return;
    table_[0xB2] = &Interpreter::op_getstatic;
    table_[0xB3] = &Interpreter::op_putstatic;
    table_[0xB4] = &Interpreter::op_getfield;
    table_[0xB5] = &Interpreter::op_putfield;
    table_[0xB6] = &Interpreter::op_invokevirtual;
    table_[0xB7] = &Interpreter::op_invokespecial;
    table_[0xB8] = &Interpreter::op_invokestatic;
    table_[0xB9] = &Interpreter::op_invokeinterface;
    table_[0xBB] = &Interpreter::op_new;
    table_[0xBC] = &Interpreter::op_newarray;
    table_[0xBD] = &Interpreter::op_anewarray;
    table_[0xBE] = &Interpreter::op_arraylength;
    table_[0xBF] = &Interpreter::op_athrow;
    table_[0xC0] = &Interpreter::op_checkcast;
    table_[0xC1] = &Interpreter::op_instanceof;
    table_[0xC2] = &Interpreter::op_monitorenter;
    table_[0xC3] = &Interpreter::op_monitorexit;
    table_[0xC4] = &Interpreter::op_wide;
    table_[0xC5] = &Interpreter::op_multianewarray;
    table_[0xC6] = &Interpreter::op_ifnull;
    table_[0xC7] = &Interpreter::op_ifnonnull;
    table_[0xC8] = &Interpreter::op_goto_w;
    table_[0xC9] = &Interpreter::op_jsr_w;
}

/**
 * @brief  Informa se um opcode possui handler implementado.
 * @param[in] opcode  Bytecode a consultar.
 * @return     true se implementado na tabela.
 */
bool Interpreter::isImplemented(u1 opcode) {
    initTable();
    return table_[opcode] != &Interpreter::op_unimplemented;
}

/**
 * @brief  Handler para opcodes sem implementação: erro e código 2.
 * @details Imprime em stderr o opcode, o mnemônico, a classe/método e o
 *          pc, e termina o processo com código 2 (bytecode não
 *          implementado), conforme o contrato da CLI.
 */
void Interpreter::op_unimplemented(Frame &f) {
    const u1 op = f.code->code[f.opPc];
    std::string methodName = "?";
    if (f.cls != nullptr && f.cls->cf != nullptr && f.method != nullptr) {
        methodName = f.cls->cf->constant_pool.utf8(f.method->name_index);
    }
    std::cout.flush();
    std::fprintf(stderr, "Erro: bytecode 0x%02X (%s) nao implementado em %s.%s pc=%u\n",
                 static_cast<unsigned>(op), decoder_.mnemonic(op).c_str(),
                 dottedName(f.cls != nullptr ? f.cls->name : std::string("?")).c_str(),
                 methodName.c_str(), f.opPc);
    std::exit(2);
}

/**
 * @brief  Converte nome interno em nome com pontos.
 * @param[in] name  Nome interno ("java/lang/String").
 * @return     Nome dotted ("java.lang.String").
 */
std::string Interpreter::dottedName(const std::string &name) {
    std::string out = name;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (out[i] == '/') {
            out[i] = '.';
        }
    }
    return out;
}

/**
 * @brief  Lê 1 byte sem sinal do bytecode, avançando o pc.
 * @param[in,out] f  Frame corrente.
 * @return     O byte lido.
 */
u1 Interpreter::readU1(Frame &f) {
    if (f.pc >= f.code->code.size()) {
        throw std::runtime_error("pc fora do bytecode");
    }
    return f.code->code[f.pc++];
}

/**
 * @brief  Lê 1 byte com sinal do bytecode, avançando o pc.
 * @param[in,out] f  Frame corrente.
 * @return     O byte lido com sinal.
 */
int8_t Interpreter::readS1(Frame &f) {
    return static_cast<int8_t>(readU1(f));
}

/**
 * @brief  Lê 2 bytes big-endian sem sinal, avançando o pc.
 * @param[in,out] f  Frame corrente.
 * @return     O valor u2 lido.
 */
u2 Interpreter::readU2(Frame &f) {
    const u2 hi = readU1(f);
    return static_cast<u2>((hi << 8) | readU1(f));
}

/**
 * @brief  Lê 2 bytes big-endian com sinal, avançando o pc.
 * @param[in,out] f  Frame corrente.
 * @return     O valor int16_t lido.
 */
int16_t Interpreter::readS2(Frame &f) {
    return static_cast<int16_t>(readU2(f));
}

/**
 * @brief  Lê 4 bytes big-endian com sinal, avançando o pc.
 * @param[in,out] f  Frame corrente.
 * @return     O valor int32_t lido.
 */
int32_t Interpreter::readS4(Frame &f) {
    const uint32_t b1 = readU1(f);
    const uint32_t b2 = readU1(f);
    const uint32_t b3 = readU1(f);
    const uint32_t b4 = readU1(f);
    return static_cast<int32_t>((b1 << 24) | (b2 << 16) | (b3 << 8) | b4);
}

/**
 * @brief  Executa o main(String[]) de uma classe e devolve o código de saída.
 *
 * @details Algoritmo: carrega a classe (load), roda o `<clinit>`
 *          (utilização ativa), resolve main([Ljava/lang/String;)V,
 *          monta o array de Strings com os argumentos do programa
 *          (elementos internados) e invoca via invokeMethod. Exceções
 *          não capturadas chegam aqui e viram a mensagem padrão em
 *          stderr + código 1.
 *
 * @return     0 em execução normal; 1 se houve exceção não tratada.
 */
int Interpreter::runMain(const std::string &mainClass, const std::vector<std::string> &programArgs) {
    try {
        ClassRuntime *c = area_.load(mainClass);
        area_.ensureInitialized(c, *this);

        MethodRef main = area_.resolveMethod(c, "main", "([Ljava/lang/String;)V");
        if (main.owner == nullptr || main.info == nullptr) {
            std::cout.flush();
            std::fprintf(stderr, "Erro: main([Ljava/lang/String;)V nao encontrado em %s\n",
                         dottedName(mainClass).c_str());
            return 4;
        }

        // Array de Strings com os argumentos do programa (length 0 se vazio).
        Array *args = new Array('L', "java/lang/String",
                                static_cast<int32_t>(programArgs.size()));
        for (std::size_t i = 0; i < programArgs.size(); ++i) {
            arraySetRef(*args, static_cast<int32_t>(i), internString(programArgs[i]));
        }

        std::vector<Slot> mainArgs(1);
        mainArgs[0] = toRef(args);
        invokeMethod(c, main.info, mainArgs);
        return 0;
    } catch (const JavaException &je) {
        printUncaught(je.ex);
        return 1;
    }
}

/**
 * @brief  Invoca um método Java empilhando um frame e executando até retornar.
 *
 * @details Algoritmo: cria o frame com locals = argumentos (na ordem),
 *          pilha reservada para max_stack e pc = 0; empilha em frames_ e
 *          roda execute() até o método retornar (o valor de retorno é
 *          empilhado no frame chamador). Se uma exceção Java escapar,
 *          restaura a pilha ao tamanho original e re-lança.
 *
 */
void Interpreter::invokeMethod(ClassRuntime *c, const MethodInfo *m, std::vector<Slot> &args) {
    const std::size_t base = frames_.size();
    Frame nf;
    nf.locals.assign(m->code.max_locals, 0);
    for (std::size_t i = 0; i < args.size() && i < nf.locals.size(); ++i) {
        nf.locals[i] = args[i];
    }
    nf.stack.reserve(m->code.max_stack);
    nf.cp = &c->cf->constant_pool;
    nf.code = &m->code;
    nf.method = m;
    nf.cls = c;
    frames_.push_back(nf);
    try {
        execute(base);
    } catch (const JavaException &) {
        frames_.resize(base);
        throw;
    }
}

/**
 * @brief  Laço principal: despacha handlers até baixar ao nível base.
 *
 * @details Algoritmo: enquanto houver frames acima do nível base, guarda
 *          opPc (pc da instrução, para desvios e exception_table), lê o
 *          opcode, avança o pc em 1 e chama o handler da tabela (que
 *          consome os operandos restantes). JavaException é capturada a
 *          cada instrução: handleException procura um handler na
 *          exception_table subindo os frames; se não achar, re-lança
 *          para o nível externo (runMain imprime a não capturada).
 *
 */
void Interpreter::execute(size_t baseDepth) {
    while (frames_.size() > baseDepth) {
        Frame &f = frames_.back();
        f.opPc = f.pc;
        if (f.pc >= f.code->code.size()) {
            throw std::runtime_error("pc fora do bytecode");
        }
        const u1 op = f.code->code[f.pc];
        ++f.pc;
        try {
            (this->*table_[op])(f);
        } catch (const JavaException &je) {
            if (!handleException(je.ex, baseDepth)) {
                throw;
            }
        }
    }
}

/**
 * @brief  Procura handler de exceção na exception_table, subindo frames.
 *
 * @details Algoritmo: no frame do topo, percorre a exception_table em
 *          ordem; casa se start_pc <= opPc < end_pc e o catch_type é 0
 *          (finally) ou a classe da exceção é subclasse do catch_type.
 *          Achando: limpa a pilha de operandos, empilha a ref da exceção
 *          e desvia pc para handler_pc. Não achando: desempilha o frame
 *          e repete no chamador, até o piso.
 *
 * @return     true se encontrou handler; false se desempilhou até o piso.
 */
bool Interpreter::handleException(Ref ex, size_t floor) {
    ClassRuntime *exClass = nullptr;
    HeapObj *exObj = fromRef(ex);
    if (exObj != nullptr) {
        exClass = exObj->cls;
    }

    while (frames_.size() > floor) {
        Frame &f = frames_.back();
        for (std::size_t i = 0; i < f.code->exception_table.size(); ++i) {
            const ExceptionTableEntry &e = f.code->exception_table[i];
            if (f.opPc < e.start_pc || f.opPc >= e.end_pc) {
                continue;
            }
            if (e.catch_type == 0) {
                f.stack.clear();
                f.push(ex);
                f.pc = e.handler_pc;
                return true;
            }
            const std::string catchName = f.cp->className(e.catch_type);
            if (exClass != nullptr && area_.isSubclassOf(exClass, catchName)) {
                f.stack.clear();
                f.push(ex);
                f.pc = e.handler_pc;
                return true;
            }
        }
        frames_.pop_back();
    }
    return false;
}

/**
 * @brief  Imprime "Exception in thread main ..." e termina com código 1.
 * @details Formato: `Exception in thread "main" nome.com.pontos: mensagem`
 *          (sem o ": mensagem" quando a mensagem é nula). Vai para stderr
 *          depois de esvaziar stdout, para não intercalar saídas.
 */
void Interpreter::printUncaught(Ref ex) {
    std::cout.flush();
    std::string clsName = "?";
    std::string msg;
    HeapObj *ho = fromRef(ex);
    Object *obj = ho != nullptr && ho->kind == HK_OBJECT ? static_cast<Object *>(ho) : nullptr;
    if (obj != nullptr && obj->cls != nullptr) {
        clsName = dottedName(obj->cls->name);
        ClassRuntime *owner = nullptr;
        const FieldSlotInfo *fs = area_.findField(obj->cls, "detailMessage",
                                                  "Ljava/lang/String;", &owner);
        if (fs != nullptr && fs->slotIndex < static_cast<int>(obj->fields.size())) {
            const Ref msgRef = obj->fields[static_cast<std::size_t>(fs->slotIndex)];
            HeapObj *mo = fromRef(msgRef);
            JString *s = mo != nullptr && mo->kind == HK_STRING
                             ? static_cast<JString *>(mo)
                             : nullptr;
            if (s != nullptr) {
                msg = s->value;
            }
        }
    }
    std::fprintf(stderr, "Exception in thread \"main\" %s", clsName.c_str());
    if (!msg.empty()) {
        std::fprintf(stderr, ": %s", msg.c_str());
    }
    std::fprintf(stderr, "\n");
}

/**
 * @brief  Cria e lança uma exceção Java (usado pela JVM e pelas nativas).
 *
 * @details Algoritmo: carrega e inicializa a classe da exceção, aloca o
 *          objeto com instanceSlotCount slots zerados e grava a mensagem
 *          (não vazia) no campo detailMessage resolvido pela hierarquia
 *          sintética. Por fim lança JavaException, que o laço converte em
 *          desvio de handler ou em mensagem de não capturada.
 *
 */
void Interpreter::throwJava(const std::string &exClass, const std::string &msg) {
    ClassRuntime *c = area_.load(exClass);
    area_.ensureInitialized(c, *this);
    Object *o = new Object(c, c->instanceSlotCount);
    if (!msg.empty()) {
        ClassRuntime *owner = nullptr;
        const FieldSlotInfo *fs = area_.findField(c, "detailMessage", "Ljava/lang/String;", &owner);
        if (fs != nullptr && fs->slotIndex < static_cast<int>(o->fields.size())) {
            o->fields[static_cast<std::size_t>(fs->slotIndex)] = newString(msg);
        }
    }
    throw JavaException(toRef(o));
}

/**
 * @brief  Verifica se uma referência é instância do tipo alvo.
 * @details null nunca é instância. Arrays casam por descritor (ou são
 *          Object). Objetos usam isSubclassOf (classes + interfaces).
 * @return     true se compatível (checkcast passaria).
 */
bool Interpreter::isInstance(Ref r, const std::string &targetName) {
    if (r == 0) {
        return false;
    }
    HeapObj *o = fromRef(r);
    if (o == nullptr) {
        return false;
    }
    if (o->kind == HK_ARRAY) {
        Array *a = static_cast<Array *>(o);
        if (!targetName.empty() && targetName[0] == '[') {
            return arrayMatches(*a, targetName);
        }
        return targetName == "java/lang/Object";
    }
    if (o->cls == nullptr) {
        return false;
    }
    return area_.isSubclassOf(o->cls, targetName);
}

/**
 * @brief  Confere se um array casa com um descritor de tipo de array.
 * @details Compara o descritor do elemento: primitivo direto; classes
 *          pelo nome interno; subarrays pelo descritor completo guardado
 *          em elemClass (ex. "[I").
 * @return     true se o tipo dos elementos é compatível.
 */
bool Interpreter::arrayMatches(const Array &a, const std::string &target) {
    std::string desc;
    if (a.elemType == 'L') {
        desc = "[L" + a.elemClass + ";";
    } else if (a.elemType == '[') {
        desc = "[" + a.elemClass;
    } else {
        desc = "[" + std::string(1, a.elemType);
    }
    return arrayDescMatches(desc, target);
}

/**
 * @brief  Confere covariância entre descritores de array.
 * @details Algoritmo recursivo: descritores idênticos casam; para
 *          elementos de classe, a classe real precisa ser subclasse do
 *          alvo (String[] instanceof Object[]); subarrays comparam
 *          recursivamente; primitivos só casam com o mesmo primitivo.
 * @return     true se desc é subtipo de target.
 */
bool Interpreter::arrayDescMatches(const std::string &desc, const std::string &target) {
    if (desc == target) {
        return true;
    }
    if (desc.size() < 2 || target.size() < 2 || desc[0] != '[' || target[0] != '[') {
        return false;
    }
    const std::string de = desc.substr(1);
    const std::string te = target.substr(1);
    if (te[0] == 'L') {
        if (de[0] != 'L') {
            return false; // primitivo/subarray não é subtipo de classe
        }
        ClassRuntime *elemClass = area_.load(de.substr(1, de.size() - 2));
        return area_.isSubclassOf(elemClass, te.substr(1, te.size() - 2));
    }
    if (te[0] == '[') {
        return de[0] == '[' && arrayDescMatches(de, te);
    }
    return de[0] == te[0]; // primitivos: só o mesmo tipo
}
