# Decisões de projeto

Uma linha por decisão. Cada item resume uma escolha de implementação da JVM
e o motivo dela.

1. `resolveMethod` devolve a struct `MethodRef {info, owner, native}` em vez de um `findMethod` com parâmetro de saída — unifica métodos Java e métodos nativos numa única resolução.
2. `findField` casa nome **e** descritor (campos sombreados com tipos diferentes resolvem corretamente).
3. `runMain` recebe os argumentos do programa (`vector<string>`) para montar o `String[]` do `main`.
4. `throwJava` grava o `detailMessage` diretamente no slot (equivalente ao `<init>(String)` sintético).
5. Exceção em `<clinit>` propaga como a exceção original (sem `ExceptionInInitializerError`).
6. `monitorenter`/`monitorexit` desempilham e só checam `null` (threads fora do escopo do trabalho).
7. `StringBuffer` recebe as mesmas nativas do `StringBuilder` (o javac antigo emite `StringBuffer`).
8. Adicionadas sintéticas extras: `NumberFormatException`, `IndexOutOfBounds*`, `StringIndexOutOfBounds` (usadas por `parseInt`/`charAt`/`substring`).
9. Strings sintéticas guardam UTF-8 como bytes; `charAt`/`indexOf` operam por byte (ASCII nos testes).
10. `hashCode`/`toString` padrão usam o índice da `Ref` como hash (identidade).
11. `Somar.class` (sem `main`) fica como `[SKIP]` no script de testes — a `java` real também falha.
12. `ldc` de `CONSTANT_Class` empilha um objeto sintético simples (só o nome da classe).
13. A referência `Frame&` fica inválida após `push`/`pop` em `frames_` — handlers copiam antes; nativas que invocam métodos Java re-obtêm o frame via `callerFrame()`.
14. `invokespecial` resolve estaticamente na classe indicada no constant pool (o javac emite a superclasse em `super.m()`; sem regra `ACC_SUPER` extra).
