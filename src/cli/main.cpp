/*
 * main.cpp
 * Aplicação CLI (bytecode_viewer_cli): lê um arquivo .class e exibe suas
 * informações via printDetailedClassFile (biblioteca bytecode_viewer).
 */

#include "bytecode_viewer/Printer.hpp"

#include <iostream>
#include <stdexcept>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <class-file>\n";
        return 1;
    }

    try {
        ClassReader reader;
        const ClassFile class_file = reader.readFile(argv[1]);
        printDetailedClassFile(class_file);
    } catch (const std::exception &error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
