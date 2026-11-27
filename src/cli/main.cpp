/*
 * main.cpp
 * Aplicação CLI para ler um arquivo .class e exibir informações do ClassFile,
 * do pool de constantes e do bytecode decodificado.
 */

#include "bytecode_viewer/BytecodeDecoder.hpp"
#include "bytecode_viewer/ClassReader.hpp"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {

std::string describeJavaVersion(u2 major_version) {
    static const std::pair<u2, const char *> kVersionMap[] = {
        {45, "1.1"}, {46, "1.2"}, {47, "1.3"}, {48, "1.4"}, {49, "5.0"},
        {50, "6"},   {51, "7"},   {52, "8"},   {53, "9"},   {54, "10"},
        {55, "11"},  {56, "12"},  {57, "13"},  {58, "14"},  {59, "15"},
        {60, "16"},  {61, "17"},  {62, "18"},  {63, "19"},  {64, "20"},
        {65, "21"},
    };
    for (const auto &entry : kVersionMap) {
        if (entry.first == major_version) {
            return std::string("[") + entry.second + "]";
        }
    }
    return "[" + std::to_string(major_version) + "]";
}

// Formata flags de acesso em hex seguido dos nomes decodificados.
std::string describeFlagsWithMap(u2 flags, const std::pair<u2, const char *> *flag_map, std::size_t map_size) {
    std::ostringstream output;
    output << "0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << flags << std::dec << std::setfill(' ');
    output << " [";
    bool is_first = true;
    for (std::size_t index = 0; index < map_size; ++index) {
        if (flags & flag_map[index].first) {
            if (!is_first) output << ", ";
            output << flag_map[index].second;
            is_first = false;
        }
    }
    output << "]";
    return output.str();
}

std::string describeAccessFlags(u2 flags) {
    static const std::pair<u2, const char *> kFlagMap[] = {
        {0x0001, "public"},     {0x0010, "final"},      {0x0020, "super"},
        {0x0200, "interface"},  {0x0400, "abstract"},   {0x1000, "synthetic"},
        {0x2000, "annotation"}, {0x4000, "enum"},
    };
    return describeFlagsWithMap(flags, kFlagMap, sizeof(kFlagMap) / sizeof(kFlagMap[0]));
}

// Flags de acesso válidas para campos (JVMS 4.5).
std::string describeFieldFlags(u2 flags) {
    static const std::pair<u2, const char *> kFlagMap[] = {
        {0x0001, "public"},     {0x0002, "private"},    {0x0004, "protected"},
        {0x0008, "static"},     {0x0010, "final"},      {0x0040, "volatile"},
        {0x0080, "transient"},  {0x1000, "synthetic"},  {0x4000, "enum"},
    };
    return describeFlagsWithMap(flags, kFlagMap, sizeof(kFlagMap) / sizeof(kFlagMap[0]));
}

// Flags de acesso válidas para métodos (JVMS 4.6).
std::string describeMethodFlags(u2 flags) {
    static const std::pair<u2, const char *> kFlagMap[] = {
        {0x0001, "public"},        {0x0002, "private"},     {0x0004, "protected"},
        {0x0008, "static"},         {0x0010, "final"},       {0x0020, "synchronized"},
        {0x0040, "bridge"},        {0x0080, "varargs"},     {0x0100, "native"},
        {0x0400, "abstract"},       {0x0800, "strict"},      {0x1000, "synthetic"},
    };
    return describeFlagsWithMap(flags, kFlagMap, sizeof(kFlagMap) / sizeof(kFlagMap[0]));
}

// Resolve operandos que apontam para a constant pool, como "#12",
// para uma representação mais amigável em tela.
std::string resolveConstantOperandText(const std::string &operand_text, const ConstantPool &constant_pool) {
    if (operand_text.empty() || operand_text[0] != '#') {
        return operand_text;
    }

    std::size_t cursor = 1;
    while (cursor < operand_text.size() && std::isdigit(static_cast<unsigned char>(operand_text[cursor]))) {
        ++cursor;
    }

    if (cursor == 1) {
        return operand_text;
    }

    std::istringstream input(operand_text.substr(1, cursor - 1));
    unsigned int index = 0;
    input >> index;
    if (!input) {
        return operand_text;
    }

    std::string resolved = constant_pool.toString(static_cast<u2>(index));

    std::size_t comment_position = resolved.find("// ");
    if (comment_position != std::string::npos) {
        resolved = resolved.substr(comment_position + 3);
        std::size_t colon_position = resolved.find(":");
        if (colon_position != std::string::npos && colon_position > 0 && resolved[colon_position - 1] != ' ') {
            resolved = resolved.substr(0, colon_position) + " : " + resolved.substr(colon_position + 1);
        }
    } else if (resolved.find("Utf8") != std::string::npos) {
        std::size_t quote_position = resolved.find("\"");
        if (quote_position != std::string::npos) {
            resolved = resolved.substr(quote_position + 1);
            if (!resolved.empty() && resolved.back() == '"') {
                resolved.pop_back();
            }
        }
    }

    return std::string(" #") + operand_text.substr(1, cursor - 1) + " <" + resolved + ">" + operand_text.substr(cursor);
}

