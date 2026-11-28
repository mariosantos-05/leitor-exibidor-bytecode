# Arquitetura da JVM

Este documento descreve a arquitetura do interpretador JVM do projeto
(Software Básico, UnB 2026/2). O objetivo é explicar o fluxo de execução,
o tratamento de exceções e as principais estruturas de dados usadas.

## Visão geral

O interpretador está dividido em quatro blocos:

- **Leitor de bytecode** (`include/bytecode_viewer/`, `src/bytecode_viewer/`):
  lê o arquivo `.class` e expõe as estruturas (`ClassFile`, constant pool,
  métodos, `Code`). É reutilizado tanto pelo leitor-exibidor quanto pela JVM.
- **Área de métodos** (`MethodArea`): carrega classes do disco, registra
  classes sintéticas (`java/lang/...`) e resolve campos e métodos.
- **Interpretador** (`Interpreter`, `Frame`): laço de execução com uma
  tabela de 256 handlers (um por opcode).
- **Runtime** (`Value`, `Runtime`, `Natives`): slots de 32 bits, tabela
  global de referências, objetos/arrays/Strings sintéticos e as funções
  nativas que simulam a API do Java usada nos testes.

## Fluxo de execução

```
main (src/cli/jvm_main.cpp)
  └─ jvm -i NomeDaClasse -d dir [args...]
       ├─ ClassReader::readFile        valida versão (major 45..52) e nome do arquivo x classe
       └─ MethodArea::load(mainClass)  lê o .class e carrega a superclasse (recursivamente)
            │
            ├─ Interpreter::runMain(mainClass, programArgs)
            │    ├─ MethodArea::ensureInitialized      executa <clinit> uma única vez
            │    ├─ monta o String[] do main           a partir de programArgs
            │    └─ invokeMethod(main)                 empilha o primeiro frame
            │         └─ execute(baseDepth)            LAÇO PRINCIPAL
            │              ├─ lê o opcode (opPc = pc antes de avançar)
            │              ├─ table_[opcode](frame)     despacho via tabela de 256 handlers
            │              │    └─ Instructions_*.cpp   implementação de cada instrução
            │              ├─ dispatchInvoke(...)       invokevirtual/invokestatic/...
            │              │    ├─ alvo nativo?  → Natives.cpp (opera no frame do chamador)
            │              │    └─ alvo Java?    → empilha um NOVO frame e continua o laço
            │              └─ retorno (ireturn/areturn/return/...) → empilha no CHAMADOR
            └─ fim: frames_.size() == baseDepth
```

### Diagrama de sequência (Mermaid)

```mermaid
sequenceDiagram
    participant M as main (jvm_main.cpp)
    participant MA as MethodArea
    participant VM as Interpreter
    participant F as Frame(s)
    participant I as Instructions_*.cpp
    participant N as Natives.cpp

    M->>MA: load("Fatorial")
    MA->>MA: carrega superclasse (Object)
    M->>VM: runMain("Fatorial", args)
    VM->>MA: ensureInitialized(Fatorial)
    MA->>VM: invokeMethod(<clinit>)
    VM->>VM: execute(base)
    VM->>F: push frame do main
    loop enquanto houver frames acima de base
        VM->>F: lê opcode em pc (opPc = pc)
        VM->>I: table_[opcode](frame)
        alt invoke de método Java
            I->>VM: dispatchInvoke()
            VM->>F: empilha novo frame
        else invoke de nativa
            I->>N: fn(vm, frame do chamador)
            N-->>F: desempilha args, empilha retorno
        else retorno
            I->>F: pop frame, empilha valor no chamador
        end
    end
    VM-->>M: código de saída (0 ok / 1 exceção)
```

### O laço principal

O coração da execução é `Interpreter::execute(size_t baseDepth)`. Ele é
iterativo (não usa recursão em C++): a pilha de chamadas é representada por
`frames_` (`std::vector<Frame>`). Em cada iteração:

1. Guarda-se `opPc = pc` (o pc da instrução **em despacho**); isso é
   necessário porque a JVM define os intervalos `start_pc..end_pc` da
   `exception_table` em relação ao pc da instrução que falhou.
2. Lê-se o opcode em `code[pc]` e avança-se o `pc`.
3. Chama-se `table_[opcode](frames_.back())`.
4. Invocações empilham um novo `Frame`; retornos desempilham e escrevem o
   valor de retorno na pilha do chamador.

### Despacho por tabela de handlers

Cada instrução é um método membro `void Interpreter::op_xxx(Frame &f)`,
implementado nos arquivos `Instructions_*.cpp` (Const, LoadStore, Stack,
Math, Conv, Compare, Control, Object, Invoke, Array). A tabela estática
`table_[256]` mapeia cada opcode ao seu handler. Opcodes sem implementação
apontam para `op_unimplemented`, que emite uma mensagem clara e termina com
código 2.

## Tratamento de exceções

Exceções Java percorrem o código C++ como a struct `JavaException`, que
carrega apenas a `Ref` do objeto `Throwable` alocado na heap sintética.

```
athrow (ou exceção gerada pela JVM, ex.: idiv por zero)
  └─ throwJava / athrow  →  lança JavaException(ref)
       └─ execute() captura por instrução
            └─ handleException(ex, floor)
                 ├─ percorre a exception_table do frame do topo
                 │    critério: start_pc <= opPc < end_pc  E  catch_type casa
                 │    (catch_type == 0  representa finally / catch-all)
                 ├─ achou: limpa a pilha, empilha a exceção, desvia pc para handler_pc
                 └─ não achou: desempilha o frame e sobe para o chamador
                      └─ sem handler até o piso (base/frames do main):
                           printUncaught → stderr "Exception in thread main ..."
                           → código de saída 1
```

