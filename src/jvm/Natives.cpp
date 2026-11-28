#include "jvm/Natives.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <sstream>

#include "jvm/Interpreter.hpp"
#include "jvm/Runtime.hpp"

/*
 * Natives.cpp
 * Simulação das classes java/lang (Object, String, StringBuilder, System,
 * PrintStream, Math, Integer e exceções).
 *
 * Cada método simulado é uma função C++ registrada no mapa nativeMethods da
 * ClassRuntime sintética. A nativa recebe o frame do CHAMADOR: desempilha
 * os próprios argumentos (incluindo `this`) e empilha o retorno.
 */

namespace {

/// Stream de saída associado a cada objeto PrintStream (out/err).
std::map<Ref, std::ostream *> g_streams;

/**
 * @brief  Texto de impressão de qualquer referência (println/append/valueOf).
 * @details null → "null"; String/StringBuilder → valor; classe do usuário
 *          com toString() reescrito → invoca o método Java via
 *          invokeMethod (usando callerFrame() depois, pois frames_ pode
 *          realocar); caso contrário, toString padrão.
 * @param[in] vm      Interpretador.
 * @param[in] objRef  Referência a imprimir.
 * @return     Texto já formatado.
 */
std::string objectText(Interpreter &vm, Ref objRef) {
    if (objRef == 0) {
        return "null";
    }
    HeapObj *o = fromRef(objRef);
    if (o == nullptr) {
        return "null";
    }
    if (o->kind == HK_STRING) {
        return static_cast<JString *>(o)->value;
    }
    if (o->kind == HK_STRINGBUILDER) {
        return static_cast<JStringBuilder *>(o)->value;
    }
    if (o->kind == HK_CLASS) {
        return "class " + Interpreter::dottedName(static_cast<ClassObj *>(o)->name);
    }
    if (o->kind == HK_ARRAY) {
        Array *a = static_cast<Array *>(o);
        if (a->elemType == 'C') {
            std::string text;
            for (int32_t i = 0; i < a->length; ++i) {
                Natives::appendUtf8(text, arrayGetC(*a, i));
            }
            return text;
        }
        return Natives::defaultToString(objRef);
    }
    if (o->cls == nullptr) {
        return Natives::defaultToString(objRef);
    }
    MethodRef r = vm.area().resolveMethod(o->cls, "toString", "()Ljava/lang/String;");
    if (r.owner != nullptr) {
        Ref res = 0;
        if (r.info != nullptr) {
            // toString() reescrito pelo usuário: invoca o método Java.
            std::vector<Slot> args(1);
            args[0] = objRef;
            vm.invokeMethod(r.owner, r.info, args);
            res = vm.callerFrame().popRef();
        } else if (r.native != nullptr) {
            // toString() nativo (wrappers, Enum): chama a nativa com um
            // frame temporário que carrega só o `this`.
            Frame tf;
            tf.cls = r.owner;
            tf.pushRef(objRef);
            r.native(vm, tf);
            if (!tf.stack.empty()) {
                res = tf.popRef();
            }
        }
        if (res != 0) {
            HeapObj *rh = fromRef(res);
            if (rh != nullptr && rh->kind == HK_STRING) {
                return static_cast<JString *>(rh)->value;
            }
        }
        return "null";
    }
    return Natives::defaultToString(objRef);
}

/**
 * @brief  Cria e registra uma classe sintética.
 * @param[in] area      Área de métodos.
 * @param[in] name      Nome interno da classe.
 * @param[in] superName Nome da superclasse ("" para java/lang/Object).
 * @return     A nova ClassRuntime (synthetic = true, inicializada).
 */
ClassRuntime *makeClass(MethodArea &area, const std::string &name,
                        const std::string &superName) {
    ClassRuntime *c = new ClassRuntime();
    c->name = name;
    c->synthetic = true;
    c->initialized = true;
    if (!superName.empty()) {
        c->super = area.load(superName);
        // Herda o layout de instância da superclasse (detailMessage etc.).
        c->instanceSlotBase = c->super->instanceSlotCount;
        c->instanceSlotCount = c->super->instanceSlotCount;
    }
    return area.registerSynthetic(c);
}

/**
 * @brief  Adiciona um campo a uma classe sintética, atualizando o layout.
 * @param[in,out] c       Classe sintética.
 * @param[in] name        Nome do campo.
 * @param[in] descriptor  Descritor do campo.
 * @param[in] isStatic    true para static.
 * @return     Índice do slot atribuído.
 */
int addField(ClassRuntime *c, const std::string &name, const std::string &descriptor,
             bool isStatic) {
    FieldSlotInfo f;
    f.name = name;
    f.descriptor = descriptor;
    f.isStatic = isStatic;
    const int width = (descriptor == "J" || descriptor == "D") ? 2 : 1;
    if (isStatic) {
        f.slotIndex = static_cast<int>(c->statics.size());
        c->statics.resize(c->statics.size() + static_cast<std::size_t>(width), 0);
    } else {
        f.slotIndex = c->instanceSlotCount;
        c->instanceSlotCount += width;
    }
    c->ownFields.push_back(f);
    return f.slotIndex;
}

/**
 * @brief  Registra um método nativo numa classe sintética.
 * @param[in,out] c     Classe sintética.
 * @param[in] name      Nome do método.
 * @param[in] desc      Descritor do método.
 * @param[in] fn        Ponteiro da função nativa.
 */
void addMethod(ClassRuntime *c, const std::string &name, const std::string &desc, NativeFn fn) {
    c->nativeMethods[name + ":" + desc] = fn;
}

/**
 * @brief  Lê um campo de instância (slot único) de um objeto.
 * @details Sobe a hierarquia via findField (campos herdados, como os
 *          name/ordinal de java/lang/Enum nos enums do usuário).
 * @return     Valor do slot, ou 0 se o campo não existir.
 */
Slot getInstanceField(Interpreter &vm, Ref ref, const std::string &name,
                      const std::string &desc) {
    Object *obj = static_cast<Object *>(fromRef(ref));
    if (obj == nullptr) {
        return 0;
    }
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = vm.area().findField(obj->cls, name, desc, &owner);
    if (fs == nullptr || fs->slotIndex >= static_cast<int>(obj->fields.size())) {
        return 0;
    }
    return obj->fields[static_cast<std::size_t>(fs->slotIndex)];
}

/**
 * @brief  Grava um campo de instância (slot único) de um objeto.
 */
void setInstanceField(Interpreter &vm, Ref ref, const std::string &name,
                     const std::string &desc, Slot v) {
    Object *obj = static_cast<Object *>(fromRef(ref));
    if (obj == nullptr) {
        return;
    }
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = vm.area().findField(obj->cls, name, desc, &owner);
    if (fs != nullptr && fs->slotIndex < static_cast<int>(obj->fields.size())) {
        obj->fields[static_cast<std::size_t>(fs->slotIndex)] = v;
    }
}

/**
 * @brief  Lê um campo de instância largo (long/double: 2 slots hi/lo).
 * @details Para os wrappers Long e Double, cujo campo `value` ocupa dois
 *          slots consecutivos (layout de categoria 2 da JVM).
 */
void getInstanceWide(Interpreter &vm, Ref ref, const std::string &name,
                     const std::string &desc, Slot &hi, Slot &lo) {
    hi = 0;
    lo = 0;
    Object *obj = static_cast<Object *>(fromRef(ref));
    if (obj == nullptr) {
        return;
    }
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = vm.area().findField(obj->cls, name, desc, &owner);
    if (fs == nullptr || fs->slotIndex + 1 >= static_cast<int>(obj->fields.size())) {
        return;
    }
    hi = obj->fields[static_cast<std::size_t>(fs->slotIndex)];
    lo = obj->fields[static_cast<std::size_t>(fs->slotIndex) + 1];
}

/**
 * @brief  Grava um campo de instância largo (long/double: 2 slots hi/lo).
 */
void setInstanceWide(Interpreter &vm, Ref ref, const std::string &name,
                     const std::string &desc, Slot hi, Slot lo) {
    Object *obj = static_cast<Object *>(fromRef(ref));
    if (obj == nullptr) {
        return;
    }
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = vm.area().findField(obj->cls, name, desc, &owner);
    if (fs != nullptr && fs->slotIndex + 1 < static_cast<int>(obj->fields.size())) {
        obj->fields[static_cast<std::size_t>(fs->slotIndex)] = hi;
        obj->fields[static_cast<std::size_t>(fs->slotIndex) + 1] = lo;
    }
}

// ---------------------------------------------------------------------
// java/lang/Object
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Object.`<init>`: não faz nada ("faz de conta").
 */
void obj_init(Interpreter &, Frame &f) {
    f.popRef(); // this
}

/**
 * @brief  Nativa de Object.toString: NomeComPontos@hash.
 */
void obj_toString(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    f.pushRef(newString(Natives::defaultToString(r)));
}

/**
 * @brief  Nativa de Object.hashCode: identidade (índice da ref).
 */
void obj_hashCode(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    f.pushInt(static_cast<int32_t>(r));
}

/**
 * @brief  Nativa de Object.equals: identidade de referências.
 */
void obj_equals(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    f.pushInt(self == other ? 1 : 0);
}

/**
 * @brief  Nativa de Object.clone: cópia rasa de arrays e objetos.
 * @details Arrays: novo Array com o mesmo tipo/length e CÓPIA dos bytes
 *          (elementos de referência apontam para os mesmos objetos —
 *          semântica de cópia rasa da JVM). Objetos: novo Object da
 *          mesma classe com cópia dos campos (super.clone()). As demais
 *          estruturas (String etc.) não são clonáveis: a JVM real lança
 *          CloneNotSupportedException.
 */
void obj_clone(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    HeapObj *o = fromRef(self);
    if (o == nullptr) {
        f.pushRef(0);
        return;
    }
    if (o->kind == HK_ARRAY) {
        Array *a = static_cast<Array *>(o);
        Array *c = new Array(a->elemType, a->elemClass, a->length);
        c->data = a->data;
        f.pushRef(toRef(c));
        return;
    }
    if (o->kind == HK_OBJECT) {
        Object *obj = static_cast<Object *>(o);
        Object *c = new Object(obj->cls, static_cast<int>(obj->fields.size()));
        c->fields = obj->fields;
        f.pushRef(toRef(c));
        return;
    }
    vm.throwJava("java/lang/CloneNotSupportedException", "");
}

/**
 * @brief  Nativa de Object.getClass: objeto-classe sintético do receptor.
 * @details Arrays devolvem o descritor como nome ("[I"); objetos, o nome
 *          interno da classe real (despacho dinâmico correto). O objeto
 *          é INTERNADO: o mesmo tipo devolve sempre o mesmo Class.
 */
void obj_getClass(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    HeapObj *o = fromRef(self);
    std::string name;
    if (o != nullptr) {
        if (o->kind == HK_ARRAY) {
            Array *a = static_cast<Array *>(o);
            if (a->elemType == 'L') {
                name = "[L" + a->elemClass + ";";
            } else if (a->elemType == '[') {
                name = "[" + a->elemClass;
            } else {
                name = "[" + std::string(1, a->elemType);
            }
        } else if (o->cls != nullptr) {
            name = o->cls->name;
        }
    }
    ClassRuntime *classClass = vm.area().load("java/lang/Class");
    f.pushRef(classObject(classClass, name));
}

/**
 * @brief  Nativa de Class.getName: nome dotted (ou descritor de array).
 * @details Descritores de array mantêm a forma "[I"/"[[I", mas o nome de
 *          classe dentro de "[L...;" é pontuado, como na JVM real:
 *          String[].getClass().getName() → "[Ljava.lang.String;".
 */
void class_getName(Interpreter &, Frame &f) {
    const Ref self = f.popRef();
    HeapObj *o = fromRef(self);
    std::string name;
    if (o != nullptr && o->kind == HK_CLASS) {
        name = static_cast<ClassObj *>(o)->name;
    }
    if (!name.empty() && name[0] == '[') {
        const std::size_t lpos = name.find('L');
        if (lpos != std::string::npos && name.size() > lpos + 2 &&
            name[name.size() - 1] == ';') {
            name = name.substr(0, lpos + 1) +
                   Interpreter::dottedName(name.substr(lpos + 1, name.size() - lpos - 2)) +
                   ";";
        }
    } else if (!name.empty()) {
        name = Interpreter::dottedName(name);
    }
    f.pushRef(newString(name));
}

// ---------------------------------------------------------------------
// java/lang/String
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de String.<init>(): string vazia.
 */
void str_init(Interpreter &, Frame &f) {
    f.popRef(); // this já nasce com ""
}

/**
 * @brief  Nativa de String.<init>(String): copia o conteúdo.
 */
void str_initStr(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    JString *s = static_cast<JString *>(fromRef(self));
    const JString *o = static_cast<JString *>(fromRef(other));
    s->value = other != 0 ? o->value : "";
}

/**
 * @brief  Nativa de String.`<init>`([C): conteúdo do array de chars.
 */
void str_initChars(Interpreter &, Frame &f) {
    const Ref arrRef = f.popRef();
    const Ref self = f.popRef();
    JString *s = static_cast<JString *>(fromRef(self));
    s->value.clear();
    if (arrRef != 0) {
        Array *a = static_cast<Array *>(fromRef(arrRef));
        for (int32_t i = 0; i < a->length; ++i) {
            Natives::appendUtf8(s->value, arrayGetC(*a, i));
        }
    }
}

/**
 * @brief  Nativa de String.length().
 */
void str_length(Interpreter &, Frame &f) {
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    f.pushInt(static_cast<int32_t>(s->value.size()));
}

/**
 * @brief  Nativa de String.charAt(I) (byte/ASCII; ver DECISOES).
 */
void str_charAt(Interpreter &vm, Frame &f) {
    const int32_t i = f.popInt();
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    if (i < 0 || static_cast<std::size_t>(i) >= s->value.size()) {
        vm.throwJava("java/lang/StringIndexOutOfBoundsException", std::to_string(i));
        return;
    }
    f.pushInt(static_cast<int32_t>(static_cast<uint8_t>(s->value[static_cast<std::size_t>(i)])));
}

/**
 * @brief  Nativa de String.equals(Object): compara conteúdo.
 */
void str_equals(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    HeapObj *s = fromRef(self);
    const bool eq = s != nullptr && o != nullptr && o->kind == HK_STRING &&
                    static_cast<JString *>(s)->value == static_cast<JString *>(o)->value;
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de String.concat(String).
 */
void str_concat(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    const JString *o = static_cast<JString *>(fromRef(other));
    f.pushRef(newString(s->value + (other != 0 ? o->value : "")));
}

/**
 * @brief  Nativa de String.substring(I).
 */
void str_substring1(Interpreter &vm, Frame &f) {
    const int32_t begin = f.popInt();
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    if (begin < 0 || static_cast<std::size_t>(begin) > s->value.size()) {
        vm.throwJava("java/lang/StringIndexOutOfBoundsException", std::to_string(begin));
        return;
    }
    f.pushRef(newString(s->value.substr(static_cast<std::size_t>(begin))));
}

/**
 * @brief  Nativa de String.substring(II).
 */
void str_substring2(Interpreter &vm, Frame &f) {
    const int32_t end = f.popInt();
    const int32_t begin = f.popInt();
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    if (begin < 0 || end > static_cast<int32_t>(s->value.size()) || begin > end) {
        vm.throwJava("java/lang/StringIndexOutOfBoundsException",
                     std::to_string(begin) + ", " + std::to_string(end));
        return;
    }
    f.pushRef(newString(s->value.substr(static_cast<std::size_t>(begin),
                                        static_cast<std::size_t>(end - begin))));
}

/**
 * @brief  Nativa de String.indexOf(I) (busca por byte do char).
 */
void str_indexOf(Interpreter &, Frame &f) {
    const int32_t ch = f.popInt();
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    const std::size_t pos = s->value.find(static_cast<char>(static_cast<uint8_t>(ch)));
    f.pushInt(pos == std::string::npos ? -1 : static_cast<int32_t>(pos));
}

/**
 * @brief  Nativa de String.isEmpty().
 */
void str_isEmpty(Interpreter &, Frame &f) {
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    f.pushInt(s->value.empty() ? 1 : 0);
}

/**
 * @brief  Nativa de String.toUpperCase() (ASCII).
 */
void str_toUpperCase(Interpreter &, Frame &f) {
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    std::string out = s->value;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'a' && out[i] <= 'z') {
            out[i] = static_cast<char>(out[i] - 'a' + 'A');
        }
    }
    f.pushRef(newString(out));
}

