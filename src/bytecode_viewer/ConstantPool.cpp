#include "bytecode_viewer/ConstantPool.hpp"

#include <cmath>
#include <cstring>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

// Monta os primeiros `count` bytes (ordem big-endian do arquivo) em um valor
// de 32 bits sem sinal. Retorna 0 se não houver bytes suficientes.
std::uint32_t rawU32(const std::vector<u1> &bytes, std::size_t start) {
    std::uint32_t value = 0;
    const std::size_t available = bytes.size() > start ? bytes.size() - start : 0;
    const std::size_t count = available < 4 ? available : 4;
    for (std::size_t index = 0; index < count; ++index) {
        value = (value << 8) | bytes[start + index];
    }
    return value;
}

// Monta 8 bytes big-endian em um valor de 64 bits sem sinal.
std::uint64_t rawU64(const std::vector<u1> &bytes) {
    std::uint64_t value = 0;
    const std::size_t count = bytes.size() < 8 ? bytes.size() : 8;
    for (std::size_t index = 0; index < count; ++index) {
        value = (value << 8) | bytes[index];
    }
    return value;
}

// Formata um valor de 32 bits como hex com 8 dígitos e prefixo 0x.
std::string hex32(std::uint32_t value) {
    std::ostringstream output;
    output << "0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0')
           << value << std::dec << std::setfill(' ');
    return output.str();
}

// Formata um ponto flutuante com a menor quantidade de casas decimais que
// ainda representa exatamente o valor (estilo Java: 98.24, 150.0, 0.1).
template <typename T>
std::string formatFloatingPoint(T value) {
    if (!std::isfinite(static_cast<double>(value))) {
        std::ostringstream output;
        output << value;
        return output.str();
    }
    if (value == T()) {
        return "0.0";
    }

    const double abs_value = static_cast<double>(value) < 0
        ? -static_cast<double>(value)
        : static_cast<double>(value);

    // Valores muito grandes ou muito pequenos usam notação científica.
    if (abs_value < 1e-6 || abs_value >= 1e15) {
        const int max_digits = std::numeric_limits<T>::max_digits10;
        for (int precision = 1; precision <= max_digits; ++precision) {
            std::ostringstream candidate;
            candidate << std::setprecision(precision) << value;
            T parsed = T();
            std::istringstream input(candidate.str());
            input >> parsed;
            if (input && !candidate.str().empty() &&
                std::memcmp(&parsed, &value, sizeof(T)) == 0) {
                return candidate.str();
            }
        }
        std::ostringstream fallback;
        fallback << std::setprecision(std::numeric_limits<T>::max_digits10) << value;
        return fallback.str();
    }

    // Faixa comum: procura a menor quantidade de casas decimais cuja
    // leitura de volta produz bits idênticos ao valor original.
    for (int decimals = 0; decimals <= std::numeric_limits<T>::max_digits10 + 7; ++decimals) {
        std::ostringstream candidate;
        candidate << std::fixed << std::setprecision(decimals) << value;
        T parsed = T();
        std::istringstream input(candidate.str());
        input >> parsed;
        if (input && std::memcmp(&parsed, &value, sizeof(T)) == 0) {
            std::string text = candidate.str();
            if (decimals == 0) {
                text += ".0";
            }
            return text;
        }
    }

    std::ostringstream fallback;
    fallback << std::fixed << std::setprecision(std::numeric_limits<T>::max_digits10) << value;
    return fallback.str();
}

// Reinterpreta bits de um inteiro sem sinal como ponto flutuante usando
// memcpy (evita cast de ponteiro, que é comportamento indefinido).
float bitsToFloat(std::uint32_t bits) {
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

double bitsToDouble(std::uint64_t bits) {
    double value = 0.0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

} // namespace

ConstantPool::ConstantPool()
    : entries_(1) {}

ConstantPool::ConstantPool(std::vector<CpInfo> entries)
    : entries_(std::move(entries)) {
    if (entries_.empty()) {
        entries_.push_back(CpInfo());
    }
}

std::size_t ConstantPool::size() const {
    return entries_.size() > 0 ? entries_.size() - 1 : 0;
}

bool ConstantPool::empty() const {
    return size() == 0;
}

const CpInfo &ConstantPool::at(u2 index) const {
    if (index == 0 || index >= entries_.size()) {
        throw std::out_of_range("constant pool index out of range: " + std::to_string(index));
    }
    return entries_.at(index);
}

// Resolve uma string UTF-8 direta da constant pool.
std::string ConstantPool::utf8(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 1) { // 1 = CONSTANT_Utf8
        return "<invalid-utf8-tag>";
    }
    return entry.utf8_value;
}

