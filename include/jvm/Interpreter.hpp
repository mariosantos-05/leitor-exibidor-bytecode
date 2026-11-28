#pragma once

#include <string>
#include <vector>

#include "bytecode_viewer/BytecodeDecoder.hpp"

#include "jvm/Frame.hpp"
#include "jvm/JavaException.hpp"
#include "jvm/MethodArea.hpp"
#include "jvm/Runtime.hpp"

/*
 * Interpreter.hpp
 * Máquina virtual: laço de execução e tabela de handlers.
 *
 * Cada instrução JVM é um método da classe Interpreter; a tabela table_[256]
 * indexa os handlers pelo opcode (despacho OO, sem switch gigante, conforme
 * a diretriz do professor). O laço execute() despacha até a pilha de frames
 * baixar ao nível base. Exceções Java são propagadas como JavaException
 * (C++) e convertidas em desvios para os handlers da exception_table.
 */

/**
 * @brief  Interpretador de bytecode JVM.
 *
 * @details Mantém a pilha de frames (std::vector<Frame>) e a área de
 *          métodos. O valor de retorno dos métodos vai direto para a pilha
 *          do frame chamador; invocações empilham um novo frame e o laço
 *          continua nele (sem recursão em C++). Nativas de classes
 *          sintéticas operam diretamente sobre o frame do chamador.
 */
class Interpreter {
public:
    /**
     * @brief  Cria o interpretador ligado a uma área de métodos.
     * @details Registra as classes sintéticas (String/StringBuilder) no
     *          runtime e inicializa a tabela de handlers.
     * @param[in] area  Área de métodos com o classpath configurado.
     */
    explicit Interpreter(MethodArea &area);

    /**
     * @brief  Executa o main(String[]) de uma classe e devolve o código de saída.
     *
     * @details Carrega a classe, roda o `<clinit>` (utilização ativa do
     *          main), cria o array de Strings com os argumentos do
     *          programa e invoca o método via invokeMethod. Exceções não
     *          capturadas são impressas em stderr no formato da JVM e o
     *          código de saída é 1.
     *
     * @param[in] mainClass    Nome interno da classe principal.
     * @param[in] programArgs  Argumentos repassados ao main (normalmente vazio).
     * @return     0 em execução normal; 1 se houve exceção não tratada.
     */
    int runMain(const std::string &mainClass, const std::vector<std::string> &programArgs);

    /**
     * @brief  Invoca um método Java empilhando um frame e executando até retornar.
     *
     * @details Usado por `<clinit>` e por nativas que precisam chamar código
     *          Java (ex.: println(Object) chamando toString()). Os
     *          argumentos já vêm na ordem dos locals (this em args[0],
     *          quando houver). O valor de retorno termina na pilha do
     *          frame chamador (frames_.back()).
     *
     * @param[in] c     Classe dona do método.
     * @param[in] m     Método a executar (precisa ter Code).
     * @param[in] args  Slots iniciais das variáveis locais, na ordem.
     */
    void invokeMethod(ClassRuntime *c, const MethodInfo *m, std::vector<Slot> &args);

    /**
     * @brief  Informa se um opcode possui handler implementado.
     * @param[in] opcode  Bytecode a consultar.
     * @return     true se implementado na tabela.
     */
    static bool isImplemented(u1 opcode);

    /**
     * @brief  Acesso à área de métodos (usado pelas nativas).
     * @return     Referência à MethodArea do interpretador.
     */
    MethodArea &area() { return area_; }

    /**
     * @brief  Frame do chamador, re-obtido após invokeMethod (nativas).
     * @details invokeMethod pode realocar frames_; nativas que invocam
     *          métodos Java devem usar esta função para acessar a pilha
     *          do chamador DEPOIS da chamada.
     * @return     Referência válida ao frame do topo (chamador da nativa).
     */
    Frame &callerFrame() { return frames_.back(); }