/**
 * @brief  Nativa de String.toLowerCase() (ASCII).
 */
void str_toLowerCase(Interpreter &, Frame &f) {
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    std::string out = s->value;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') {
            out[i] = static_cast<char>(out[i] - 'A' + 'a');
        }
    }
    f.pushRef(newString(out));
}

/**
 * @brief  Nativa de String.compareTo(String): lexicográfico.
 */
void str_compareTo(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    const JString *o = static_cast<JString *>(fromRef(other));
    const std::string &a = s->value;
    const std::string b = other != 0 ? o->value : std::string();
    const std::size_t n = a.size() < b.size() ? a.size() : b.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) {
            f.pushInt(static_cast<int32_t>(static_cast<uint8_t>(a[i])) -
                       static_cast<int32_t>(static_cast<uint8_t>(b[i])));
            return;
        }
    }
    f.pushInt(static_cast<int32_t>(a.size()) - static_cast<int32_t>(b.size()));
}

/**
 * @brief  Nativa de String.hashCode(): fórmula Java (h = 31h + c).
 */
void str_hashCode(Interpreter &, Frame &f) {
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    int32_t h = 0;
    for (std::size_t i = 0; i < s->value.size(); ++i) {
        h = static_cast<int32_t>(31u * static_cast<uint32_t>(h) +
                                 static_cast<uint8_t>(s->value[i]));
    }
    f.pushInt(h);
}

/**
 * @brief  Nativa de String.toString(): devolve a própria referência.
 */
void str_toString(Interpreter &, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(self);
}

/**
 * @brief  Nativa de String.valueOf(I).
 */
void str_valueOfI(Interpreter &, Frame &f) {
    f.pushRef(newString(std::to_string(f.popInt())));
}

/**
 * @brief  Nativa de String.valueOf(J).
 */
void str_valueOfJ(Interpreter &, Frame &f) {
    f.pushRef(newString(std::to_string(f.popLong())));
}

/**
 * @brief  Nativa de String.valueOf(F): formato do Float.toString.
 */
void str_valueOfF(Interpreter &, Frame &f) {
    f.pushRef(newString(Natives::javaToString(f.popFloat())));
}

/**
 * @brief  Nativa de String.valueOf(D): formato do Double.toString.
 */
void str_valueOfD(Interpreter &, Frame &f) {
    f.pushRef(newString(Natives::javaToString(f.popDouble())));
}

/**
 * @brief  Nativa de String.valueOf(C): um caractere em UTF-8.
 */
void str_valueOfC(Interpreter &, Frame &f) {
    std::string s;
    Natives::appendUtf8(s, static_cast<uint32_t>(f.popInt()));
    f.pushRef(newString(s));
}

/**
 * @brief  Nativa de String.valueOf(Z): "true"/"false".
 */
