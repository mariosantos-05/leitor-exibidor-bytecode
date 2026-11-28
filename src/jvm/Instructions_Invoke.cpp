#include "jvm/Interpreter.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>

/*
 * Instructions_Invoke.cpp
 * Instruções de invocação de métodos.
 *
 * invokestatic resolve na classe indicada (com inicialização);
 * invokespecial resolve estaticamente na classe indicada (construtores,
 * private e super.m()); invokevirtual/invokeinterface despacham a partir
 * da classe REAL do objeto (polimorfismo/reescrita).
 */

/**
 * @brief  Parte comum dos invokes: resolve e despacha (nativa ou frame).
 *
 * @details Algoritmo: resolve o método subindo a hierarquia a partir de
 *          resolveClass. Se for nativa, chama-a com o frame do chamador —
 *          a nativa desempilha os argumentos e empilha o retorno. Se for
 *          método Java, desempilha nSlots argumentos (argSlots(desc) + 1
 *          para `this`), monta o frame novo com locals[0..n-1] na ordem
 *          original e o empilha em frames_. IMPORTANTE: depois do
 *          push_back a referência f do chamador fica inválida (o vector
 *          pode realocar) — nada pode tocá-la.
 *
 * @param[in,out] f            Frame do chamador.
 * @param[in] resolveClass  Classe onde começa a resolução.
 * @param[in] name         Nome do método.
 * @param[in] desc         Descritor do método.
 * @param[in] hasThis      true se leva `this` (virtual/special/interface).
 */
void Interpreter::dispatchInvoke(Frame &f, ClassRuntime *resolveClass,
                                const std::string &name, const std::string &desc,
                                bool hasThis) {
    MethodRef r = area_.resolveMethod(resolveClass, name, desc);
    if (r.owner == nullptr) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: metodo nao encontrado: %s.%s%s\n",
                     dottedName(resolveClass->name).c_str(), name.c_str(), desc.c_str());
        std::exit(4);
    }
    if (r.native != nullptr) {
        r.native(*this, f);
        return;
    }

    const MethodInfo *m = r.info;
    if (!m->has_code) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: metodo sem Code (abstrato?): %s.%s%s\n",
                     dottedName(r.owner->name).c_str(), name.c_str(), desc.c_str());
        std::exit(4);
    }

    const int n = argSlots(desc) + (hasThis ? 1 : 0);
    std::vector<Slot> args(static_cast<std::size_t>(n));
    for (int i = n - 1; i >= 0; --i) {
        args[static_cast<std::size_t>(i)] = f.pop();
    }

    Frame nf;
    nf.locals.assign(m->code.max_locals, 0);
    for (int i = 0; i < n; ++i) {
        nf.locals[static_cast<std::size_t>(i)] = args[static_cast<std::size_t>(i)];
    }
    nf.stack.reserve(m->code.max_stack);
    nf.cp = &r.owner->cf->constant_pool;
    nf.code = &m->code;
    nf.method = m;
    nf.cls = r.owner;
    frames_.push_back(nf);
}

/**
 * @brief  Resolve um Fieldref/Methodref do constant pool em nomes.
 * @details Helper local: devolve classe, nome e descritor referenciados.
 * @param[in] cp     Constant pool da classe dona do método.
 * @param[in] index  Índice da entrada (Fieldref ou Methodref).
 * @return     Trio (classe, nome, descritor).
 */
namespace {
struct RefNames {
    std::string cls;
    std::string name;
    std::string desc;
};

RefNames resolveRefNames(const ConstantPool &cp, u2 index) {
    const CpInfo &entry = cp.at(index);
    RefNames out;
    out.cls = cp.className(entry.index1);
    const CpInfo &nat = cp.at(entry.index2);
    out.name = cp.utf8(nat.index1);
    out.desc = cp.utf8(nat.index2);
    return out;
}
} // namespace