    /**
     * @brief  Cria e lança uma exceção Java (usado pela JVM e pelas nativas).
     * @details Carrega a classe da exceção, inicializa, aloca o objeto e
     *          grava a mensagem no campo detailMessage (slot absoluto
     *          definido pela hierarquia sintética Throwable).
     * @param[in] exClass  Nome interno (ex. "java/lang/ArithmeticException").
     * @param[in] msg      Mensagem ("" significa mensagem nula).
     */
    void throwJava(const std::string &exClass, const std::string &msg);

    /**
     * @brief  Verifica se uma referência é instância do tipo alvo.
     * @details Trata objetos (cadeia de classes + interfaces), arrays
     *          (descritores) e null (sempre falso).
     * @param[in] r           Referência a testar.
     * @param[in] targetName   Nome interno ou descritor de array do alvo.
     * @return     true se compatível (checkcast passaria).
     */
    bool isInstance(Ref r, const std::string &targetName);

    /**
     * @brief  Converte nome interno em nome com pontos.
     * @param[in] name  Nome interno ("java/lang/String").
     * @return     Nome dotted ("java.lang.String").
     */
    static std::string dottedName(const std::string &name);

private:
    typedef void (Interpreter::*Handler)(Frame &); ///< Tipo de um handler.

    /**
     * @brief  Preenche a tabela estática de handlers (uma vez).
     */
    static void initTable();

    /**
     * @brief  Laço principal: despacha handlers até baixar ao nível base.
     * @details Enquanto frames_.size() > baseDepth, guarda opPc, lê o
     *          opcode, avança o PC e chama o handler. JavaException é
     *          capturada por instrução e convertida em desvio de handler
     *          de exceção; sem handler, re-lança para o nível externo.
     * @param[in] baseDepth  Profundidade em que o laço para.
     */
    void execute(size_t baseDepth);

    /**
     * @brief  Procura handler de exceção na exception_table, subindo frames.
     * @details Em cada frame (do topo até o piso), percorre a tabela em
     *          ordem: se start_pc <= opPc < end_pc e o catch_type casa
     *          (0 = finally), limpa a pilha, empilha a exceção e desvia o
     *          pc para handler_pc. Frames sem handler são desempilhados.
     * @param[in] ex     Referência da exceção Java.
     * @param[in] floor  Número mínimo de frames a preservar.
     * @return     true se encontrou handler (execução continua); false se
     *             desempilhou até o piso sem encontrar.
     */
    bool handleException(Ref ex, size_t floor);

    /**
     * @brief  Imprime "Exception in thread main ..." e termina com código 1.
     * @param[in] ex  Referência da exceção não capturada.
     */
    void printUncaught(Ref ex);

    // Leitura de operandos do bytecode, avançando o pc do frame.
    u1 readU1(Frame &f);     ///< Lê 1 byte sem sinal.
    int8_t readS1(Frame &f); ///< Lê 1 byte com sinal.
    u2 readU2(Frame &f);     ///< Lê 2 bytes big-endian sem sinal.
    int16_t readS2(Frame &f); ///< Lê 2 bytes big-endian com sinal.
    int32_t readS4(Frame &f); ///< Lê 4 bytes big-endian com sinal.

    /**
     * @brief  Carrega uma constante do CP na pilha (ldc/ldc_w).
     * @details Suporta Integer, Float, String (internada) e Class
     *          (objeto sintético), que são os tipos que o javac emite.
     * @param[in,out] f      Frame corrente.
     * @param[in] index  Índice 1-based no constant pool.
     */
    void loadConstant(Frame &f, u2 index);

    /**
     * @brief  Parte comum dos invokes: resolve e despacha (nativa ou frame).
     * @details Se o alvo é nativa, chama-a com o frame do chamador (a
     *          nativa desempilha os argumentos e empilha o retorno). Se é
     *          método Java, desempilha nSlots argumentos, monta o frame
     *          (locals[0..n-1] na ordem original) e o empilha. ATENÇÃO:
     *          depois de empilhar, a referência f do chamador é inválida.
     * @param[in,out] f            Frame do chamador.
     * @param[in] resolveClass  Classe onde começa a resolução.
     * @param[in] name         Nome do método.
     * @param[in] desc         Descritor do método.
     * @param[in] hasThis      true se leva `this` (virtual/special/interface).
     */
    void dispatchInvoke(Frame &f, ClassRuntime *resolveClass, const std::string &name,
                         const std::string &desc, bool hasThis);

