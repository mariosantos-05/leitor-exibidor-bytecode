#include "bytecode_viewer/ClassReader.hpp"
#include "bytecode_viewer/BytecodeDecoder.hpp"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

// Verifica que o atributo Code foi corretamente lido para um método com bytecode.
void testCodeAttributeParsed() {
    ClassReader reader;
    ClassFile class_file = reader.readFile("../examples/soma_certo.class");

    bool has_method_with_code = false;
    for (const MethodInfo &method : class_file.methods) {
        if (method.has_code) {
            has_method_with_code = true;
            assert(method.code.max_stack > 0 && "max_stack deve ser maior que 0");
            assert(method.code.max_locals > 0 && "max_locals deve ser maior que 0");
            assert(!method.code.code.empty() && "bytecode do método não pode estar vazio");
        }
    }

    assert(has_method_with_code && "deve haver ao menos um método com atributo Code");
    std::cout << "[PASS] testCodeAttributeParsed\n";
}

// Verifica que vários métodos com código são parseados corretamente.
void testMultipleMethodsWithCode() {
    ClassReader reader;
    ClassFile class_file = reader.readFile("../examples/method_test.class");

    int methods_with_code = 0;
    for (const MethodInfo &method : class_file.methods) {
        if (method.has_code) {
            ++methods_with_code;
            assert(!method.code.code.empty() && "bytecode não pode ser vazio");
        }
    }

    assert(methods_with_code >= 1 && "deve haver ao menos um método com código");
    std::cout << "[PASS] testMultipleMethodsWithCode\n";
}

// Verifica que a tabela de exceções é parseada sem causar erro em métodos válidos.
void testExceptionTableParsed() {
    ClassReader reader;
    ClassFile class_file = reader.readFile("../examples/soma_certo.class");

    for (const MethodInfo &method : class_file.methods) {
        if (method.has_code) {
            for (const ExceptionTableEntry &entry : method.code.exception_table) {
                assert(entry.start_pc <= entry.end_pc && "start_pc deve ser <= end_pc");
            }
        }
    }

    std::cout << "[PASS] testExceptionTableParsed\n";
}

// Testes de sanidade e inicialização dos componentes básicos.
void testSanity() {
    ConstantPool pool;
    BytecodeDecoder decoder;
    ClassReader reader;

    assert(pool.empty());
    assert(decoder.decode(std::vector<u1>{}).empty());
    (void)reader;
    std::cout << "[PASS] testSanity\n";
}

// Testa a decodificação básica de instruções do BytecodeDecoder.
void testBytecodeDecoder() {
    BytecodeDecoder decoder;

    // Instruções simples sem operandos: aload_0 = 0x2A, return = 0xB1
    std::vector<u1> simple_code = {0x2A, 0xB1};
    auto instructions = decoder.decode(simple_code);
    assert(instructions.size() == 2);
    assert(instructions[0].mnemonic == "aload_0");
    assert(instructions[0].length == 1);
    assert(instructions[1].mnemonic == "return");

    // Instrução com operando: bipush = 0x10, argumento 0x05 -> valor 5
    std::vector<u1> operand_code = {0x10, 0x05};
    instructions = decoder.decode(operand_code);
    assert(instructions.size() == 1);
    assert(instructions[0].mnemonic == "bipush");
    assert(instructions[0].operand_text == "5");
    assert(instructions[0].length == 2);

    // Referência à constant pool: getstatic = 0xB2, args: 0x00, 0x02 -> #2
    std::vector<u1> constant_pool_code = {0xB2, 0x00, 0x02};
    instructions = decoder.decode(constant_pool_code);
    assert(instructions.size() == 1);
    assert(instructions[0].mnemonic == "getstatic");
    assert(instructions[0].operand_text == "#2");
    assert(instructions[0].length == 3);

    std::cout << "[PASS] testBytecodeDecoder\n";
}