/**
 * @brief  Executa invokevirtual: despacho dinâmico pela classe real.
 *
 * @details Algoritmo: lê o índice do Methodref, espreita `this` no topo
 *          (null → NullPointerException) e resolve nome+descritor a
 *          partir da classe REAL do objeto (fromRef(this)->cls),
 *          subindo a hierarquia — isso implementa herança, polimorfismo
 *          e reescrita.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (empilha frame da chamada ou executa nativa).
 * @see Interpreter::dispatchInvoke
 */
void Interpreter::op_invokevirtual(Frame &f) {
    const u2 index = readU2(f);
    const RefNames names = resolveRefNames(*f.cp, index);
    // `this` fica ABAIXO dos argumentos: profundidade argSlots(desc).
    const std::size_t argc = static_cast<std::size_t>(argSlots(names.desc));
    if (f.stack.size() < argc + 1 || f.stack[f.stack.size() - 1 - argc] == 0) {
        throwJava("java/lang/NullPointerException", "");
        return;
    }
    HeapObj *obj = fromRef(f.stack[f.stack.size() - 1 - argc]);
    ClassRuntime *start = obj != nullptr ? obj->cls : nullptr;
    if (start == nullptr) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: invokevirtual em objeto sem classe\n");
        std::exit(4);
    }
    dispatchInvoke(f, start, names.name, names.desc, true);
}

/**
 * @brief  Executa invokespecial: resolução estática na classe indicada.
 *
 * @details Algoritmo: lê o Methodref e resolve nome+descritor a partir
 *          da classe indicada no CP (construtores <init>, métodos
 *          private e super.metodo() — o javac emite a superclasse como
 *          classe indicada), sem olhar a classe real do objeto.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (empilha frame da chamada ou executa nativa).
 * @see Interpreter::dispatchInvoke
 */
void Interpreter::op_invokespecial(Frame &f) {
    const u2 index = readU2(f);
    const RefNames names = resolveRefNames(*f.cp, index);
    ClassRuntime *start = area_.load(names.cls);
    dispatchInvoke(f, start, names.name, names.desc, true);
}

/**
 * @brief  Executa invokestatic: método de classe, com <clinit>.
 *
 * @details Algoritmo: lê o Methodref, carrega e INICIALIZA a classe
 *          indicada (primeira utilização ativa roda o <clinit>) e
 *          resolve estaticamente. Não leva `this`.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (empilha frame da chamada ou executa nativa).
 * @see Interpreter::dispatchInvoke
 */
void Interpreter::op_invokestatic(Frame &f) {
    const u2 index = readU2(f);
    const RefNames names = resolveRefNames(*f.cp, index);
    ClassRuntime *start = area_.load(names.cls);
    area_.ensureInitialized(start, *this);
    dispatchInvoke(f, start, names.name, names.desc, false);
}

/**
 * @brief  Executa invokeinterface: despacho dinâmico igual ao virtual.
 *
 * @details Algoritmo: lê o índice do InterfaceMethodref e os bytes
 *          count/0 (apenas pulados, sem uso), espreita `this` e resolve
 *          a partir da classe real do objeto — para o projeto, métodos
 *          de interface são despachados como virtuais.
 *
 * @param[in,out] f  Frame corrente.
 * @return     Nada (empilha frame da chamada ou executa nativa).
 * @see Interpreter::dispatchInvoke
 */
void Interpreter::op_invokeinterface(Frame &f) {
    const u2 index = readU2(f);
    readU2(f); // count e 0: ignorados conforme a especificação.
    const RefNames names = resolveRefNames(*f.cp, index);
    // `this` fica ABAIXO dos argumentos: profundidade argSlots(desc).
    const std::size_t argc = static_cast<std::size_t>(argSlots(names.desc));
    if (f.stack.size() < argc + 1 || f.stack[f.stack.size() - 1 - argc] == 0) {
        throwJava("java/lang/NullPointerException", "");
        return;
    }
    HeapObj *obj = fromRef(f.stack[f.stack.size() - 1 - argc]);
    ClassRuntime *start = obj != nullptr ? obj->cls : nullptr;
    if (start == nullptr) {
        std::cout.flush();
        std::fprintf(stderr, "Erro: invokeinterface em objeto sem classe\n");
        std::exit(4);
    }
    dispatchInvoke(f, start, names.name, names.desc, true);
}