    /**
     * @brief  Resolve um Fieldref do constant pool e inicializa a classe.
     * @param[in] f      Frame corrente (constant pool).
     * @param[in] index  Índice do Fieldref no CP.
     * @param[out] owner Classe que declara o campo.
     * @return     Descrição do campo (slotIndex/isStatic/descriptor).
     */
    const FieldSlotInfo *resolveField(Frame &f, u2 index, ClassRuntime **owner);

    /**
     * @brief  Empilha o valor de um campo a partir de um vetor de slots.
     * @param[in,out] f     Frame destino.
     * @param[in] vec   Vetor (statics do dono ou fields do objeto).
     * @param[in] fs    Campo resolvido.
     */
    void pushFieldValue(Frame &f, const std::vector<Slot> &vec, const FieldSlotInfo *fs);

    /**
     * @brief  Desempilha o valor de um campo e grava no vetor de slots.
     * @param[in,out] f     Frame origem.
     * @param[in] vec   Vetor (statics do dono ou fields do objeto).
     * @param[in] fs    Campo resolvido.
     */
    void popFieldValue(Frame &f, std::vector<Slot> &vec, const FieldSlotInfo *fs);

    /**
     * @brief  Valida ref de array não nula (lança NullPointerException).
     * @param[in] r  Referência desempilhada.
     * @return     Ponteiro do Array.
     */
    Array *checkArray(Ref r);

    /**
     * @brief  Valida índice dentro do array (lança ArrayIndexOutOfBounds).
     * @param[in] a  Array acessado.
     * @param[in] i  Índice desempilhado.
     */
    void checkArrayIndex(const Array *a, int32_t i);

    /**
     * @brief  Confere se um array casa com um descritor de tipo de array.
     * @param[in] a        Array a testar.
     * @param[in] target   Descritor do alvo (ex. "[Ljava/lang/String;").
     * @return     true se o tipo dos elementos é compatível.
     */
    bool arrayMatches(const Array &a, const std::string &target);

    /**
     * @brief  Confere covariância entre descritores de array.
     * @details "[Ljava/lang/String;" casa com "[Ljava/lang/Object;"
     *          (elemento é subclasse) e "[[I" com "[[I"; primitivos só
     *          casam com o mesmo primitivo.
     * @param[in] desc    Descritor do array real.
     * @param[in] target  Descritor do alvo.
     * @return     true se desc é subtipo de target.
     */
    bool arrayDescMatches(const std::string &desc, const std::string &target);

    /**
     * @brief  Constrói recursivamente as dimensões de um multianewarray.
     * @param[in] desc    Descritor completo do array (ex. "[[I").
     * @param[in] dims    Número de dimensões informadas.
     * @param[in] counts  Contagens, da externa para a interna.
     * @return     Ref do array externo criado.
     */
    Ref buildMultiArray(const std::string &desc, int dims, const std::vector<int32_t> &counts);

    MethodArea &area_;              ///< Área de métodos (classpath e classes).
    std::vector<Frame> frames_;     ///< Pilha de frames (valor de retorno vai ao chamador).
    BytecodeDecoder decoder_;       ///< Para mnemônicos em mensagens de erro.

