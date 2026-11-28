# Leitor-exibidor de bytecode

O leitor exibidor deve ser capaz de ler uma arquivo ponto class e apresentar as estruturas nele contidas, de forma similar ao visualizador jclasslib. Os índices para slots no pool de constantes devem ser incluídos, assim como a constante representada, de forma similar ao que ocorre no jclasslib. Mnemônicos dos bytecodes devem ser apresentados e os seus parâmetros (argumentos) que apontam para o pool de constantes deve indicar os valores das constantes a que se referem. 

As versões usadas do Java são 2, 6 e 8.

Este projeto deve ser compilado com GCC usando `-std=c++11`.

## Interpretador JVM (trabalho 2)

Além do leitor-exibidor (trabalho 1, descrito nas seções seguintes), este
repositório contém um **interpretador JVM** em C++11 que executa arquivos
`.class` gerados por `javac` (Java 2/6/8). O código da JVM fica em
`include/jvm/` e `src/jvm/`; o executável é o `jvm`, que também expõe o
modo leitor-exibidor.

### Como compilar

**Linux:**

```bash
cmake -S . -B build -DBUILD_DOCS=OFF
cmake --build build -j
```

**Windows / MinGW (32 bits):** use o ambiente MSYS2/MinGW-i686 e o gerador
`MinGW Makefiles` com a opção `-DJVM_32BIT=ON` (compila e liga com `-m32`):

```bash
cmake -S . -B build -G "MinGW Makefiles" -DJVM_32BIT=ON -DBUILD_DOCS=OFF
cmake --build build -j
```

### Uso do `jvm`

```bash
# Leitor-exibidor: mesma saída do bytecode_viewer_cli
./build/src/jvm -e examples/fatorial.class

# Interpretador: executa o main da classe principal
#   -i <Classe>   nome interno da classe (aceita também Classe.class/caminho)
#   -d <dir>      diretório do classpath (padrão: ".")
./build/src/jvm -i fatorial -d examples

# Repassa argumentos ao main(String[]) do programa Java
./build/src/jvm -i fatorial -d examples 10

# Lista os bytecodes que não possuem handler implementado
./build/src/jvm --unimplemented

# Ajuda
./build/src/jvm --help
```

No Windows (MinGW), troque `./build/src/jvm` por `build\src\jvm.exe`.
Os programas de exemplo estão em `examples/` (ex.: `fatorial.class`,
`fibonacci.class`, `Excecoes.class`).

Códigos de saída do `jvm`: `0` ok; `1` exceção Java não tratada; `2`
bytecode não implementado; `3` nativo não suportado; `4` erro de
leitura/arquivo.

Status do interpretador: **201 das 202 instruções válidas** (opcodes
0x00–0xC9) possuem handler — apenas `invokedynamic` (0xBA) não é
implementado. As demais entradas listadas por `--unimplemented`
(0xCA–0xFF) são opcodes reservados ou indefinidos pela especificação,
fora da faixa válida.

### Testes

```bash
# Testes registrados no CTest (a partir do diretório de build)
cd build && ctest --output-on-failure
```

Também há um script de testes que compila e executa os programas Java de
`examples/` (quando `javac`/`java` estão disponíveis):

```bash
./tests/run_java_tests.sh
```

### Documentação (Doxygen)

Com `BUILD_DOCS=ON` (padrão), o alvo `docs` gera o site Doxygen a partir dos
comentários e dos documentos em `docs/`:

```bash
cmake -S . -B build-docs -DBUILD_DOCS=ON
cmake --build build-docs --target docs
# Abra build-docs/docs/html/index.html
```

A documentação em Markdown complementa o site:

- [Arquitetura da JVM](docs/ARQUITETURA.md) — fluxo de execução, exceções e
  estruturas de dados.
- [Decisões de projeto](docs/DECISOES.md) — escolhas de implementação.
- [Entrega](docs/ENTREGA.md) — ambiente, builds e limitações conhecidas.

## Dependencias

Este projeto usa CMake para o build. Dependências necessárias (resumido):

- CMake (>= 3.16 recomendado; use a versão estável mais recente)
- Um compilador C++ moderno (GCC ou MSVC no Windows)
- Ninja ou Make (gerador de build, opcional)
<!-- - Doxygen (para gerar a documentação em `doxygen/`) -->

As instruções abaixo mostram como instalar o cmake nas plataformas mais comuns.

### Linux (Debian/Ubuntu)

<!-- - **doxygen**
```bash
sudo apt update
sudo apt install -y build-essential doxygen
``` -->

- **CMake**

```bash
sudo apt update
sudo apt install -y cmake
```

### Windows (opções de instaladores simples)

PowerShell (Admin):

- **chocolatey**
```powershell
choco install -y cmake --installargs 'ADD_CMAKE_TO_PATH=System' doxygen
```

- **winget**
```powershell
winget install --id Kitware.CMake -e --source winget
winget install --id Doxygen.Doxygen -e --source winget
```

<!-- ### Observações
- Certifique-se que `doxygen` esteja no `PATH` para que `./doxygen/doxygen-build.sh` ou o target CMake `doc_doxygen` possam ser executados. -->

### Início rápido (local)