void str_valueOfZ(Interpreter &, Frame &f) {
    const bool v = f.popInt() != 0;
    f.pushRef(newString(v ? "true" : "false"));
}

/**
 * @brief  Nativa de String.valueOf([C): conteúdo do array de chars.
 */
void str_valueOfChars(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    std::string s;
    if (r != 0) {
        Array *a = static_cast<Array *>(fromRef(r));
        for (int32_t i = 0; i < a->length; ++i) {
            Natives::appendUtf8(s, arrayGetC(*a, i));
        }
    }
    f.pushRef(newString(s));
}

/**
 * @brief  Nativa de String.valueOf(Object): texto de impressão (null → "null").
 */
void str_valueOfObj(Interpreter &vm, Frame &f) {
    const Ref r = f.popRef();
    f.pushRef(newString(objectText(vm, r)));
}

/**
 * @brief  Nativa de String.toCharArray(): um char por byte.
 * @details Segue a decisão de projeto das Strings por bytes (ASCII nos
 *          testes): cada byte da String vira um char do array.
 */
void str_toCharArray(Interpreter &, Frame &f) {
    JString *s = static_cast<JString *>(fromRef(f.popRef()));
    Array *a = new Array('C', "", static_cast<int32_t>(s->value.size()));
    for (std::size_t i = 0; i < s->value.size(); ++i) {
        arraySetC(*a, static_cast<int32_t>(i),
                  static_cast<uint16_t>(static_cast<uint8_t>(s->value[i])));
    }
    f.pushRef(toRef(a));
}

// ---------------------------------------------------------------------
// java/lang/StringBuilder
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de StringBuilder.`<init>`(): value = "".
 */
void sb_init(Interpreter &, Frame &f) {
    f.popRef(); // this
}

/**
 * @brief  Nativa de StringBuilder.`<init>`(String).
 */
void sb_initStr(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    JStringBuilder *sb = static_cast<JStringBuilder *>(fromRef(f.popRef()));
    const JString *o = static_cast<JString *>(fromRef(other));
    sb->value = other != 0 ? o->value : "";
}

/**
 * @brief  Nativa de StringBuilder.append(String).
 */
