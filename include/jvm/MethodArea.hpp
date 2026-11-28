#pragma once

#include "bytecode_viewer/ClassReader.hpp"

#include <map>
#include <string>
#include <vector>

#include "jvm/Value.hpp"

class Interpreter; // Definida em Interpreter.hpp
struct Frame;      // Definida em Frame.hpp

/*
 * MethodArea.hpp
 * Área de métodos: classes carregadas, layout de campos e resolução.
 *
 * Cada classe (do disco ou sintética) vira uma ClassRuntime. A resolução
 * de campos e métodos SOBE pela cadeia de superclasses — os campos
 * herdados não são copiados para a subclasse; a descrição fica na classe
 * mãe, conforme a diretriz do professor.
 */

/**
 * @brief  Ponteiro para função nativa que simula um método de classe sintética.
 *
 * @details A nativa recebe o interpretador e o frame do CHAMADOR: ela
 *          mesma desempilha os argumentos da pilha do chamador e empilha
 *          o valor de retorno (ou nada, para void).
 */
typedef void (*NativeFn)(Interpreter &, Frame &);

/**
 * @brief  Descrição de um campo declarado por uma classe.
 *
 * @details `slotIndex` é o índice absoluto do campo: nos campos de
 *          instância, já inclui a base herdada (instanceSlotBase da
 *          superclasse); nos estáticos, indexa o vetor `statics` da
 *          própria classe. long/double ocupam 2 slots consecutivos.
 */
struct FieldSlotInfo {
    std::string name;       ///< Nome simples do campo.
    std::string descriptor; ///< Descritor JVM do campo ('I', 'J', 'Ljava/lang/String;', ...).
    int slotIndex;          ///< Índice do primeiro slot (absoluto p/ instância).
    bool isStatic;          ///< true para campo static.

    /**
     * @brief  Constrói a descrição de um campo.
     */
    FieldSlotInfo()
        : slotIndex(0), isStatic(false) {}
};

/**
 * @brief  Classe carregada em tempo de execução (do disco ou sintética).
 *
 * @details Guarda o ClassFile original (sem cópias do bytecode), a cadeia
 *          de superclasses, o layout de campos próprios e os valores dos
 *          campos estáticos. Classes sintéticas (java/lang etc.) têm cf ==
 *          nullptr e métodos registrados em nativeMethods.
 */
struct ClassRuntime {
    std::string name;              ///< Nome interno ("pkg/Nome").
    ClassFile *cf;                 ///< Estrutura lida do .class; nullptr p/ sintéticas.
    ClassRuntime *super;           ///< Superclasse; nullptr só para java/lang/Object.
    bool synthetic;                ///< true para classes simuladas em C++.
    bool initialized;              ///< `<clinit>` já executado?
    std::vector<Slot> statics;     ///< Valores dos campos static DESTA classe.
    std::vector<FieldSlotInfo> ownFields;    ///< Campos declarados AQUI.
    int instanceSlotBase;          ///< Total de slots de instância da superclasse.
    int instanceSlotCount;         ///< base + slots próprios (long/double = 2).
    std::vector<std::string> interfaceNames; ///< Interfaces declaradas (nomes internos).
    std::map<std::string, NativeFn> nativeMethods; ///< "nome:descritor" -> nativa (sintéticas).

    /**
     * @brief  Inicializa a classe com valores padrão.
     */
    ClassRuntime()
        : cf(nullptr), super(nullptr), synthetic(false), initialized(false),
          instanceSlotBase(0), instanceSlotCount(0) {}
};

/**
 * @brief  Resultado unificado da resolução de um método.
 *
 * @details Um método ou é Java (info != nullptr e a nativa é nula) ou é
 *          uma nativa de classe sintética (native != nullptr e info é
 *          nulo). owner é a classe que declara o método — usada para
 *          despacho dinâmico e mensagens de erro.
 */
struct MethodRef {
    const MethodInfo *info; ///< MethodInfo no ClassFile; nullptr se nativa.
    ClassRuntime *owner;    ///< Classe que declara o método; nullptr se não achou.
    NativeFn native;        ///< Função nativa; nullptr se método Java.

    /**
     * @brief  Zera a resolução (método não encontrado).
     */
    MethodRef()
        : info(nullptr), owner(nullptr), native(nullptr) {}
};

/**
 * @brief  Carrega classes do classpath, mantém o registro e resolve membros.
 *
 * @details A área de métodos procura `<dir>/<Nome>.class`, carrega a
 *          superclasse antes da subclasse e calcula o layout de campos.
 *          Nomes começando com "java/" viram classes sintéticas: as
 *          conhecidas (Object, String, StringBuilder, System, PrintStream,
 *          Math, Integer e as exceções) são registradas por Natives.cpp;
 *          as demais são criadas vazias para que chamadas não mapeadas
 *          produzam um erro claro de nativa não suportada.
 */