O `athrow` de `null` é convertido em `NullPointerException` antes de
propagar (a `Ref` de uma `JavaException` nunca é 0). Exceções lançadas
durante `<clinit>` propagam-se como a exceção original (não há
`ExceptionInInitializerError`, ver `docs/DECISOES.md`).

## Estruturas de dados

### Frame

`Frame` (include/jvm/Frame.hpp) representa o estado de um método ativo:

- `locals` — vetor de `Slot` com tamanho `max_locals` (vindos do `Code`).
- `stack` — pilha de operandos com capacidade reservada `max_stack`.
- `cp` — ponteiro para o constant pool da classe dona.
- `code` — ponteiro para o `CodeAttribute` (o bytecode **não** é copiado).
- `pc` — contador de programa (índice no vetor `code`).
- `opPc` — pc da instrução em despacho (usado pela busca de handlers).
- `method`, `cls` — método e classe dona (para mensagens de erro/despacho).

### ClassRuntime

`ClassRuntime` (include/jvm/MethodArea.hpp) é a representação de uma classe
carregada em tempo de execução:

- `statics` — valores dos campos `static` **desta** classe.
- `ownFields` — `FieldSlotInfo` dos campos declarados aqui (nome, descritor,
  `slotIndex`, `isStatic`).
- `instanceSlotBase` — total de slots de instância herdados da superclasse.
- `instanceSlotCount` — `base` + slots próprios (`long`/`double` = 2 slots).
- `nativeMethods` — mapa `"nome:descritor" -> NativeFn` das classes sintéticas.
- `super`, `interfaceNames`, `initialized`, `synthetic`, `cf`.

A resolução de campos e métodos **sobe pela cadeia de superclasses**: campos
herdados não são copiados para a subclasse; a descrição permanece na classe
mãe (diretriz do professor).

### Object

`Object` (include/jvm/Runtime.hpp) é uma instância de classe Java. Seu vetor
`fields` tem tamanho `instanceSlotCount` e usa **slots absolutos**: o índice
de um campo é definido pela classe que o declara, de modo que o mesmo vetor
serve para a hierarquia inteira (superclasse + subclasse).

### Array

`Array` guarda um array unidimensional nos tamanhos reais do tipo:

- `elemType` — `'Z'`,`'B'`,`'C'`,`'S'`,`'I'`,`'F'`,`'J'`,`'D'`,`'L'`(objeto),`'['`(array).
- `elemClass` — descritor/nome do elemento para `'L'`/`'['`.
- `length` — número de elementos.
- `data` — bytes dos elementos (1/2/4/8 bytes por elemento).

Arrays multidimensionais são arrays de `Ref` para arrays internos
(`multianewarray`).

### Strings e Strings internadas

- `JString` — `java/lang/String` sintética; o conteúdo fica em `value`
  (UTF-8). Literais (`ldc` de `CONSTANT_String`) são **internados**: dois
  literais iguais devolvem a mesma `Ref`, reproduzindo o pool de strings da
  JVM.
- `JStringBuilder` — usado pela concatenação do javac (`new
  StringBuilder().append(...)...toString()`). Strings criadas em runtime
  (`concat`, `valueOf`, `toString`) **não** são internadas. `StringBuffer`
  recebe as mesmas nativas.

### Tabela global de referências

Em `Value.hpp`, `Ref` é um `u4` que indexa uma tabela global de objetos
(`toRef`/`fromRef`). O índice **0 é reservado para `null`**. Assim uma
referência ocupa um único slot de 32 bits em qualquer arquitetura (32 ou 64
bits). A tabela nunca é compactada nem liberada — não há GC.

## Modelo de slots

- Todo `Slot` tem **32 bits** (`u4`), tanto nas variáveis locais quanto na
  pilha de operandos.
- `long` e `double` (categoria 2) ocupam **dois slots**; a convenção é que o
  slot de índice **menor** guarda a parte **alta** (`hi`) e o seguinte a parte
  **baixa** (`lo`).
- Referências ocupam **um slot** via tabela global de objetos (`0 == null`).
- Conversões float↔bits usam `memcpy` (nunca cast de ponteiro), evitando
  comportamento indefinido e respeitando o strict aliasing do C++.

## Invocação de métodos e nativas

`dispatchInvoke` é a parte comum dos quatro `invoke*`:

- Se o alvo é **nativo** (classe sintética), a `NativeFn` é chamada com o
  frame do **chamador**; a própria nativa desempilha os argumentos e empilha
  o retorno.
- Se o alvo é **método Java**, desempilham-se `nSlots` argumentos, monta-se o
  novo `Frame` (locais na ordem original, `this` em `args[0]`) e o empilha-se.

> Atenção: empilhar em `frames_` pode realocar o vetor e invalidar a
> referência `Frame&` do chamador. Handlers copiam o que precisam antes de
> chamar; nativas que invocam métodos Java re-obtêm o frame via
> `callerFrame()`. Ver `docs/DECISOES.md` (item 13).

## Nativas sintéticas

As classes `java/lang` e `java/io` usadas pelos testes são simuladas por
funções C++ em `Natives.cpp` (registradas em `nativeMethods`). Exemplos:
`System.out.println`, `StringBuilder.append/toString`, `Math.*`,
`Integer.parseInt`, `String.charAt/length/substring/indexOf`, além da
hierarquia de exceções. A API é limitada ao que os programas de teste usam
(ver `docs/DECISOES.md`).