void sb_appendStr(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    JStringBuilder *sb = static_cast<JStringBuilder *>(fromRef(self));
    if (other != 0) {
        sb->value += static_cast<JString *>(fromRef(other))->value;
    } else {
        sb->value += "null";
    }
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(I).
 */
void sb_appendI(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    const Ref self = f.popRef();
    static_cast<JStringBuilder *>(fromRef(self))->value += std::to_string(v);
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(J).
 */
void sb_appendJ(Interpreter &, Frame &f) {
    const int64_t v = f.popLong();
    const Ref self = f.popRef();
    static_cast<JStringBuilder *>(fromRef(self))->value += std::to_string(v);
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(F).
 */
void sb_appendF(Interpreter &, Frame &f) {
    const float v = f.popFloat();
    const Ref self = f.popRef();
    static_cast<JStringBuilder *>(fromRef(self))->value += Natives::javaToString(v);
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(D).
 */
void sb_appendD(Interpreter &, Frame &f) {
    const double v = f.popDouble();
    const Ref self = f.popRef();
    static_cast<JStringBuilder *>(fromRef(self))->value += Natives::javaToString(v);
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(C).
 */
void sb_appendC(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    const Ref self = f.popRef();
    Natives::appendUtf8(static_cast<JStringBuilder *>(fromRef(self))->value,
                        static_cast<uint32_t>(static_cast<uint16_t>(v)));
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(Z).
 */
void sb_appendZ(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    const Ref self = f.popRef();
    static_cast<JStringBuilder *>(fromRef(self))->value += (v != 0 ? "true" : "false");
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.append(Object)/append(CharSequence).
 */
void sb_appendObj(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    static_cast<JStringBuilder *>(fromRef(self))->value += objectText(vm, other);
    f.pushRef(self);
}

/**
 * @brief  Nativa de StringBuilder.toString().
 */
void sb_toString(Interpreter &, Frame &f) {
    JStringBuilder *sb = static_cast<JStringBuilder *>(fromRef(f.popRef()));
    f.pushRef(newString(sb->value));
}

/**
 * @brief  Nativa de StringBuilder.length().
 */
void sb_length(Interpreter &, Frame &f) {
    JStringBuilder *sb = static_cast<JStringBuilder *>(fromRef(f.popRef()));
    f.pushInt(static_cast<int32_t>(sb->value.size()));
}

/**
 * @brief  Nativa de StringBuilder.reverse() (bytes; ASCII ok).
 */
void sb_reverse(Interpreter &, Frame &f) {
    const Ref self = f.popRef();
    JStringBuilder *sb = static_cast<JStringBuilder *>(fromRef(self));
    std::string out(sb->value.rbegin(), sb->value.rend());
    sb->value = out;
    f.pushRef(self);
}

// ---------------------------------------------------------------------
// java/io/PrintStream
// ---------------------------------------------------------------------

/**
 * @brief  Devolve o stream (stdout/stderr) do PrintStream `this`.
 * @param[in] self  Referência do PrintStream (desempilhada pela nativa).
 */
std::ostream &streamOf(Ref self) {
    std::map<Ref, std::ostream *>::const_iterator it = g_streams.find(self);
    return it != g_streams.end() && it->second != nullptr ? *it->second : std::cout;
}

/**
 * @brief  Nativa de PrintStream.println() (linha vazia).
 */
void ps_println0(Interpreter &, Frame &f) {
    const Ref self = f.popRef();
    streamOf(self) << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(I).
 */
void ps_printlnI(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    streamOf(f.popRef()) << v << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(J).
 */
void ps_printlnJ(Interpreter &, Frame &f) {
    const int64_t v = f.popLong();
    streamOf(f.popRef()) << v << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(F).
 */
void ps_printlnF(Interpreter &, Frame &f) {
    const float v = f.popFloat();
    streamOf(f.popRef()) << Natives::javaToString(v) << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(D).
 */
void ps_printlnD(Interpreter &, Frame &f) {
    const double v = f.popDouble();
    streamOf(f.popRef()) << Natives::javaToString(v) << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(C).
 */
void ps_printlnC(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    std::string text;
    Natives::appendUtf8(text, static_cast<uint32_t>(static_cast<uint16_t>(v)));
    streamOf(f.popRef()) << text << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(Z).
 */
void ps_printlnZ(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    streamOf(f.popRef()) << (v != 0 ? "true" : "false") << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(String).
 */
void ps_printlnStr(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    std::ostream &os = streamOf(f.popRef());
    if (r == 0) {
        os << "null";
    } else {
        os << static_cast<JString *>(fromRef(r))->value;
    }
    os << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(Object): despacha toString.
 */
void ps_printlnObj(Interpreter &vm, Frame &f) {
    const Ref r = f.popRef();
    const Ref self = f.popRef();
    streamOf(self) << objectText(vm, r) << "\n";
}

/**
 * @brief  Nativa de PrintStream.println(char[]).
 */
void ps_printlnChars(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    std::ostream &os = streamOf(f.popRef());
    if (r == 0) {
        os << "null\n";
        return;
    }
    Array *a = static_cast<Array *>(fromRef(r));
    std::string text;
    for (int32_t i = 0; i < a->length; ++i) {
        Natives::appendUtf8(text, arrayGetC(*a, i));
    }
    os << text << "\n";
}

/**
 * @brief  Nativa de PrintStream.print(I).
 */
void ps_printI(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    streamOf(f.popRef()) << v;
}

/**
 * @brief  Nativa de PrintStream.print(J).
 */
void ps_printJ(Interpreter &, Frame &f) {
    const int64_t v = f.popLong();
    streamOf(f.popRef()) << v;
}

/**
 * @brief  Nativa de PrintStream.print(F).
 */
void ps_printF(Interpreter &, Frame &f) {
    const float v = f.popFloat();
    streamOf(f.popRef()) << Natives::javaToString(v);
}

/**
 * @brief  Nativa de PrintStream.print(D).
 */
void ps_printD(Interpreter &, Frame &f) {
    const double v = f.popDouble();
    streamOf(f.popRef()) << Natives::javaToString(v);
}

/**
 * @brief  Nativa de PrintStream.print(C).
 */
void ps_printC(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    std::string text;
    Natives::appendUtf8(text, static_cast<uint32_t>(static_cast<uint16_t>(v)));
    streamOf(f.popRef()) << text;
}

/**
 * @brief  Nativa de PrintStream.print(Z).
 */
void ps_printZ(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    streamOf(f.popRef()) << (v != 0 ? "true" : "false");
}

/**
 * @brief  Nativa de PrintStream.print(String).
 */
void ps_printStr(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    std::ostream &os = streamOf(f.popRef());
    if (r == 0) {
        os << "null";
    } else {
        os << static_cast<JString *>(fromRef(r))->value;
    }
}

/**
 * @brief  Nativa de PrintStream.print(Object): despacha toString.
 */
void ps_printObj(Interpreter &vm, Frame &f) {
    const Ref r = f.popRef();
    const Ref self = f.popRef();
    streamOf(self) << objectText(vm, r);
}

/**
 * @brief  Nativa de PrintStream.print(char[]).
 */
void ps_printChars(Interpreter &, Frame &f) {
    const Ref r = f.popRef();
    std::ostream &os = streamOf(f.popRef());
    if (r == 0) {
        os << "null";
        return;
    }
    Array *a = static_cast<Array *>(fromRef(r));
    std::string text;
    for (int32_t i = 0; i < a->length; ++i) {
        Natives::appendUtf8(text, arrayGetC(*a, i));
    }
    os << text;
}

// ---------------------------------------------------------------------
// java/lang/Math
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Math.abs(I) (INT32_MIN permanece INT32_MIN).
 */
void math_absI(Interpreter &, Frame &f) {
    const int32_t v = f.popInt();
    f.pushInt(v < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(v)) : v);
}

/**
 * @brief  Nativa de Math.abs(J).
 */
void math_absJ(Interpreter &, Frame &f) {
    const int64_t v = f.popLong();
    f.pushLong(v < 0 ? static_cast<int64_t>(0ull - static_cast<uint64_t>(v)) : v);
}

/**
 * @brief  Nativa de Math.abs(F).
 */
void math_absF(Interpreter &, Frame &f) {
    f.pushFloat(std::fabs(f.popFloat()));
}

/**
 * @brief  Nativa de Math.abs(D).
 */
void math_absD(Interpreter &, Frame &f) {
    f.pushDouble(std::fabs(f.popDouble()));
}

/**
 * @brief  Nativa de Math.max(I).
 */
void math_maxI(Interpreter &, Frame &f) {
    const int32_t b = f.popInt();
    const int32_t a = f.popInt();
    f.pushInt(a > b ? a : b);
}

/**
 * @brief  Nativa de Math.max(J).
 */
void math_maxJ(Interpreter &, Frame &f) {
    const int64_t b = f.popLong();
    const int64_t a = f.popLong();
    f.pushLong(a > b ? a : b);
}

/**
 * @brief  Nativa de Math.max(F).
 */
void math_maxF(Interpreter &, Frame &f) {
    const float b = f.popFloat();
    const float a = f.popFloat();
    f.pushFloat(a > b ? a : b);
}

/**
 * @brief  Nativa de Math.max(D).
 */
void math_maxD(Interpreter &, Frame &f) {
    const double b = f.popDouble();
    const double a = f.popDouble();
    f.pushDouble(a > b ? a : b);
}

/**
 * @brief  Nativa de Math.min(I).
 */
void math_minI(Interpreter &, Frame &f) {
    const int32_t b = f.popInt();
    const int32_t a = f.popInt();
    f.pushInt(a < b ? a : b);
}

/**
 * @brief  Nativa de Math.min(J).
 */
void math_minJ(Interpreter &, Frame &f) {
    const int64_t b = f.popLong();
    const int64_t a = f.popLong();
    f.pushLong(a < b ? a : b);
}

/**
 * @brief  Nativa de Math.min(F).
 */
void math_minF(Interpreter &, Frame &f) {
    const float b = f.popFloat();
    const float a = f.popFloat();
    f.pushFloat(a < b ? a : b);
}

/**
 * @brief  Nativa de Math.min(D).
 */
void math_minD(Interpreter &, Frame &f) {
    const double b = f.popDouble();
    const double a = f.popDouble();
    f.pushDouble(a < b ? a : b);
}

/**
 * @brief  Nativa de Math.sqrt(D).
 */
void math_sqrt(Interpreter &, Frame &f) {
    f.pushDouble(std::sqrt(f.popDouble()));
}

/**
 * @brief  Nativa de Math.pow(DD).
 */
void math_pow(Interpreter &, Frame &f) {
    const double y = f.popDouble();
    const double x = f.popDouble();
    f.pushDouble(std::pow(x, y));
}

/**
 * @brief  Nativa de Math.round(D)J: floor(x + 0.5) com saturação.
 * @details Semântica do Java: round(-2.5) = -2 (floor soma ANTES de
 *          truncar). NaN → 0; +inf ou valor ≥ Long.MAX (como double,
 *          2^63) → Long.MAX_VALUE; -inf ou valor ≤ Long.MIN_VALUE →
 *          Long.MIN_VALUE.
 */
void math_roundD(Interpreter &, Frame &f) {
    const double v = f.popDouble();
    int64_t r = 0;
    if (std::isnan(v)) {
        r = 0;
    } else if (v >= 9223372036854775808.0) { // >= 2^63 (Long.MAX arredonda p/ cima)
        r = INT64_MAX;
    } else if (v < -9223372036854775808.0) {  // < -2^63
        r = INT64_MIN;
    } else {
        r = static_cast<int64_t>(std::floor(v + 0.5));
    }
    f.pushLong(r);
}

/**
 * @brief  Nativa de Math.round(F)I: floor(x + 0.5) com saturação.
 * @details Mesma semântica do Java: round(-2.5f) = -2. NaN → 0;
 *          +inf ou valor ≥ 2^31 (Integer.MAX como float) →
 *          Integer.MAX_VALUE; -inf ou ≤ Integer.MIN_VALUE →
 *          Integer.MIN_VALUE.
 */
void math_roundF(Interpreter &, Frame &f) {
    const float v = f.popFloat();
    int32_t r = 0;
    if (std::isnan(v)) {
        r = 0;
    } else if (v >= 2147483648.0f) { // >= 2^31 (Integer.MAX como float)
        r = INT32_MAX;
    } else if (v < -2147483648.0f) { // < -2^31
        r = INT32_MIN;
    } else {
        r = static_cast<int32_t>(std::floor(v + 0.5f));
    }
    f.pushInt(r);
}

// ---------------------------------------------------------------------
// java/lang/Integer
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Integer.parseInt(String): decimal com sinal.
 * @throws NumberFormatException com a mensagem do Java 8 em formato ruim.
 */
void integer_parseInt(Interpreter &vm, Frame &f) {
    const Ref r = f.popRef();
    if (r == 0) {
        vm.throwJava("java/lang/NumberFormatException", "Cannot parse null string");
        return;
    }
    const std::string &s = static_cast<JString *>(fromRef(r))->value;
    std::size_t i = 0;
    bool negative = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
        negative = s[i] == '-';
        ++i;
    }
    if (i >= s.size()) {
        vm.throwJava("java/lang/NumberFormatException", "For input string: \"" + s + "\"");
        return;
    }
    int64_t acc = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') {
            vm.throwJava("java/lang/NumberFormatException", "For input string: \"" + s + "\"");
            return;
        }
        acc = acc * 10 + (s[i] - '0');
        if (acc > 4294967296ll) { // estourou int com folga
            vm.throwJava("java/lang/NumberFormatException", "For input string: \"" + s + "\"");
            return;
        }
    }
    if (negative) {
        acc = -acc;
    }
    if (acc < INT32_MIN || acc > INT32_MAX) {
        vm.throwJava("java/lang/NumberFormatException", "For input string: \"" + s + "\"");
        return;
    }
    f.pushInt(static_cast<int32_t>(acc));
}

// ---------------------------------------------------------------------
// java/lang/Enum (superclasse sintética dos enums do usuário)
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Enum.`<init>`(String, int): guarda name e ordinal.
 * @details O `<init>` do enum do usuário repassa (name, ordinal) ao
 *          super via invokespecial; os campos ficam nos slots herdados.
 */
void enum_init(Interpreter &vm, Frame &f) {
    const int32_t ordinal = f.popInt();
    const Ref nameRef = f.popRef();
    const Ref self = f.popRef();
    setInstanceField(vm, self, "name", "Ljava/lang/String;", nameRef);
    setInstanceField(vm, self, "ordinal", "I",
                     static_cast<Slot>(static_cast<uint32_t>(ordinal)));
}

/**
 * @brief  Nativa de Enum.ordinal().
 */
void enum_ordinal(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "ordinal", "I")));
}

/**
 * @brief  Nativa de Enum.name().
 */
void enum_name(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(getInstanceField(vm, self, "name", "Ljava/lang/String;"));
}

/**
 * @brief  Nativa de Enum.toString(): devolve o próprio campo name.
 */
void enum_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(getInstanceField(vm, self, "name", "Ljava/lang/String;"));
}

/**
 * @brief  Nativa de Enum.equals(Object): identidade (constante é singleton).
 */
void enum_equals(Interpreter &, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    f.pushInt(self == other ? 1 : 0);
}

/**
 * @brief  Nativa de Enum.hashCode(): identidade (ref).
 */
void enum_hashCode(Interpreter &, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(self));
}

/**
 * @brief  Nativa de Enum.compareTo(Enum): ordinal próprio menos o do outro.
 */
void enum_compareTo(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    const int32_t a = static_cast<int32_t>(getInstanceField(vm, self, "ordinal", "I"));
    const int32_t b = static_cast<int32_t>(getInstanceField(vm, other, "ordinal", "I"));
    f.pushInt(a - b);
}

/**
 * @brief  Nativa de Enum.valueOf(Class, String): constante pelo nome.
 * @details Lê o campo static do nome dado na classe do enum (descritor
 *          "L<Classe>;"); o `values()`/`valueOf(String)` gerados pelo
 *          javac repassam para cá. O <clinit> da classe já garantiu as
 *          constantes (valueOf só roda depois da inicialização).
 * @throws IllegalArgumentException se não existir a constante.
 */
void enum_valueOf(Interpreter &vm, Frame &f) {
    const Ref nameRef = f.popRef();
    const Ref classRef = f.popRef();
    HeapObj *co = fromRef(classRef);
    std::string clsName;
    if (co != nullptr && co->kind == HK_CLASS) {
        clsName = static_cast<ClassObj *>(co)->name;
    }
    std::string constName;
    if (nameRef != 0) {
        constName = static_cast<JString *>(fromRef(nameRef))->value;
    }
    ClassRuntime *ec = vm.area().load(clsName);
    vm.area().ensureInitialized(ec, vm);
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs = vm.area().findField(ec, constName, "L" + clsName + ";", &owner);
    if (fs == nullptr) {
        vm.throwJava("java/lang/IllegalArgumentException",
                     "No enum constant " + Interpreter::dottedName(clsName) + "." + constName);
        return;
    }
    f.pushRef(owner->statics[static_cast<std::size_t>(fs->slotIndex)]);
}

// ---------------------------------------------------------------------
// java/lang/Integer (wrapper p/ autoboxing)
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Integer.valueOf(I): cria o wrapper com o campo value.
 */
void integer_valueOf(Interpreter &vm, Frame &f) {
    const int32_t v = f.popInt();
    ClassRuntime *c = vm.area().load("java/lang/Integer");
    Object *o = new Object(c, c->instanceSlotCount);
    setInstanceField(vm, toRef(o), "value", "I",
                     static_cast<Slot>(static_cast<uint32_t>(v)));
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Integer.intValue().
 */
void integer_intValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "value", "I")));
}

/**
 * @brief  Nativa de Integer.toString().
 */
void integer_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(newString(std::to_string(
        static_cast<int32_t>(getInstanceField(vm, self, "value", "I")))));
}

/**
 * @brief  Nativa de Integer.toString(I) static.
 */
void integer_toStringStatic(Interpreter &, Frame &f) {
    f.pushRef(newString(std::to_string(f.popInt())));
}

/**
 * @brief  Nativa de Integer.equals(Object): compara valores.
 */
void integer_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Integer")) {
        eq = static_cast<int32_t>(getInstanceField(vm, self, "value", "I")) ==
             static_cast<int32_t>(getInstanceField(vm, other, "value", "I"));
    }
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de Integer.hashCode(): o próprio valor.
 */
void integer_hashCode(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "value", "I")));
}