// Verifica que o nome do arquivo deve corresponder ao nome da classe interna.
void testFileNameValidation() {
    ClassReader reader;

    // Arquivo com nome correto: não deve lançar exceção
    ClassFile class_file = reader.readFile("../examples/Somar.class");
    assert(class_file.thisClassName() == "Somar");

    // Copia Somar.class para um arquivo com outro nome
    const char *wrong_path = "NomeErrado.class";
    {
        std::ifstream src("../examples/Somar.class", std::ios::binary);
        std::ofstream dst(wrong_path, std::ios::binary);
        dst << src.rdbuf();
    }

    bool threw = false;
    try {
        reader.readFile(wrong_path);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    std::remove(wrong_path);
    assert(threw && "nome de arquivo diferente da classe deve lançar exceção");

    // Validação direta: aceita caminhos com separador do Windows
    ClassReader::validateFileName("C:\\dir\\Somar.class", class_file);
    std::cout << "[PASS] testFileNameValidation\n";
}

// Testa os casos corrigidos do decoder: sinais, switches, invokeinterface,
// multianewarray, wide iinc e desvios de 32 bits (goto_w).
void testDecoderSignedAndSpecialOpcodes() {
    BytecodeDecoder decoder;
    std::vector<u1> code;
    std::vector<Instruction> instructions;

    // bipush com byte negativo: 0xFE deve vira -2, nao 254.
    instructions = decoder.decode({0x10, 0xFE});
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text == "-2");

    // sipush com short negativo: 0xFF9C deve virar -100, nao 65436.
    instructions = decoder.decode({0x11, 0xFF, 0x9C});
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text == "-100");

    // goto_w: offset de 32 bits com sinal.
    code = {0xC8, 0x00, 0x00, 0x00, 0x06, 0x00, 0xB1};
    instructions = decoder.decode(code);
    assert(instructions.size() == 3);
    assert(instructions[0].mnemonic == "goto_w");
    assert(instructions[0].operand_text == "6 (+6)");
    assert(instructions[0].length == 5);

    // invokeinterface: indice (2 bytes) + count + 0.
    instructions = decoder.decode({0xB9, 0x00, 0x07, 0x03, 0x00});
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text == "#7 count 3");
    assert(instructions[0].length == 5);

    // multianewarray: indice da classe + numero de dimensoes.
    instructions = decoder.decode({0xC5, 0x00, 0x02, 0x03});
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text == "#2 3");
    assert(instructions[0].length == 4);

    // wide iinc: incremento de 16 bits com sinal.
    instructions = decoder.decode({0xC4, 0x84, 0x00, 0x05, 0xFF, 0xFC});
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text == "5 by -4");
    assert(instructions[0].length == 6);

    // tableswitch: tabela com low=0, high=1, default e dois desvios.
    code = {0xAA, 0x00, 0x00, 0x00,             // opcode + padding
            0x00, 0x00, 0x00, 0x08,             // default: +8
            0x00, 0x00, 0x00, 0x00,             // low = 0
            0x00, 0x00, 0x00, 0x01,             // high = 1
            0x00, 0x00, 0x00, 0x0A,             // caso 0: +10
            0x00, 0x00, 0x00, 0x0C};            // caso 1: +12
    instructions = decoder.decode(code);
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text.find("low=0, high=1, default: 8 (+8)") == 0);
    assert(instructions[0].operand_text.find("\n0: 10 (+10)") != std::string::npos);
    assert(instructions[0].operand_text.find("\n1: 12 (+12)") != std::string::npos);
    assert(instructions[0].length == 24);

    // lookupswitch: par match/offset.
    code = {0xAB, 0x00, 0x00, 0x00,             // opcode + padding
            0x00, 0x00, 0x00, 0x08,             // default: +8
            0x00, 0x00, 0x00, 0x01,             // npairs = 1
            0x00, 0x00, 0x00, 0x64,             // match = 100
            0x00, 0x00, 0x00, 0x14};            // offset = +20
    instructions = decoder.decode(code);
    assert(instructions.size() == 1);
    assert(instructions[0].operand_text.find("npairs=1, default: 8 (+8)") == 0);
    assert(instructions[0].operand_text.find("\n100: 20 (+20)") != std::string::npos);
    assert(instructions[0].length == 20);

    std::cout << "[PASS] testDecoderSignedAndSpecialOpcodes\n";
}

// Testa a exibicao e a leitura numerica da constant pool (Integer, Float,
// Long, Double e o slot reservado que segue valores de 8 bytes).
void testConstantPoolNumericEntries() {
    CpInfo integer_entry;
    integer_entry.tag = 3;
    integer_entry.bytes = {0xFF, 0xFF, 0xFF, 0xFE}; // -2

    CpInfo float_entry;
    float_entry.tag = 4;
    float_entry.bytes = {0x42, 0x48, 0x00, 0x00};   // 50.0f

    CpInfo long_entry;
    long_entry.tag = 5;
    long_entry.bytes = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64}; // 100

    CpInfo double_entry;
    double_entry.tag = 6;
    double_entry.bytes = {0x40, 0x59, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; // 100.0

    const std::vector<CpInfo> entries = {
        CpInfo(),        // #0 (dummy)
        integer_entry,   // #1
        float_entry,     // #2
        long_entry,      // #3
        CpInfo(),        // #4 (slot reservado do Long)
        double_entry,    // #5
        CpInfo(),        // #6 (slot reservado do Double)
    };
    const ConstantPool pool(entries);

    assert(pool.getInt(1) == -2);
    assert(pool.getFloat(2) == 50.0f);
    assert(pool.getLong(3) == 100);
    assert(pool.getDouble(5) == 100.0);

    const std::string integer_text = pool.toString(1);
    assert(integer_text.find("0xFFFFFFFE") != std::string::npos);
    assert(integer_text.find("-2") != std::string::npos);

    assert(pool.toString(2).find("50.0") != std::string::npos);
    assert(pool.toString(3).find("100") != std::string::npos);
    assert(pool.toString(5).find("100.0") != std::string::npos);

    // Slots reservados aparecem como "(large numeric continued)".
    assert(pool.toString(4).find("(large numeric continued)") != std::string::npos);
    assert(pool.toString(6).find("(large numeric continued)") != std::string::npos);

    std::cout << "[PASS] testConstantPoolNumericEntries\n";
}

int main() {
    testSanity();
    testCodeAttributeParsed();
    testMultipleMethodsWithCode();
    testExceptionTableParsed();
    testBytecodeDecoder();
    testFileNameValidation();
    testDecoderSignedAndSpecialOpcodes();
    testConstantPoolNumericEntries();

    std::cout << "\nTodos os testes passaram.\n";
    return 0;
}
