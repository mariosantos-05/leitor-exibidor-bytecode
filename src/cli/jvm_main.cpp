/*
 * jvm_main.cpp
 * Executável "jvm": leitor-exibidor (-e) e interpretador (-i) com flags.
 *
 * Códigos de saída: 0 ok; 1 exceção Java não tratada; 2 bytecode não
 * implementado; 3 nativo não suportado; 4 erro de leitura/arquivo.
 */

#include "bytecode_viewer/BytecodeDecoder.hpp"
#include "bytecode_viewer/ClassReader.hpp"
#include "bytecode_viewer/Printer.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "jvm/Interpreter.hpp"
#include "jvm/MethodArea.hpp"

namespace {

/// Imprime a ajuda do executável.
void printHelp(const char *prog) {
    std::cout <<
        "Uso:\n"
        "  " << prog << " -e <arquivo.class>                 Leitor-exibidor (mesma saida do bytecode_viewer_cli)\n"
        "  " << prog << " -i <ClassePrincipal> [-d <dir>] [args...]\n"
        "                                         Interpretador; procura <dir>/<ClassePrincipal>.class\n"
        "                                         (aceita tambem \\\"Classe.class\\\" ou caminho; dir padrao = \".\\\")\n"
        "  " << prog << " --unimplemented                    Lista os bytecodes sem handler\n"
        "  " << prog << " -h | --help                        Ajuda\n"
        "\n"
        "Codigos de saida: 0 ok; 1 excecao Java nao tratada; 2 bytecode nao\n"
        "implementado; 3 nativo nao suportado; 4 erro de leitura/arquivo.\n";
}

/**
 * @brief  Remove extensão ".class" e normaliza o nome da classe principal.
 * @details Aceita "Fatorial", "Fatorial.class" ou "pkg/Fatorial" e devolve
 *          o nome interno com barras ("pkg/Fatorial").
 * @param[in] arg  Argumento passado na linha de comando.
 * @return     Nome interno da classe.
 */
std::string normalizeClassName(const std::string &arg) {
    std::string name = arg;
    // Separadores do Windows também viram '/'.
    std::replace(name.begin(), name.end(), '\\', '/');
    if (name.size() > 6 && name.substr(name.size() - 6) == ".class") {
        name = name.substr(0, name.size() - 6);
    }
    return name;
}

/**
 * @brief  Executa o modo leitor-exibidor (jvm -e arquivo.class).
 * @details Mesma saída do bytecode_viewer_cli (printDetailedClassFile),
 *          com código de saída 4 para erros de leitura.
 * @param[in] path  Caminho do arquivo .class.
 * @return     Código de saída.
 */
int runExhibit(const std::string &path) {
    try {
        ClassReader reader;
        const ClassFile class_file = reader.readFile(path);
        printDetailedClassFile(class_file);
        return 0;
    } catch (const std::exception &error) {
        std::cout.flush();
        std::cerr << "Error: " << error.what() << '\n';
        return 4;
    }
}

/**
 * @brief  Executa o modo interpretador (jvm -i Classe -d dir [args...]).
 * @details Valida a versão do bytecode (major 45..52), o nome do arquivo
 *          x classe e repassa os argumentos ao main(String[]). Se o
 *          argumento é um CAMINHO cujo .class existe (ex. "examples/
 *          fatorial" sem -d), deriva o diretório e o nome simples.
 * @param[in] classArg  Nome da classe principal (ou Classe.class/caminho).
 * @param[in] dir       Diretório do classpath.
 * @param[in] args      Argumentos do programa Java.
 * @return     Código de saída.
 */
int runInterpret(const std::string &classArg, std::string dir,
                 const std::vector<std::string> &args) {
    try {
        std::string className = normalizeClassName(classArg);

        // Caminho: "examples/fatorial" com dir padrão "." → dir examples.
        const std::size_t slash = className.rfind('/');
        if (slash != std::string::npos && dir == "." &&
            std::ifstream(className + ".class").good()) {
            dir = className.substr(0, slash);
            className = className.substr(slash + 1);
        }

        // Lê o .class para validar versão e nome do arquivo x classe.
        ClassReader reader;
        const std::string path = dir + "/" + className + ".class";
        const ClassFile check = reader.readFile(path);
        if (check.major_version < 45 || check.major_version > 52) {
            std::cout.flush();
            std::fprintf(stderr, "Erro: versao de bytecode nao suportada (major %u)\n",
                         static_cast<unsigned>(check.major_version));
            return 4;
        }
        ClassReader::validateFileName(path, check);

        MethodArea area(dir);
        Interpreter vm(area);
        return vm.runMain(className, args);
    } catch (const std::exception &error) {
        std::cout.flush();
        std::cerr << error.what() << '\n';
        return 4;
    }
}

/**
 * @brief  Lista os bytecodes sem handler (jvm --unimplemented).
 * @return     Sempre 0.
 */
int runUnimplemented() {
    BytecodeDecoder decoder;
    for (int op = 0; op < 256; ++op) {
        if (!Interpreter::isImplemented(static_cast<u1>(op))) {
            std::printf("0x%02X %s\n", static_cast<unsigned>(op),
                       decoder.mnemonic(static_cast<u1>(op)).c_str());
        }
    }
    return 0;
}

} // namespace

int main(int argc, char **argv) {
#ifdef _WIN32
    // No Windows, stdout/stderr em modo binário: a saída usa apenas \n,
    // igual à JVM real (o MinGW traduziria \n para \r\n no modo texto).
    _setmode(_fileno(stdout), _O_BINARY);
    _setmode(_fileno(stderr), _O_BINARY);
#endif

    if (argc < 2) {
        printHelp(argv[0]);
        return 4;
    }

    const std::string first = argv[1];
    if (first == "-h" || first == "--help") {
        printHelp(argv[0]);
        return 0;
    }
    if (first == "--unimplemented") {
        return runUnimplemented();
    }
    if (first == "-e") {
        if (argc < 3) {
            std::cerr << "Erro: faltou o arquivo .class (-e <arquivo>)\n";
            return 4;
        }
        return runExhibit(argv[2]);
    }
    if (first == "-i") {
        if (argc < 3) {
            std::cerr << "Erro: faltou a classe principal (-i <ClassePrincipal>)\n";
            return 4;
        }
        std::string dir = ".";
        std::string className;
        std::vector<std::string> args;
        for (int i = 2; i < argc; ++i) {
            if (std::string(argv[i]) == "-d" && i + 1 < argc) {
                dir = argv[i + 1];
                ++i;
            } else if (className.empty()) {
                className = argv[i];
            } else {
                args.push_back(argv[i]);
            }
        }
        if (className.empty()) {
            std::cerr << "Erro: faltou a classe principal (-i <ClassePrincipal>)\n";
            return 4;
        }
        return runInterpret(className, dir, args);
    }

    std::cerr << "Erro: opcao desconhecida: " << first << "\n\n";
    printHelp(argv[0]);
    return 4;
}