/**
 * @brief  Nativa de Integer.compareTo(Integer): Integer.compare (sem overflow).
 */
void integer_compareTo(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    const int32_t a = static_cast<int32_t>(getInstanceField(vm, self, "value", "I"));
    const int32_t b = static_cast<int32_t>(getInstanceField(vm, other, "value", "I"));
    f.pushInt(a < b ? -1 : (a == b ? 0 : 1));
}

// ---------------------------------------------------------------------
// java/lang/Character e java/lang/Boolean (wrappers mínimos)
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Character.valueOf(C).
 */
void character_valueOf(Interpreter &vm, Frame &f) {
    const int32_t v = f.popInt(); // char empilhado como int
    ClassRuntime *c = vm.area().load("java/lang/Character");
    Object *o = new Object(c, c->instanceSlotCount);
    setInstanceField(vm, toRef(o), "value", "C",
                     static_cast<Slot>(static_cast<uint32_t>(v)));
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Character.charValue().
 */
void character_charValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "value", "C")));
}

/**
 * @brief  Nativa de Character.isDigit(C) (ASCII).
 */
void character_isDigit(Interpreter &, Frame &f) {
    const int32_t c = f.popInt();
    f.pushInt(c >= '0' && c <= '9' ? 1 : 0);
}

/**
 * @brief  Nativa de Character.isLetter(C) (ASCII).
 */
void character_isLetter(Interpreter &, Frame &f) {
    const int32_t c = f.popInt();
    f.pushInt((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ? 1 : 0);
}

/**
 * @brief  Nativa de Character.toUpperCase(C) (ASCII).
 */
void character_toUpperCase(Interpreter &, Frame &f) {
    const int32_t c = f.popInt();
    f.pushInt(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
}

/**
 * @brief  Nativa de Character.toString(): o caractere como String.
 */
void character_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    std::string s;
    Natives::appendUtf8(s, static_cast<uint32_t>(
                               static_cast<int32_t>(getInstanceField(vm, self, "value", "C"))));
    f.pushRef(newString(s));
}

/**
 * @brief  Nativa de Boolean.valueOf(Z).
 */
void boolean_valueOf(Interpreter &vm, Frame &f) {
    const int32_t v = f.popInt();
    ClassRuntime *c = vm.area().load("java/lang/Boolean");
    Object *o = new Object(c, c->instanceSlotCount);
    setInstanceField(vm, toRef(o), "value", "Z",
                     static_cast<Slot>(static_cast<uint32_t>(v)));
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Boolean.booleanValue().
 */
void boolean_booleanValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "value", "Z")));
}

/**
 * @brief  Nativa de Boolean.equals(Object): compara valores.
 */
void boolean_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Boolean")) {
        eq = static_cast<int32_t>(getInstanceField(vm, self, "value", "Z")) ==
             static_cast<int32_t>(getInstanceField(vm, other, "value", "Z"));
    }
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de Boolean.toString(): "true"/"false".
 */
void boolean_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    const bool v = getInstanceField(vm, self, "value", "Z") != 0;
    f.pushRef(newString(v ? "true" : "false"));
}

// ---------------------------------------------------------------------
// Wrappers Long, Double, Float, Short e Byte (autoboxing, como Integer)
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Long.valueOf(J): cria o wrapper com o campo value (2 slots).
 */
void long_valueOf(Interpreter &vm, Frame &f) {
    const int64_t v = f.popLong();
    ClassRuntime *c = vm.area().load("java/lang/Long");
    Object *o = new Object(c, c->instanceSlotCount);
    Slot hi = 0, lo = 0;
    longToSlots(v, hi, lo);
    setInstanceWide(vm, toRef(o), "value", "J", hi, lo);
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Long.longValue()J.
 */
void long_longValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    Slot hi = 0, lo = 0;
    getInstanceWide(vm, self, "value", "J", hi, lo);
    f.pushLong(slotsToLong(hi, lo));
}

/**
 * @brief  Nativa de Long.toString().
 */
void long_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    Slot hi = 0, lo = 0;
    getInstanceWide(vm, self, "value", "J", hi, lo);
    f.pushRef(newString(std::to_string(slotsToLong(hi, lo))));
}

/**
 * @brief  Nativa de Long.equals(Object): mesmo tipo e mesmo valor.
 */
void long_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Long")) {
        Slot a1 = 0, a2 = 0, b1 = 0, b2 = 0;
        getInstanceWide(vm, self, "value", "J", a1, a2);
        getInstanceWide(vm, other, "value", "J", b1, b2);
        eq = a1 == b1 && a2 == b2;
    }
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de Double.valueOf(D): cria o wrapper com o campo value (2 slots).
 */
void double_valueOf(Interpreter &vm, Frame &f) {
    const double v = f.popDouble();
    ClassRuntime *c = vm.area().load("java/lang/Double");
    Object *o = new Object(c, c->instanceSlotCount);
    Slot hi = 0, lo = 0;
    doubleToSlots(v, hi, lo);
    setInstanceWide(vm, toRef(o), "value", "D", hi, lo);
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Double.doubleValue()D.
 */
void double_doubleValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    Slot hi = 0, lo = 0;
    getInstanceWide(vm, self, "value", "D", hi, lo);
    f.pushDouble(slotsToDouble(hi, lo));
}

/**
 * @brief  Nativa de Double.toString(): formato do Double.toString da JVM.
 */
void double_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    Slot hi = 0, lo = 0;
    getInstanceWide(vm, self, "value", "D", hi, lo);
    f.pushRef(newString(Natives::javaToString(slotsToDouble(hi, lo))));
}

/**
 * @brief  Nativa de Double.equals(Object): compara os BITS, como a JVM
 *         (NaN.equals(NaN) é true; 0.0 não equals -0.0).
 */
void double_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Double")) {
        Slot a1 = 0, a2 = 0, b1 = 0, b2 = 0;
        getInstanceWide(vm, self, "value", "D", a1, a2);
        getInstanceWide(vm, other, "value", "D", b1, b2);
        eq = a1 == b1 && a2 == b2;
    }
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de Float.valueOf(F): cria o wrapper com o campo value.
 */
void float_valueOf(Interpreter &vm, Frame &f) {
    const float v = f.popFloat();
    ClassRuntime *c = vm.area().load("java/lang/Float");
    Object *o = new Object(c, c->instanceSlotCount);
    setInstanceField(vm, toRef(o), "value", "F", floatToSlot(v));
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Float.floatValue()F.
 */
void float_floatValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushFloat(slotToFloat(getInstanceField(vm, self, "value", "F")));
}

/**
 * @brief  Nativa de Float.toString(): formato do Float.toString da JVM.
 */
void float_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(newString(
        Natives::javaToString(slotToFloat(getInstanceField(vm, self, "value", "F")))));
}

/**
 * @brief  Nativa de Float.equals(Object): compara os bits (floatToIntBits),
 *         como a JVM real.
 */
void float_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Float")) {
        eq = getInstanceField(vm, self, "value", "F") ==
             getInstanceField(vm, other, "value", "F");
    }
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de Short.valueOf(S): short empilhado como int.
 */
void short_valueOf(Interpreter &vm, Frame &f) {
    const int32_t v = f.popInt();
    ClassRuntime *c = vm.area().load("java/lang/Short");
    Object *o = new Object(c, c->instanceSlotCount);
    setInstanceField(vm, toRef(o), "value", "S",
                     static_cast<Slot>(static_cast<uint32_t>(v)));
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Short.shortValue()S.
 */
void short_shortValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "value", "S")));
}

/**
 * @brief  Nativa de Short.toString().
 */
void short_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(newString(std::to_string(
        static_cast<int32_t>(getInstanceField(vm, self, "value", "S")))));
}

/**
 * @brief  Nativa de Short.equals(Object): mesmo tipo e mesmo valor.
 */
void short_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Short")) {
        eq = static_cast<int32_t>(getInstanceField(vm, self, "value", "S")) ==
             static_cast<int32_t>(getInstanceField(vm, other, "value", "S"));
    }
    f.pushInt(eq ? 1 : 0);
}

/**
 * @brief  Nativa de Byte.valueOf(B): byte empilhado como int.
 */
void byte_valueOf(Interpreter &vm, Frame &f) {
    const int32_t v = f.popInt();
    ClassRuntime *c = vm.area().load("java/lang/Byte");
    Object *o = new Object(c, c->instanceSlotCount);
    setInstanceField(vm, toRef(o), "value", "B",
                     static_cast<Slot>(static_cast<uint32_t>(v)));
    f.pushRef(toRef(o));
}