    // ------------------------------------------------------------------
    // Handlers (um método por instrução). A documentação completa de cada
    // handler fica junto da definição, nos arquivos Instructions_*.cpp.
    // ------------------------------------------------------------------
    void op_nop(Frame &f);
    void op_aconst_null(Frame &f);
    void op_iconst_m1(Frame &f);
    void op_iconst_0(Frame &f);
    void op_iconst_1(Frame &f);
    void op_iconst_2(Frame &f);
    void op_iconst_3(Frame &f);
    void op_iconst_4(Frame &f);
    void op_iconst_5(Frame &f);
    void op_lconst_0(Frame &f);
    void op_lconst_1(Frame &f);
    void op_fconst_0(Frame &f);
    void op_fconst_1(Frame &f);
    void op_fconst_2(Frame &f);
    void op_dconst_0(Frame &f);
    void op_dconst_1(Frame &f);
    void op_bipush(Frame &f);
    void op_sipush(Frame &f);
    void op_ldc(Frame &f);
    void op_ldc_w(Frame &f);
    void op_ldc2_w(Frame &f);

    void op_iload(Frame &f);
    void op_lload(Frame &f);
    void op_fload(Frame &f);
    void op_dload(Frame &f);
    void op_aload(Frame &f);
    void op_iload_0(Frame &f);
    void op_iload_1(Frame &f);
    void op_iload_2(Frame &f);
    void op_iload_3(Frame &f);
    void op_lload_0(Frame &f);
    void op_lload_1(Frame &f);
    void op_lload_2(Frame &f);
    void op_lload_3(Frame &f);
    void op_fload_0(Frame &f);
    void op_fload_1(Frame &f);
    void op_fload_2(Frame &f);
    void op_fload_3(Frame &f);
    void op_dload_0(Frame &f);
    void op_dload_1(Frame &f);
    void op_dload_2(Frame &f);
    void op_dload_3(Frame &f);
    void op_aload_0(Frame &f);
    void op_aload_1(Frame &f);
    void op_aload_2(Frame &f);
    void op_aload_3(Frame &f);

    void op_iaload(Frame &f);
    void op_laload(Frame &f);
    void op_faload(Frame &f);
    void op_daload(Frame &f);
    void op_aaload(Frame &f);
    void op_baload(Frame &f);
    void op_caload(Frame &f);
    void op_saload(Frame &f);

    void op_istore(Frame &f);
    void op_lstore(Frame &f);
    void op_fstore(Frame &f);
    void op_dstore(Frame &f);
    void op_astore(Frame &f);
    void op_istore_0(Frame &f);
    void op_istore_1(Frame &f);
    void op_istore_2(Frame &f);
    void op_istore_3(Frame &f);
    void op_lstore_0(Frame &f);
    void op_lstore_1(Frame &f);
    void op_lstore_2(Frame &f);
    void op_lstore_3(Frame &f);
    void op_fstore_0(Frame &f);
    void op_fstore_1(Frame &f);
    void op_fstore_2(Frame &f);
    void op_fstore_3(Frame &f);
    void op_dstore_0(Frame &f);
    void op_dstore_1(Frame &f);
    void op_dstore_2(Frame &f);
    void op_dstore_3(Frame &f);
    void op_astore_0(Frame &f);
    void op_astore_1(Frame &f);
    void op_astore_2(Frame &f);
    void op_astore_3(Frame &f);

    void op_iastore(Frame &f);
    void op_lastore(Frame &f);
    void op_fastore(Frame &f);
    void op_dastore(Frame &f);
    void op_aastore(Frame &f);
    void op_bastore(Frame &f);
    void op_castore(Frame &f);
    void op_sastore(Frame &f);

    void op_pop(Frame &f);
    void op_pop2(Frame &f);
    void op_dup(Frame &f);
    void op_dup_x1(Frame &f);
    void op_dup_x2(Frame &f);
    void op_dup2(Frame &f);
    void op_dup2_x1(Frame &f);
    void op_dup2_x2(Frame &f);
    void op_swap(Frame &f);