// CONSTANT_Class aponta para uma entrada Utf8 com o nome da classe.
std::string ConstantPool::className(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 7) { // 7 = CONSTANT_Class
        return "<invalid-class-tag>";
    }
    return utf8(entry.index1);
}

// NameAndType combina nome e descritor em um formato `nome:descritor`.
std::string ConstantPool::nameAndType(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 12) { // 12 = CONSTANT_NameAndType
        return "<invalid-nameandtype-tag>";
    }
    return utf8(entry.index1) + ":" + utf8(entry.index2);
}

// Formata uma entrada da constant pool para visualização amigável.
std::string ConstantPool::toString(u2 index) const {
    if (index == 0 || index >= entries_.size()) {
        return "null";
    }

    const CpInfo &entry = entries_.at(index);

    switch (entry.tag) {
        case 1:  return "Utf8               \"" + entry.utf8_value + "\"";
        case 7:  return "Class              #" + std::to_string(entry.index1) + " // " + className(index);
        case 8:  return "String             #" + std::to_string(entry.index1) + " // " + utf8(entry.index1);
        case 9:  return "Fieldref           #" + std::to_string(entry.index1) + ".#" + std::to_string(entry.index2)
            + " // " + className(entry.index1) + "." + nameAndType(entry.index2);
        case 10: return "Methodref          #" + std::to_string(entry.index1) + ".#" + std::to_string(entry.index2)
            + " // " + className(entry.index1) + "." + nameAndType(entry.index2);
        case 11: return "InterfaceMethodref #" + std::to_string(entry.index1) + ".#" + std::to_string(entry.index2)
            + " // " + className(entry.index1) + "." + nameAndType(entry.index2);
        case 12: return "NameAndType        #" + std::to_string(entry.index1) + ":#" + std::to_string(entry.index2)
            + " // " + nameAndType(index);
        case 3: {
            const std::uint32_t raw = rawU32(entry.bytes, 0);
            return "Integer            " + hex32(raw) + " // " + std::to_string(static_cast<std::int32_t>(raw));
        }
        case 4: {
            const std::uint32_t raw = rawU32(entry.bytes, 0);
            return "Float              " + hex32(raw) + " // " + formatFloatingPoint(bitsToFloat(raw));
        }
        case 5: {
            const std::uint64_t raw = rawU64(entry.bytes);
            return "Long               high: " + hex32(static_cast<std::uint32_t>(raw >> 32))
                + " low: " + hex32(static_cast<std::uint32_t>(raw & 0xFFFFFFFFu))
                + " // " + std::to_string(static_cast<std::int64_t>(raw));
        }
        case 6: {
            const std::uint64_t raw = rawU64(entry.bytes);
            return "Double             high: " + hex32(static_cast<std::uint32_t>(raw >> 32))
                + " low: " + hex32(static_cast<std::uint32_t>(raw & 0xFFFFFFFFu))
                + " // " + formatFloatingPoint(bitsToDouble(raw));
        }
        case 0: {
            // Slot reservado que segue CONSTANT_Long/CONSTANT_Double.
            if (index > 1 && (entries_.at(index - 1).tag == 5 || entries_.at(index - 1).tag == 6)) {
                const char *kind = entries_.at(index - 1).tag == 5 ? "Long" : "Double";
                std::string label = kind;
                label.append(19 - label.size(), ' ');
                return label + "(large numeric continued)";
            }
            return "UnknownTag         " + std::to_string(static_cast<int>(entry.tag));
        }
        default: return "UnknownTag         " + std::to_string(static_cast<int>(entry.tag));
    }
}

// Leitura numérica com validação de tag, para uso pela exibição e pela JVM.
std::int32_t ConstantPool::getInt(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 3) {
        throw std::runtime_error("constant pool entry #" + std::to_string(index) + " is not an Integer");
    }
    return static_cast<std::int32_t>(rawU32(entry.bytes, 0));
}

float ConstantPool::getFloat(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 4) {
        throw std::runtime_error("constant pool entry #" + std::to_string(index) + " is not a Float");
    }
    return bitsToFloat(rawU32(entry.bytes, 0));
}

std::int64_t ConstantPool::getLong(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 5) {
        throw std::runtime_error("constant pool entry #" + std::to_string(index) + " is not a Long");
    }
    return static_cast<std::int64_t>(rawU64(entry.bytes));
}

double ConstantPool::getDouble(u2 index) const {
    const CpInfo &entry = at(index);
    if (entry.tag != 6) {
        throw std::runtime_error("constant pool entry #" + std::to_string(index) + " is not a Double");
    }
    return bitsToDouble(rawU64(entry.bytes));
}