/**
 * @brief  Nativa de Byte.byteValue()B.
 */
void byte_byteValue(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushInt(static_cast<int32_t>(getInstanceField(vm, self, "value", "B")));
}

/**
 * @brief  Nativa de Byte.toString().
 */
void byte_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(newString(std::to_string(
        static_cast<int32_t>(getInstanceField(vm, self, "value", "B")))));
}

/**
 * @brief  Nativa de Byte.equals(Object): mesmo tipo e mesmo valor.
 */
void byte_equals(Interpreter &vm, Frame &f) {
    const Ref other = f.popRef();
    const Ref self = f.popRef();
    HeapObj *o = fromRef(other);
    bool eq = false;
    if (o != nullptr && o->kind == HK_OBJECT && o->cls != nullptr &&
        vm.area().isSubclassOf(o->cls, "java/lang/Byte")) {
        eq = static_cast<int32_t>(getInstanceField(vm, self, "value", "B")) ==
             static_cast<int32_t>(getInstanceField(vm, other, "value", "B"));
    }
    f.pushInt(eq ? 1 : 0);
}

// ---------------------------------------------------------------------
// java/util/Objects
// ---------------------------------------------------------------------

/**
 * @brief  Nativa de Objects.requireNonNull(Object).
 * @details O javac novo usa este método como checagem de null ao montar
 *          a classe interna não estática (this$0 = requireNonNull(outer)).
 * @throws NullPointerException se o argumento for null.
 */
void objects_requireNonNull(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    if (self == 0) {
        vm.throwJava("java/lang/NullPointerException", "");
        return;
    }
    f.pushRef(self);
}

/**
 * @brief  Nativa de Objects.requireNonNull(Object, String).
 * @throws NullPointerException com a mensagem dada se o argumento for null.
 */
void objects_requireNonNullMsg(Interpreter &vm, Frame &f) {
    const Ref msg = f.popRef();
    const Ref self = f.popRef();
    if (self == 0) {
        std::string text;
        if (msg != 0) {
            text = static_cast<JString *>(fromRef(msg))->value;
        }
        vm.throwJava("java/lang/NullPointerException", text);
        return;
    }
    f.pushRef(self);
}

// ---------------------------------------------------------------------
// Exceções (Throwable e filhas sintéticas)
// ---------------------------------------------------------------------

/**
 * @brief  Lê o slot do campo detailMessage do objeto de exceção.
 * @param[in] vm   Interpretador (área de métodos).
 * @param[in] ref  Referência da exceção.
 * @return     Ref da mensagem (0 se nula).
 */
Ref exceptionMessage(Interpreter &vm, Ref ref) {
    Object *obj = static_cast<Object *>(fromRef(ref));
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs =
        vm.area().findField(obj->cls, "detailMessage", "Ljava/lang/String;", &owner);
    if (fs == nullptr || fs->slotIndex >= static_cast<int>(obj->fields.size())) {
        return 0;
    }
    return obj->fields[static_cast<std::size_t>(fs->slotIndex)];
}

/**
 * @brief  Grava o slot detailMessage do objeto de exceção.
 */
void setExceptionMessage(Interpreter &vm, Ref ref, Ref msg) {
    Object *obj = static_cast<Object *>(fromRef(ref));
    ClassRuntime *owner = nullptr;
    const FieldSlotInfo *fs =
        vm.area().findField(obj->cls, "detailMessage", "Ljava/lang/String;", &owner);
    if (fs != nullptr && fs->slotIndex < static_cast<int>(obj->fields.size())) {
        obj->fields[static_cast<std::size_t>(fs->slotIndex)] = msg;
    }
}

/**
 * @brief  Nativa de Throwable.`<init>`()V: mensagem nula.
 */
void ex_init(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    setExceptionMessage(vm, self, 0);
}

/**
 * @brief  Nativa de Throwable.`<init>`(String): grava a mensagem.
 */
void ex_initMsg(Interpreter &vm, Frame &f) {
    const Ref msg = f.popRef();
    const Ref self = f.popRef();
    setExceptionMessage(vm, self, msg);
}

/**
 * @brief  Nativa de Throwable.getMessage().
 */
void ex_getMessage(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    f.pushRef(exceptionMessage(vm, self));
}

/**
 * @brief  Nativa de Throwable.toString(): "Classe: mensagem".
 */
void ex_toString(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    Object *obj = static_cast<Object *>(fromRef(self));
    std::string text = Interpreter::dottedName(obj->cls->name);
    const Ref msg = exceptionMessage(vm, self);
    if (msg != 0) {
        text += ": " + static_cast<JString *>(fromRef(msg))->value;
    }
    f.pushRef(newString(text));
}

/**
 * @brief  Nativa de Throwable.printStackTrace(): toString em stderr.
 */
void ex_printStackTrace(Interpreter &vm, Frame &f) {
    const Ref self = f.popRef();
    std::cout.flush();
    std::cerr << objectText(vm, self) << "\n";
}

} // namespace

