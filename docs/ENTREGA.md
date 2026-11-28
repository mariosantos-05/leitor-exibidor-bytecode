# Entrega da JVM — Grupo <nº>

## Membros e atividades

| Membro | Matrícula | Atividades |
|---|---|---|
| Ian Aldo Serwy Gonzales | | `<PREENCHER>` |
| Mario Augusto Vieira dos Santos | | `<PREENCHER>` |
| Raul Myron Silva Amorim | 200049712 | Coordenação e planejamento da arquitetura do interpretador (plano de execução por fases); correção da exibição do leitor conforme a planilha do professor (constantes numéricas, tabelas de switch, operandos com sinal, flags de acesso, campos e tabela de exceções); integração, revisão e validação dos testes (suíte Java T01–T12 e testes extras R1–R5). |
| Susannah Gurgel Soares dos Santos | | `<PREENCHER>` |
| Thiago Cardoso Pinheiro Dias | | `<PREENCHER>` |

## Ambiente

- GCC: `g++ (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0` / MinGW: `i686-w64-mingw32-g++ (GCC) 13-win32` (validado por cross-compile + execução sob Wine; o executável liga o runtime estaticamente — não precisa de DLLs)
- Flags: -std=c++11 -Wall -Wextra [-m32 opcional]

## Como compilar e executar

### Linux

```bash
# Configurar e compilar (sem documentação para agilizar)
cmake -S . -B build -DBUILD_DOCS=OFF
cmake --build build -j

# Testes
cd build && ctest --output-on-failure
```

### Windows / MinGW (32 bits)

```bash
# No prompt do MSYS2 (mingw32) ou com o MinGW-i686 no PATH
cmake -S . -B build -G "MinGW Makefiles" -DJVM_32BIT=ON -DBUILD_DOCS=OFF
cmake --build build -j
cd build && ctest --output-on-failure
```

### Uso do executável `jvm`

```bash
# Leitor-exibidor (mesma saída do bytecode_viewer_cli)
./build/src/jvm -e examples/fatorial.class

# Interpretador: executa o main da classe (procura no -d, padrão ".")
./build/src/jvm -i fatorial -d examples

# Interpretador com argumentos para o main(String[])
./build/src/jvm -i fatorial -d examples 10

# Lista os bytecodes sem handler implementado
./build/src/jvm --unimplemented

# Ajuda
./build/src/jvm --help
```

Windows (MinGW): troque `./build/src/jvm` por `build\src\jvm.exe`.

## Bytecodes não implementados

Saída de `./build/src/jvm --unimplemented`:

```
0xBA invokedynamic
0xCA breakpoint
0xCB op_0xCB
0xCC op_0xCC
0xCD op_0xCD
0xCE op_0xCE
0xCF op_0xCF
0xD0 op_0xD0
0xD1 op_0xD1
0xD2 op_0xD2
0xD3 op_0xD3
0xD4 op_0xD4
0xD5 op_0xD5
0xD6 op_0xD6
0xD7 op_0xD7
0xD8 op_0xD8
0xD9 op_0xD9
0xDA op_0xDA
0xDB op_0xDB
0xDC op_0xDC
0xDD op_0xDD
0xDE op_0xDE
0xDF op_0xDF
0xE0 op_0xE0
0xE1 op_0xE1
0xE2 op_0xE2
0xE3 op_0xE3
0xE4 op_0xE4
0xE5 op_0xE5
0xE6 op_0xE6
0xE7 op_0xE7
0xE8 op_0xE8
0xE9 op_0xE9
0xEA op_0xEA
0xEB op_0xEB
0xEC op_0xEC
0xED op_0xED
0xEE op_0xEE
0xEF op_0xEF
0xF0 op_0xF0
0xF1 op_0xF1
0xF2 op_0xF2
0xF3 op_0xF3
0xF4 op_0xF4
0xF5 op_0xF5
0xF6 op_0xF6
0xF7 op_0xF7
0xF8 op_0xF8
0xF9 op_0xF9
0xFA op_0xFA
0xFB op_0xFB
0xFC op_0xFC
0xFD op_0xFD
0xFE op_0xFE
0xFF op_0xFF
```

Comentário: a especificação define **202 instruções válidas** (opcodes
0x00–0xC9). Desses, **201 têm handler implementado** — todas menos
`invokedynamic` (0xBA). A saída acima lista 55 entradas porque o comando
percorre os 256 opcodes possíveis: além do `invokedynamic`, aparecem os
54 opcodes reservados ou não definidos pela especificação (0xCA
`breakpoint`, 0xCB–0xFE e 0xFF `impdep2`), que estão fora da faixa válida
e não são exigidos. Esses opcodes não têm uso em bytecode gerado pelo
javac para os programas suportados; o único válido sem implementação é o
`invokedynamic`.

## Limitações conhecidas

- Sem threads/monitores reais (`monitorenter`/`monitorexit` só checam `null`).
- Sem GC — objetos nunca são desalocados até o fim do processo.
- Strings são tratadas como bytes ASCII (`charAt`/`indexOf` operam por byte).
- `invokedynamic` não implementado.
- API limitada às nativas simuladas (classes `java/lang` e `java/io`) — ver
  `docs/DECISOES.md`.