void printClassFileOverview(const ClassFile &class_file) {
    constexpr int kLabelWidth = 25;
    std::cout << "General Information:\n";
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Magic:"
              << "0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0')
              << class_file.magic << std::dec << std::setfill(' ') << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Minor version:" << class_file.minor_version << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Major version:"
              << class_file.major_version << " " << describeJavaVersion(class_file.major_version) << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Constant pool count:" << class_file.constant_pool.size() << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Access flags:" << describeAccessFlags(class_file.access_flags) << '\n';

    std::string this_class_text = "cp_info #" + std::to_string(class_file.this_class)
                                 + " <" + class_file.thisClassName() + ">";
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "This class:" << this_class_text << '\n';

    std::string super_class_text = "cp_info #" + std::to_string(class_file.super_class);
    if (class_file.super_class != 0) {
        super_class_text += " <" + class_file.superClassName() + ">";
    }
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Super class:" << super_class_text << '\n';

    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Interfaces count:" << class_file.interfaces.size() << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Fields count:" << class_file.fields.size() << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Methods count:" << class_file.methods.size() << '\n';
    std::cout << "  " << std::left << std::setw(kLabelWidth) << "Attributes count:" << class_file.attributes.size() << '\n';
}

// Localiza o atributo ConstantValue de um campo e devolve o índice da
// constant pool que ele referencia, ou 0 se o campo não tiver o atributo.
u2 findConstantValueIndex(const FieldInfo &field, const ConstantPool &constant_pool) {
    for (const AttributeInfo &attribute : field.attributes) {
        if (constant_pool.utf8(attribute.name_index) == "ConstantValue" &&
            attribute.info.size() >= 2) {
            return static_cast<u2>((attribute.info[0] << 8) | attribute.info[1]);
        }
    }
    return 0;
}

void printFields(const ClassFile &class_file) {
    std::cout << "\nFields:\n";
    if (class_file.fields.empty()) {
        std::cout << "  (none)\n";
        return;
    }

    for (const FieldInfo &field : class_file.fields) {
        std::cout << "  Field Name:    " << class_file.constant_pool.utf8(field.name_index) << '\n';
        std::cout << "  Descriptor:    " << class_file.constant_pool.utf8(field.descriptor_index) << '\n';
        std::cout << "  Access Flags:  " << describeFieldFlags(field.access_flags) << '\n';

        const u2 constant_value_index = findConstantValueIndex(field, class_file.constant_pool);
        if (constant_value_index != 0) {
            std::cout << "  ConstantValue: #" << constant_value_index << " = "
                      << class_file.constant_pool.toString(constant_value_index) << '\n';
        }
        std::cout << '\n';
    }
}

// Imprime uma instrução; operandos multilinha (tabelas de switch) são
// indentados para alinhar com a coluna de operandos.
void printInstruction(const Instruction &instruction, const ConstantPool &constant_pool, std::size_t indent) {
    std::cout << std::string(indent, ' ')
              << std::right << std::setw(4) << instruction.pc << " "
              << std::left << std::setw(15) << instruction.mnemonic;

    std::string operand_text = instruction.operand_text;
    if (!operand_text.empty() && operand_text[0] == '#') {
        operand_text = resolveConstantOperandText(operand_text, constant_pool);
    }

    if (operand_text.empty()) {
        std::cout << '\n';
        return;
    }

    std::size_t position = 0;
    while (true) {
        const std::size_t newline = operand_text.find('\n', position);
        if (position > 0) {
            std::cout << std::string(indent + 20, ' ');
        }
        if (newline == std::string::npos) {
            std::cout << operand_text.substr(position) << '\n';
            break;
        }
        std::cout << operand_text.substr(position, newline - position) << '\n';
        position = newline + 1;
    }
}

void printMethods(const ClassFile &class_file) {
    std::cout << "\nMethods:\n";
    BytecodeDecoder decoder;
    for (const MethodInfo &method : class_file.methods) {
        std::cout << "  Method Name:   " << class_file.constant_pool.utf8(method.name_index) << '\n';
        std::cout << "  Descriptor:    " << class_file.constant_pool.utf8(method.descriptor_index) << '\n';
        std::cout << "  Access Flags:  " << describeMethodFlags(method.access_flags) << '\n';

        if (!method.has_code) {
            std::cout << "  (no Code attribute)\n\n";
            continue;
        }

        std::cout << "  Code Attribute:\n";
        std::cout << "    max_stack:   " << method.code.max_stack << '\n';
        std::cout << "    max_locals:  " << method.code.max_locals << '\n';
        std::cout << "    code_length: " << method.code.code.size() << '\n';

        if (!method.code.exception_table.empty()) {
            std::cout << "    Exception Table:\n";
            for (const ExceptionTableEntry &entry : method.code.exception_table) {
                std::cout << "      start_pc: " << entry.start_pc
                          << " end_pc: " << entry.end_pc
                          << " handler_pc: " << entry.handler_pc;
                if (entry.catch_type != 0) {
                    std::cout << " catch_type: #" << entry.catch_type << " <"
                              << class_file.constant_pool.className(entry.catch_type) << ">";
                } else {
                    std::cout << " catch_type: any (finally)";
                }
                std::cout << '\n';
            }
        }

        for (const Instruction &instruction : decoder.decode(method.code.code)) {
            printInstruction(instruction, class_file.constant_pool, 4);
        }
        std::cout << '\n';
    }
}

void printDetailedClassFile(const ClassFile &class_file) {
    printClassFileOverview(class_file);

    std::cout << "\nConstant Pool:\n";
    for (u2 index = 1; index <= class_file.constant_pool.size(); ++index) {
        std::cout << "  #" << index << " = " << class_file.constant_pool.toString(index) << '\n';
    }

    printFields(class_file);
    printMethods(class_file);
}

} // namespace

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