namespace Natives {

/**
 * @brief  Anexa o caractere (code point) em UTF-8 ao final da string.
 * @details Codificação UTF-8 padrão (1 a 3 bytes para o BMP).
 */
void appendUtf8(std::string &out, uint32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

/**
 * @brief  Devolve o texto de impressão padrão de um objeto sem toString.
 * @details Formato Java: `Nome.Com.Pontos@hash` (hash = índice da ref em
 *          hex). Arrays usam o descritor (`[I@1a2b`).
 * @return     Texto padrão do Object.toString.
 */
std::string defaultToString(Ref r) {
    HeapObj *o = fromRef(r);
    if (o == nullptr) {
        return "null";
    }
    char hash[32];
    std::snprintf(hash, sizeof hash, "%x", static_cast<unsigned>(r));
    if (o->kind == HK_ARRAY) {
        Array *a = static_cast<Array *>(o);
        std::string name;
        if (a->elemType == 'L') {
            name = "[L" + a->elemClass + ";";
        } else if (a->elemType == '[') {
            name = "[" + a->elemClass;
        } else {
            name = "[" + std::string(1, a->elemType);
        }
        return name + "@" + hash;
    }
    if (o->cls == nullptr) {
        return std::string("?@") + hash;
    }
    return Interpreter::dottedName(o->cls->name) + "@" + hash;
}

/**
 * @brief  Formata um ponto flutuante com o algoritmo do Float/Double.toString.
 * @details Template compartilhado: menor precisão p (1..maxPrec) cujo
 *          snprintf("%.{p}e") lido de volta reproduz os bits; notação
 *          decimal para -3 <= expoente <= 6 e científica fora.
 * @param[in] value     Valor (double; floats são exatos em double).
 * @param[in] isFloat   true para float (strtof, p<=9), false para double.
 * @return     Texto idêntico ao Java.
 */
static std::string formatJavaDouble(double value, bool isFloat) {
    if (std::isnan(value)) {
        return "NaN";
    }
    if (std::isinf(value)) {
        return value > 0 ? "Infinity" : "-Infinity";
    }
    if (value == 0.0) {
        return std::signbit(value) ? "-0.0" : "0.0";
    }

    const int maxPrec = isFloat ? 9 : 17;
    std::string digits;
    int exp10 = 0;
    bool negative = false;

    for (int p = 1; p <= maxPrec; ++p) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.*e", p, value);
        bool same = false;
        if (isFloat) {
            const float back = std::strtof(buf, nullptr);
            const float orig = static_cast<float>(value);
            same = std::memcmp(&back, &orig, sizeof(float)) == 0;
        } else {
            const double back = std::strtod(buf, nullptr);
            same = std::memcmp(&back, &value, sizeof(double)) == 0;
        }
        if (same || p == maxPrec) {
            // Quebra buf em sinal, dígitos e expoente.
            negative = buf[0] == '-';
            const char *e = std::strchr(buf, 'e');
            exp10 = std::atoi(e + 1);
            digits.clear();
            for (const char *c = buf + (negative ? 1 : 0); c != e; ++c) {
                if (*c != '.') {
                    digits.push_back(*c);
                }
            }
            break;
        }
    }

    std::string out;
    if (exp10 >= -3 && exp10 < 7) {
        // Notação decimal com pelo menos um dígito após o ponto.
        std::string integer;
        std::string frac;
        const std::size_t L = digits.size();
        if (exp10 >= static_cast<int>(L) - 1) {
            integer = digits;
            integer.append(static_cast<std::size_t>(exp10 - (static_cast<int>(L) - 1)), '0');
            frac = "0";
        } else if (exp10 >= 0) {
            integer = digits.substr(0, static_cast<std::size_t>(exp10) + 1);
            frac = digits.substr(static_cast<std::size_t>(exp10) + 1);
        } else {
            integer = "0";
            frac.assign(static_cast<std::size_t>(-exp10 - 1), '0');
            frac += digits;
        }
        // Corta zeros à direita da parte fracionária (mínimo um dígito).
        std::size_t fl = frac.size();
        while (fl > 1 && frac[fl - 1] == '0') {
            --fl;
        }
        frac = frac.substr(0, fl);
        out = integer + "." + frac;
    } else {
        // Notação científica Java: d.dddE±n sem '+' e sem zeros à esquerda.
        std::string frac = digits.size() > 1 ? digits.substr(1) : "0";
        std::size_t fl = frac.size();
        while (fl > 1 && frac[fl - 1] == '0') {
            --fl;
        }
        frac = frac.substr(0, fl);
        out = digits.substr(0, 1) + "." + frac + "E" + std::to_string(exp10);
    }
    return negative ? "-" + out : out;
}

/**
 * @brief  Formata um float exatamente como Float.toString da JVM.
 * @return     Texto idêntico ao que o Java imprime.
 */
std::string javaToString(float v) {
    return formatJavaDouble(static_cast<double>(v), true);
}

/**
 * @brief  Formata um double exatamente como Double.toString da JVM.
 * @return     Texto idêntico ao que o Java imprime.
 */
std::string javaToString(double v) {
    return formatJavaDouble(v, false);
}

/**
 * @brief  Cria e registra todas as classes sintéticas na área de métodos.
 * @details Monta a hierarquia: Object; String e StringBuilder; System
 *          (campos static out/err com PrintStreams para stdout/stderr);
 *          Math e Integer; e as exceções Throwable → Exception →
 *          RuntimeException → filhas, mais Error e IndexOutOfBounds.
 */
void registerAll(MethodArea &area) {
    if (area.findLoaded("java/lang/Object") != nullptr) {
        return; // Já registrado (segundo Interpreter no mesmo processo).
    }

    // ---- java/lang/Object ----
    ClassRuntime *object = makeClass(area, "java/lang/Object", "");
    addMethod(object, "<init>", "()V", &obj_init);
    addMethod(object, "toString", "()Ljava/lang/String;", &obj_toString);
    addMethod(object, "hashCode", "()I", &obj_hashCode);
    addMethod(object, "equals", "(Ljava/lang/Object;)Z", &obj_equals);
    addMethod(object, "getClass", "()Ljava/lang/Class;", &obj_getClass);
    addMethod(object, "clone", "()Ljava/lang/Object;", &obj_clone);

    // ---- java/lang/Class ----
    ClassRuntime *classClass = makeClass(area, "java/lang/Class", "java/lang/Object");
    addMethod(classClass, "getName", "()Ljava/lang/String;", &class_getName);

    // ---- java/lang/String ----
    ClassRuntime *str = makeClass(area, "java/lang/String", "java/lang/Object");
    addMethod(str, "<init>", "()V", &str_init);
    addMethod(str, "<init>", "(Ljava/lang/String;)V", &str_initStr);
    addMethod(str, "<init>", "([C)V", &str_initChars);
    addMethod(str, "length", "()I", &str_length);
    addMethod(str, "charAt", "(I)C", &str_charAt);
    addMethod(str, "equals", "(Ljava/lang/Object;)Z", &str_equals);
    addMethod(str, "concat", "(Ljava/lang/String;)Ljava/lang/String;", &str_concat);
    addMethod(str, "substring", "(I)Ljava/lang/String;", &str_substring1);
    addMethod(str, "substring", "(II)Ljava/lang/String;", &str_substring2);
    addMethod(str, "indexOf", "(I)I", &str_indexOf);
    addMethod(str, "isEmpty", "()Z", &str_isEmpty);
    addMethod(str, "toUpperCase", "()Ljava/lang/String;", &str_toUpperCase);
    addMethod(str, "toLowerCase", "()Ljava/lang/String;", &str_toLowerCase);
    addMethod(str, "compareTo", "(Ljava/lang/String;)I", &str_compareTo);
    addMethod(str, "hashCode", "()I", &str_hashCode);
    addMethod(str, "toString", "()Ljava/lang/String;", &str_toString);
    addMethod(str, "valueOf", "(I)Ljava/lang/String;", &str_valueOfI);
    addMethod(str, "valueOf", "(J)Ljava/lang/String;", &str_valueOfJ);
    addMethod(str, "valueOf", "(F)Ljava/lang/String;", &str_valueOfF);
    addMethod(str, "valueOf", "(D)Ljava/lang/String;", &str_valueOfD);
    addMethod(str, "valueOf", "(C)Ljava/lang/String;", &str_valueOfC);
    addMethod(str, "valueOf", "(Z)Ljava/lang/String;", &str_valueOfZ);
    addMethod(str, "valueOf", "([C)Ljava/lang/String;", &str_valueOfChars);
    addMethod(str, "valueOf", "(Ljava/lang/Object;)Ljava/lang/String;", &str_valueOfObj);
    addMethod(str, "toCharArray", "()[C", &str_toCharArray);

    // ---- java/lang/StringBuilder ----
    ClassRuntime *sb = makeClass(area, "java/lang/StringBuilder", "java/lang/Object");
    addMethod(sb, "<init>", "()V", &sb_init);
    addMethod(sb, "<init>", "(Ljava/lang/String;)V", &sb_initStr);
    addMethod(sb, "append", "(Ljava/lang/String;)Ljava/lang/StringBuilder;", &sb_appendStr);
    addMethod(sb, "append", "(I)Ljava/lang/StringBuilder;", &sb_appendI);
    addMethod(sb, "append", "(J)Ljava/lang/StringBuilder;", &sb_appendJ);
    addMethod(sb, "append", "(F)Ljava/lang/StringBuilder;", &sb_appendF);
    addMethod(sb, "append", "(D)Ljava/lang/StringBuilder;", &sb_appendD);
    addMethod(sb, "append", "(C)Ljava/lang/StringBuilder;", &sb_appendC);
    addMethod(sb, "append", "(Z)Ljava/lang/StringBuilder;", &sb_appendZ);
    addMethod(sb, "append", "(Ljava/lang/Object;)Ljava/lang/StringBuilder;", &sb_appendObj);
    addMethod(sb, "append", "(Ljava/lang/CharSequence;)Ljava/lang/StringBuilder;", &sb_appendObj);
    addMethod(sb, "toString", "()Ljava/lang/String;", &sb_toString);
    addMethod(sb, "length", "()I", &sb_length);
    addMethod(sb, "reverse", "()Ljava/lang/StringBuilder;", &sb_reverse);

    // ---- java/lang/StringBuffer (alias antigo do StringBuilder) ----
    // O javac antigo (antes do release 9) emitia StringBuffer na
    // concatenação; as mesmas nativas servem para os dois.
    ClassRuntime *sbuf = makeClass(area, "java/lang/StringBuffer", "java/lang/Object");
    addMethod(sbuf, "<init>", "()V", &sb_init);
    addMethod(sbuf, "<init>", "(Ljava/lang/String;)V", &sb_initStr);
    addMethod(sbuf, "append", "(Ljava/lang/String;)Ljava/lang/StringBuffer;", &sb_appendStr);
    addMethod(sbuf, "append", "(I)Ljava/lang/StringBuffer;", &sb_appendI);
    addMethod(sbuf, "append", "(J)Ljava/lang/StringBuffer;", &sb_appendJ);
    addMethod(sbuf, "append", "(F)Ljava/lang/StringBuffer;", &sb_appendF);
    addMethod(sbuf, "append", "(D)Ljava/lang/StringBuffer;", &sb_appendD);
    addMethod(sbuf, "append", "(C)Ljava/lang/StringBuffer;", &sb_appendC);
    addMethod(sbuf, "append", "(Z)Ljava/lang/StringBuffer;", &sb_appendZ);
    addMethod(sbuf, "append", "(Ljava/lang/Object;)Ljava/lang/StringBuffer;", &sb_appendObj);
    addMethod(sbuf, "append", "(Ljava/lang/CharSequence;)Ljava/lang/StringBuffer;", &sb_appendObj);
    addMethod(sbuf, "toString", "()Ljava/lang/String;", &sb_toString);
    addMethod(sbuf, "length", "()I", &sb_length);
    addMethod(sbuf, "reverse", "()Ljava/lang/StringBuffer;", &sb_reverse);

    // ---- java/io/PrintStream + java/lang/System ----
    ClassRuntime *ps = makeClass(area, "java/io/PrintStream", "java/lang/Object");
    addMethod(ps, "println", "()V", &ps_println0);
    addMethod(ps, "println", "(I)V", &ps_printlnI);
    addMethod(ps, "println", "(J)V", &ps_printlnJ);
    addMethod(ps, "println", "(F)V", &ps_printlnF);
    addMethod(ps, "println", "(D)V", &ps_printlnD);
    addMethod(ps, "println", "(C)V", &ps_printlnC);
    addMethod(ps, "println", "(Z)V", &ps_printlnZ);
    addMethod(ps, "println", "(Ljava/lang/String;)V", &ps_printlnStr);
    addMethod(ps, "println", "(Ljava/lang/Object;)V", &ps_printlnObj);
    addMethod(ps, "println", "([C)V", &ps_printlnChars);
    addMethod(ps, "print", "(I)V", &ps_printI);
    addMethod(ps, "print", "(J)V", &ps_printJ);
    addMethod(ps, "print", "(F)V", &ps_printF);
    addMethod(ps, "print", "(D)V", &ps_printD);
    addMethod(ps, "print", "(C)V", &ps_printC);
    addMethod(ps, "print", "(Z)V", &ps_printZ);
    addMethod(ps, "print", "(Ljava/lang/String;)V", &ps_printStr);
    addMethod(ps, "print", "(Ljava/lang/Object;)V", &ps_printObj);
    addMethod(ps, "print", "([C)V", &ps_printChars);

    ClassRuntime *system = makeClass(area, "java/lang/System", "java/lang/Object");
    const int outSlot = addField(system, "out", "Ljava/io/PrintStream;", true);
    const int errSlot = addField(system, "err", "Ljava/io/PrintStream;", true);
    const Ref outRef = toRef(new Object(ps, 0));
    const Ref errRef = toRef(new Object(ps, 0));
    g_streams[outRef] = &std::cout;
    g_streams[errRef] = &std::cerr;
    system->statics[static_cast<std::size_t>(outSlot)] = outRef;
    system->statics[static_cast<std::size_t>(errSlot)] = errRef;

    // ---- java/lang/Math ----
    ClassRuntime *math = makeClass(area, "java/lang/Math", "java/lang/Object");
    addMethod(math, "abs", "(I)I", &math_absI);
    addMethod(math, "abs", "(J)J", &math_absJ);
    addMethod(math, "abs", "(F)F", &math_absF);
    addMethod(math, "abs", "(D)D", &math_absD);
    addMethod(math, "max", "(II)I", &math_maxI);
    addMethod(math, "max", "(JJ)J", &math_maxJ);
    addMethod(math, "max", "(FF)F", &math_maxF);
    addMethod(math, "max", "(DD)D", &math_maxD);
    addMethod(math, "min", "(II)I", &math_minI);
    addMethod(math, "min", "(JJ)J", &math_minJ);
    addMethod(math, "min", "(FF)F", &math_minF);
    addMethod(math, "min", "(DD)D", &math_minD);
    addMethod(math, "sqrt", "(D)D", &math_sqrt);
    addMethod(math, "pow", "(DD)D", &math_pow);
    addMethod(math, "round", "(D)J", &math_roundD);
    addMethod(math, "round", "(F)I", &math_roundF);

    // ---- java/lang/Enum (superclasse dos enums do usuário) ----
    // O javac gera <init>(String,I) que repassa ao super; values() usa
    // clone de array (já suportado) e valueOf(String) repassa ao
    // Enum.valueOf(Class,String) estático.
    ClassRuntime *enumCls = makeClass(area, "java/lang/Enum", "java/lang/Object");
    addField(enumCls, "name", "Ljava/lang/String;", false);
    addField(enumCls, "ordinal", "I", false);
    addMethod(enumCls, "<init>", "(Ljava/lang/String;I)V", &enum_init);
    addMethod(enumCls, "ordinal", "()I", &enum_ordinal);
    addMethod(enumCls, "name", "()Ljava/lang/String;", &enum_name);
    addMethod(enumCls, "toString", "()Ljava/lang/String;", &enum_toString);
    addMethod(enumCls, "equals", "(Ljava/lang/Object;)Z", &enum_equals);
    addMethod(enumCls, "hashCode", "()I", &enum_hashCode);
    addMethod(enumCls, "compareTo", "(Ljava/lang/Enum;)I", &enum_compareTo);
    addMethod(enumCls, "valueOf", "(Ljava/lang/Class;Ljava/lang/String;)Ljava/lang/Enum;",
              &enum_valueOf);

    // ---- java/lang/Integer (autoboxing) ----
    ClassRuntime *integer = makeClass(area, "java/lang/Integer", "java/lang/Object");
    addField(integer, "value", "I", false);
    addMethod(integer, "parseInt", "(Ljava/lang/String;)I", &integer_parseInt);
    addMethod(integer, "valueOf", "(I)Ljava/lang/Integer;", &integer_valueOf);
    addMethod(integer, "intValue", "()I", &integer_intValue);
    addMethod(integer, "toString", "()Ljava/lang/String;", &integer_toString);
    addMethod(integer, "toString", "(I)Ljava/lang/String;", &integer_toStringStatic);
    addMethod(integer, "equals", "(Ljava/lang/Object;)Z", &integer_equals);
    addMethod(integer, "hashCode", "()I", &integer_hashCode);
    addMethod(integer, "compareTo", "(Ljava/lang/Integer;)I", &integer_compareTo);

    // ---- java/lang/Long, Double, Float, Short e Byte (autoboxing) ----
    ClassRuntime *longCls = makeClass(area, "java/lang/Long", "java/lang/Object");
    addField(longCls, "value", "J", false);
    addMethod(longCls, "valueOf", "(J)Ljava/lang/Long;", &long_valueOf);
    addMethod(longCls, "longValue", "()J", &long_longValue);
    addMethod(longCls, "toString", "()Ljava/lang/String;", &long_toString);
    addMethod(longCls, "equals", "(Ljava/lang/Object;)Z", &long_equals);

    ClassRuntime *doubleCls = makeClass(area, "java/lang/Double", "java/lang/Object");
    addField(doubleCls, "value", "D", false);
    addMethod(doubleCls, "valueOf", "(D)Ljava/lang/Double;", &double_valueOf);
    addMethod(doubleCls, "doubleValue", "()D", &double_doubleValue);
    addMethod(doubleCls, "toString", "()Ljava/lang/String;", &double_toString);
    addMethod(doubleCls, "equals", "(Ljava/lang/Object;)Z", &double_equals);

    ClassRuntime *floatCls = makeClass(area, "java/lang/Float", "java/lang/Object");
    addField(floatCls, "value", "F", false);
    addMethod(floatCls, "valueOf", "(F)Ljava/lang/Float;", &float_valueOf);
    addMethod(floatCls, "floatValue", "()F", &float_floatValue);
    addMethod(floatCls, "toString", "()Ljava/lang/String;", &float_toString);
    addMethod(floatCls, "equals", "(Ljava/lang/Object;)Z", &float_equals);

    ClassRuntime *shortCls = makeClass(area, "java/lang/Short", "java/lang/Object");
    addField(shortCls, "value", "S", false);
    addMethod(shortCls, "valueOf", "(S)Ljava/lang/Short;", &short_valueOf);
    addMethod(shortCls, "shortValue", "()S", &short_shortValue);
    addMethod(shortCls, "toString", "()Ljava/lang/String;", &short_toString);
    addMethod(shortCls, "equals", "(Ljava/lang/Object;)Z", &short_equals);

    ClassRuntime *byteCls = makeClass(area, "java/lang/Byte", "java/lang/Object");
    addField(byteCls, "value", "B", false);
    addMethod(byteCls, "valueOf", "(B)Ljava/lang/Byte;", &byte_valueOf);
    addMethod(byteCls, "byteValue", "()B", &byte_byteValue);
    addMethod(byteCls, "toString", "()Ljava/lang/String;", &byte_toString);
    addMethod(byteCls, "equals", "(Ljava/lang/Object;)Z", &byte_equals);

    // ---- java/lang/Character ----
    ClassRuntime *character = makeClass(area, "java/lang/Character", "java/lang/Object");
    addField(character, "value", "C", false);
    addMethod(character, "valueOf", "(C)Ljava/lang/Character;", &character_valueOf);
    addMethod(character, "charValue", "()C", &character_charValue);
    addMethod(character, "isDigit", "(C)Z", &character_isDigit);
    addMethod(character, "isLetter", "(C)Z", &character_isLetter);
    addMethod(character, "toUpperCase", "(C)C", &character_toUpperCase);
    addMethod(character, "toString", "()Ljava/lang/String;", &character_toString);

    // ---- java/lang/Boolean (com as constantes TRUE/FALSE) ----
    ClassRuntime *booleanCls = makeClass(area, "java/lang/Boolean", "java/lang/Object");
    const int boolValueSlot = addField(booleanCls, "value", "Z", false);
    addMethod(booleanCls, "valueOf", "(Z)Ljava/lang/Boolean;", &boolean_valueOf);
    addMethod(booleanCls, "booleanValue", "()Z", &boolean_booleanValue);
    addMethod(booleanCls, "equals", "(Ljava/lang/Object;)Z", &boolean_equals);
    addMethod(booleanCls, "toString", "()Ljava/lang/String;", &boolean_toString);
    const int trueSlot = addField(booleanCls, "TRUE", "Ljava/lang/Boolean;", true);
    const int falseSlot = addField(booleanCls, "FALSE", "Ljava/lang/Boolean;", true);
    Object *trueObj = new Object(booleanCls, booleanCls->instanceSlotCount);
    trueObj->fields[static_cast<std::size_t>(boolValueSlot)] = 1;
    Object *falseObj = new Object(booleanCls, booleanCls->instanceSlotCount);
    falseObj->fields[static_cast<std::size_t>(boolValueSlot)] = 0;
    booleanCls->statics[static_cast<std::size_t>(trueSlot)] = toRef(trueObj);
    booleanCls->statics[static_cast<std::size_t>(falseSlot)] = toRef(falseObj);

    // ---- java/util/Objects (null-check do javac p/ classe interna) ----
    ClassRuntime *objects = makeClass(area, "java/util/Objects", "java/lang/Object");
    addMethod(objects, "requireNonNull", "(Ljava/lang/Object;)Ljava/lang/Object;",
              &objects_requireNonNull);
    addMethod(objects, "requireNonNull", "(Ljava/lang/Object;Ljava/lang/String;)Ljava/lang/Object;",
              &objects_requireNonNullMsg);

    // ---- Exceções ----
    ClassRuntime *throwable = makeClass(area, "java/lang/Throwable", "java/lang/Object");
    addField(throwable, "detailMessage", "Ljava/lang/String;", false);
    addMethod(throwable, "<init>", "()V", &ex_init);
    addMethod(throwable, "<init>", "(Ljava/lang/String;)V", &ex_initMsg);
    addMethod(throwable, "getMessage", "()Ljava/lang/String;", &ex_getMessage);
    addMethod(throwable, "toString", "()Ljava/lang/String;", &ex_toString);
    addMethod(throwable, "printStackTrace", "()V", &ex_printStackTrace);

    makeClass(area, "java/lang/Exception", "java/lang/Throwable");
    makeClass(area, "java/lang/RuntimeException", "java/lang/Exception");
    makeClass(area, "java/lang/Error", "java/lang/Throwable");
    makeClass(area, "java/lang/ArithmeticException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/NullPointerException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/ClassCastException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/NegativeArraySizeException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/IllegalArgumentException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/IllegalStateException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/NumberFormatException",
              "java/lang/IllegalArgumentException");
    makeClass(area, "java/lang/IndexOutOfBoundsException", "java/lang/RuntimeException");
    makeClass(area, "java/lang/ArrayIndexOutOfBoundsException",
              "java/lang/IndexOutOfBoundsException");
    makeClass(area, "java/lang/StringIndexOutOfBoundsException",
              "java/lang/IndexOutOfBoundsException");
}

} // namespace Natives