class MethodArea {
public:
    /**
     * @brief  Cria a área apontando para o diretório do classpath.
     * @param[in] classpathDir  Diretório onde procurar os arquivos .class.
     */
    explicit MethodArea(const std::string &classpathDir);

    /**
     * @brief  Carrega (ou recupera) uma classe pelo nome interno.
     *
     * @details Carrega a superclasse primeiro. Não executa `<clinit>`
     *          (isso é feito por ensureInitialized na primeira
     *          utilização ativa). Nomes "java/..." não registrados viram
     *          sintéticas vazias.
     * @param[in] className  Nome interno ("pkg/Nome").
     * @return     ClassRuntime da classe carregada.
     * @throws std::runtime_error se o arquivo não existir ou for inválido.
     */
    ClassRuntime *load(const std::string &className);

    /**
     * @brief  Executa `<clinit>` da superclasse e depois da classe, uma vez.
     *
     * @details Marca initialized ANTES de executar (guarda contra
     *          `<clinit>` recursivo). Classes sintéticas já nascem
     *          inicializadas.
     * @param[in] c   Classe a inicializar.
     * @param[in] vm  Interpretador (para invocar o `<clinit>`).
     */
    void ensureInitialized(ClassRuntime *c, Interpreter &vm);

    /**
     * @brief  Resolve um método por nome e descritor subindo a hierarquia.
     *
     * @details Em cada classe da cadeia: primeiro procura nos métodos do
     *          ClassFile, depois nas nativas (classes sintéticas).
     * @param[in] c     Classe onde começa a busca.
     * @param[in] name  Nome do método (ex. "println", "<init>").
     * @param[in] desc  Descritor do método.
     * @return     Resolução; owner == nullptr significa não encontrado.
     */
    MethodRef resolveMethod(ClassRuntime *c, const std::string &name, const std::string &desc);

    /**
     * @brief  Resolve um campo por nome e descritor subindo a hierarquia.
     *
     * @details O slotIndex devolvido é o absoluto definido na classe que
     *          declara o campo — o mesmo índice serve para o vetor
     *          `statics` do dono (campo static) ou para o vetor `fields`
     *          do objeto (campo de instância).
     * @param[in] c     Classe onde começa a busca.
     * @param[in] name  Nome do campo.
     * @param[in] desc  Descritor do campo.
     * @param[out] owner Recebe a classe que declara o campo.
     * @return     Descrição do campo, ou nullptr se não encontrado.
     */
    const FieldSlotInfo *findField(ClassRuntime *c, const std::string &name,
                                   const std::string &desc, ClassRuntime **owner);

    /**
     * @brief  Verifica se a classe é subclasse (ou implementadora) do alvo.
     *
     * @details Sobe pela cadeia de superclasses e, em cada nível, confere
     *          as interfaces declaradas (recursivamente, para interfaces
     *          que estendem interfaces).
     * @param[in] c           Classe candidata.
     * @param[in] targetName  Nome interno do alvo ("java/lang/Comparable").
     * @return     true se c é do alvo, subclasse ou implementadora.
     */
    bool isSubclassOf(ClassRuntime *c, const std::string &targetName);

    /**
     * @brief  Devolve uma classe já carregada, ou nullptr.
     * @param[in] className  Nome interno da classe.
     * @return     ClassRuntime registrada, ou nullptr.
     */
    ClassRuntime *findLoaded(const std::string &className);

    /**
     * @brief  Registra uma classe sintética criada por Natives.cpp.
     *
     * @details Insere na tabela interna; usado apenas na inicialização
     *          das classes java/lang e afins simuladas.
     * @param[in] c  Classe sintética já configurada.
     * @return     O próprio ponteiro registrado.
     */
    ClassRuntime *registerSynthetic(ClassRuntime *c);

private:
    /**
     * @brief  Confere se a classe implementa o alvo (direta ou indiretamente).
     * @param[in] k           Classe cujas interfaces serão examinadas.
     * @param[in] targetName  Nome interno do alvo.
     * @return     true se alguma interface (ou ancestral dela) é o alvo.
     */
    bool implementsInterface(ClassRuntime *k, const std::string &targetName);

    /**
     * @brief  Calcula o layout de campos de uma classe lida do disco.
     *
     * @details Atribui slotIndex a partir da base herdada para campos de
     *          instância e a partir de 0 para estáticos; aplica os
     *          atributos ConstantValue na preparação.
     * @param[in,out] c  Classe cujo ClassFile já foi lido.
     */
    void layoutFields(ClassRuntime *c);

    std::string dir_;                        ///< Diretório do classpath.
    std::map<std::string, ClassRuntime *> classes_; ///< Registro de classes carregadas.
};