    void op_iadd(Frame &f);
    void op_ladd(Frame &f);
    void op_fadd(Frame &f);
    void op_dadd(Frame &f);
    void op_isub(Frame &f);
    void op_lsub(Frame &f);
    void op_fsub(Frame &f);
    void op_dsub(Frame &f);
    void op_imul(Frame &f);
    void op_lmul(Frame &f);
    void op_fmul(Frame &f);
    void op_dmul(Frame &f);
    void op_idiv(Frame &f);
    void op_ldiv(Frame &f);
    void op_fdiv(Frame &f);
    void op_ddiv(Frame &f);
    void op_irem(Frame &f);
    void op_lrem(Frame &f);
    void op_frem(Frame &f);
    void op_drem(Frame &f);
    void op_ineg(Frame &f);
    void op_lneg(Frame &f);
    void op_fneg(Frame &f);
    void op_dneg(Frame &f);
    void op_ishl(Frame &f);
    void op_lshl(Frame &f);
    void op_ishr(Frame &f);
    void op_lshr(Frame &f);
    void op_iushr(Frame &f);
    void op_lushr(Frame &f);
    void op_iand(Frame &f);
    void op_land(Frame &f);
    void op_ior(Frame &f);
    void op_lor(Frame &f);
    void op_ixor(Frame &f);
    void op_lxor(Frame &f);
    void op_iinc(Frame &f);

    void op_i2l(Frame &f);
    void op_i2f(Frame &f);
    void op_i2d(Frame &f);
    void op_l2i(Frame &f);
    void op_l2f(Frame &f);
    void op_l2d(Frame &f);
    void op_f2i(Frame &f);
    void op_f2l(Frame &f);
    void op_f2d(Frame &f);
    void op_d2i(Frame &f);
    void op_d2l(Frame &f);
    void op_d2f(Frame &f);
    void op_i2b(Frame &f);
    void op_i2c(Frame &f);
    void op_i2s(Frame &f);

    void op_lcmp(Frame &f);
    void op_fcmpl(Frame &f);
    void op_fcmpg(Frame &f);
    void op_dcmpl(Frame &f);
    void op_dcmpg(Frame &f);

    void op_ifeq(Frame &f);
    void op_ifne(Frame &f);
    void op_iflt(Frame &f);
    void op_ifge(Frame &f);
    void op_ifgt(Frame &f);
    void op_ifle(Frame &f);
    void op_if_icmpeq(Frame &f);
    void op_if_icmpne(Frame &f);
    void op_if_icmplt(Frame &f);
    void op_if_icmpge(Frame &f);
    void op_if_icmpgt(Frame &f);
    void op_if_icmple(Frame &f);
    void op_if_acmpeq(Frame &f);
    void op_if_acmpne(Frame &f);
    void op_goto(Frame &f);
    void op_jsr(Frame &f);
    void op_ret(Frame &f);
    void op_tableswitch(Frame &f);
    void op_lookupswitch(Frame &f);
    void op_ireturn(Frame &f);
    void op_lreturn(Frame &f);
    void op_freturn(Frame &f);
    void op_dreturn(Frame &f);
    void op_areturn(Frame &f);
    void op_return(Frame &f);

    void op_getstatic(Frame &f);
    void op_putstatic(Frame &f);
    void op_getfield(Frame &f);
    void op_putfield(Frame &f);
    void op_invokevirtual(Frame &f);
    void op_invokespecial(Frame &f);
    void op_invokestatic(Frame &f);
    void op_invokeinterface(Frame &f);

    void op_new(Frame &f);
    void op_newarray(Frame &f);
    void op_anewarray(Frame &f);
    void op_arraylength(Frame &f);
    void op_athrow(Frame &f);
    void op_checkcast(Frame &f);
    void op_instanceof(Frame &f);
    void op_monitorenter(Frame &f);
    void op_monitorexit(Frame &f);
    void op_wide(Frame &f);
    void op_multianewarray(Frame &f);
    void op_ifnull(Frame &f);
    void op_ifnonnull(Frame &f);
    void op_goto_w(Frame &f);
    void op_jsr_w(Frame &f);

    /**
     * @brief  Handler para opcodes sem implementação: erro e código 2.
     * @param[in] f  Frame corrente (para classe/método/pc na mensagem).
     */
    void op_unimplemented(Frame &f);

    static Handler table_[256]; ///< Tabela de despacho por opcode.
};