```bash
mkdir -p build && cd build
cmake .. -DBUILD_TESTING=ON
cmake --build .
```

Para executar testes:

```
ctest --output-on-failure
```

O Projeto pode ser executado por meio da execução do binário principal do programa,

**linux**
```
./build/src/bytecode_viewer_cli <class-file>
```

**windows**
```
.\build\Debug\bytecode_viewer_cli.exe <class-file>
```

## Estrutura do diretório

O diretório é organizado da seguinte forma:

```
.
├── examples/                       # arquivos .class de teste
│   ├── cafebabe.class              # fixture: magic number inválido (erro esperado)
│   ├── Name.class                  # fixture: nome do arquivo ≠ nome da classe (erro esperado)
│   └── Excecoes.class              # fixture: exception table + goto_w (roda com `java`)
├── include/
│   └── bytecode_viewer/
│       ├── Common.hpp              # Definições de tipos (u1, u2, u4) 
                                    e macros Big-Endian
│       ├── ConstantPool.hpp        # Structs das tags do Pool de Constantes
│       ├── ClassStructures.hpp     # Structs de Methods, Fields e Attributes (Code)
│       ├── ClassReader.hpp         # Classe responsável por ler o arquivo
                                    binário
│       └── BytecodeDecoder.hpp     # Mapeamento e decodificação dos mnemônicos
├── src/
│   ├── cli/
│   │   └── main.cpp                # Entrada do CLI, processa argv e chama a 
                                    exibição
│   └── bytecode_viewer/
│       ├── ClassReader.cpp         # Implementação dos métodos de leitura de 
                                    bytes
│       ├── ConstantPool.cpp        # Lógica de resolução e exibição de 
                                    constantes (#1 = ...)
│       └── BytecodeDecoder.cpp     # Tabela de mnemônicos e lógica de avanço 
                                    do PC
├── tests/                          # Testes unitários (opcional)
├── CMakeLists.txt
└── README.md                       # Instruções de compilação e uso do CLI
```

## Validação do nome do arquivo

Assim como o `javac`, o leitor verifica se o nome do arquivo corresponde ao
nome da classe declarado em `this_class` (comparação sensível a
maiúsculas/minúsculas). Um arquivo `Name.class` que contém a classe `Somar`
gera erro:

```
Error: class file name 'Name.class' does not match class name 'Somar'
```

O output da leitura de um arquivo `.class` é como no exemplo abaixo
(`examples/Somar.class`):

```
General Information:
  Magic:                   0xCAFEBABE
  Minor version:           0
  Major version:           52 [8]
  Constant pool count:     13
  Access flags:            0x0600 [interface, abstract]
  This class:              cp_info #1 <Somar>
  Super class:             cp_info #2 <java/lang/Object>
  Interfaces count:        0
  Fields count:            1
  Methods count:           1
  Attributes count:        1

Constant Pool:
  #1 = Class              #12 // Somar
  #2 = Class              #13 // java/lang/Object
  #3 = Utf8               "pi"
  #4 = Utf8               "D"
  #5 = Utf8               "ConstantValue"
  #6 = Double             high: 0x400921CA low: 0xC083126F // 3.1415
  #7 = Double             (large numeric continued)
  #8 = Utf8               "somar"
  #9 = Utf8               "(II)I"
  #10 = Utf8               "SourceFile"
  #11 = Utf8               "somar.java"
  #12 = Utf8               "Somar"
  #13 = Utf8               "java/lang/Object"

Fields:
  Field Name:    pi
  Descriptor:    D
  Access Flags:  0x0019 [public, static, final]
  ConstantValue: #6 = Double             high: 0x400921CA low: 0xC083126F // 3.1415


Methods:
  Method Name:   somar
  Descriptor:    (II)I
  Access Flags:  0x0401 [public, abstract]
  (no Code attribute)
```

Métodos com código exibem `max_stack`, `max_locals`, a tabela de exceções
(quando houver) e as instruções com desvios resolvidos, por exemplo:

```
  Method Name:   dividir
  Descriptor:    (II)I
  Access Flags:  0x0009 [public, static]
  Code Attribute:
    max_stack:   2
    max_locals:  2
    code_length: 6
    Exception Table:
      start_pc: 0 end_pc: 3 handler_pc: 4 catch_type: #13 <java/lang/ArithmeticException>
       0 iload_0        
       1 iload_1        
       2 idiv           
       3 ireturn        
       4 iconst_m1      
       5 ireturn        
```

Instruções `tableswitch` e `lookupswitch` mostram a tabela de desvios
completa, com cada caso e o destino (`pc (+offset)`):

```
       1 tableswitch    low=0, high=2, default: 34 (+33)
                        0: 28 (+27)
                        1: 30 (+29)
                        2: 32 (+31)
```

## Testes

Os testes automatizados atuais validam a biblioteca base do projeto. A cobertura de leitura e exibição de bytecode pode ser ampliada conforme o interpretador evoluir.

### jclasslib

Para usar o jclasslib, baixe o binário da distribuição oficial [link](https://github.com/ingokegel/jclasslib/releases/tag/7.1), por exemplo, .tar para linux, e execute-o pelo comando `./jclasslib/bin/jclasslib` para usar a interface gráfica. 