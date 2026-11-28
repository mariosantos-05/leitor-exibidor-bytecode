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
15. Arrays recebem `cls = java/lang/Object` (injetado por `runtimeSetArrayClass` no ctor do interpretador): `invokevirtual`/`invokeinterface` despacham `clone`/`getClass`/`hashCode`/`equals`/`toString` em arrays; `checkcast`/`instanceof` continuam casando arrays pelo `elemType` ANTES da classe.
16. `Object.clone` é nativo e faz cópia rasa: arrays copiam tipo/length/dados (elementos de referência apontam para os mesmos objetos); objetos copiam os campos (`super.clone()`); demais estruturas lançam `CloneNotSupportedException`.
17. Objetos-classe (`ClassObj`) são internados por nome (`classObject`): `getClass()` e `ldc` de classe devolvem o MESMO `Ref` para o mesmo tipo, como na JVM real.
18. `resolveMethod` procura métodos default nas superinterfaces (recursivamente, com guarda contra ciclos) somente DEPOIS da cadeia de superclasses — métodos de classe sombreiam defaults e o default mais específico sombreia o herdado (JLS 8). Métodos static de interface resolvem na fase da cadeia.
19. `java/lang/Enum` sintética: `<init>(String,I)` guarda name/ordinal nos slots herdados pelo enum do usuário; `valueOf(Class,String)` devolve o campo static da constante; `values()` funciona via clone de array; a classe `$SwitchMap` do switch em enum é um `.class` normal do javac — só precisava de `ordinal()` + clone.
20. Wrappers `Integer`/`Character`/`Boolean` sintéticos com campo `value` de instância: `valueOf` cria um objeto novo (sem o cache −128..127 do Java real — `equals` compara valores; `==` entre boxed não é confiável).
21. `objectText` invoca também `toString` NATIVO (frame temporário carregando só o `this`), além do `toString` escrito pelo usuário — `println(Object)`, `append(Object)` e `String.valueOf(Object)` imprimem o valor de wrappers e enums, não `Nome@hash`.
22. `Math.round` segue o Java: `floor(x + 0.5)` com saturação (`round(-2.5) = -2`; NaN → 0; ±infinito → MAX/MIN do tipo).
23. `java/util/Objects.requireNonNull` simulado (idiom do javac novo ao montar classe interna não estática); o idiom antigo (`Object.getClass()` como null-check) já funcionava pelo despacho normal.
24. `Class.getName` pontua o nome da classe dentro de descritores de array (`[Ljava.lang.String;`), como na JVM real; `Character.isDigit`/`isLetter`/`toUpperCase` ficam em ASCII (a String sintética é por bytes).
