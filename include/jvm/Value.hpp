#pragma once

#include "bytecode_viewer/Common.hpp"

#include <cstdint>
#include <string>

/*
 * Value.hpp
 * Slots de 32 bits, referências Java e conversões de bits.
 *
 * A JVM do projeto usa slots de 32 bits (uint32_t) tanto para as variáveis
 * locais quanto para a pilha de operandos. Valores de categoria 2 (long e
 * double) ocupam dois slots; a convenção adotada é que o slot de índice
 * menor guarda a parte ALTA (hi) e o seguinte a parte BAIXA (lo).
 *
 * Referências Java são índices (Ref) numa tabela global de objetos; o índice
 * 0 é reservado para null. Isso mantém a referência em um único slot de 32
 * bits independentemente da arquitetura (32 ou 64 bits).
 */

/** Unidade da pilha de operandos e das variáveis locais (32 bits). */
typedef u4 Slot;

/** Referência Java: índice na tabela global de objetos; 0 == null. */
typedef u4 Ref;

/** Objeto alocado na "heap" sintética da JVM (objeto, array, String etc.). */
struct HeapObj;

/**
 * @brief  Converte um float nos bits do slot de 32 bits.
 *
 * @details A conversão é feita com memcpy (nunca por cast de ponteiro),
 *          para evitar comportamento indefinido e respeitar o estrito
 *          aliased typing do C++.
 *
 * @param[in] f  Valor float a ser empilhado.
 * @return     Os 32 bits do float reinterpretados como Slot.
 */
Slot floatToSlot(float f);

/**
 * @brief  Converte os bits de um slot de volta para float.
 *
 * @param[in] s  Slot contendo os bits de um float.
 * @return     O valor float representado pelos bits do slot.
 */
float slotToFloat(Slot s);

/**
 * @brief  Divide um long em dois slots (hi e lo).
 *
 * @details O slot de índice menor guarda a parte ALTA (bits 63..32) e o
 *          seguinte a parte BAIXA (bits 31..0).
 *
 * @param[in]  v   Valor long de 64 bits.
 * @param[out] hi  Recebe os 32 bits altos.
 * @param[out] lo  Recebe os 32 bits baixos.
 */
void longToSlots(int64_t v, Slot &hi, Slot &lo);

/**
 * @brief  Monta um long a partir de dois slots.
 *
 * @param[in] hi  Slot com os 32 bits altos.
 * @param[in] lo  Slot com os 32 bits baixos.
 * @return     O valor long reconstruído.
 */
int64_t slotsToLong(Slot hi, Slot lo);

/**
 * @brief  Divide um double em dois slots (hi e lo).
 *
 * @details Os bits do double (IEEE 754, 64 bits) são divididos da mesma
 *          forma que os de um long: hi = bits 63..32, lo = bits 31..0.
 *
 * @param[in]  d   Valor double a ser empilhado.
 * @param[out] hi  Recebe os 32 bits altos.
 * @param[out] lo  Recebe os 32 bits baixos.
 */
void doubleToSlots(double d, Slot &hi, Slot &lo);

/**
 * @brief  Monta um double a partir de dois slots.
 *
 * @param[in] hi  Slot com os 32 bits altos.
 * @param[in] lo  Slot com os 32 bits baixos.
 * @return     O valor double reconstruído.
 */
double slotsToDouble(Slot hi, Slot lo);

/**
 * @brief  Registra um objeto na tabela global e devolve a referência.
 *
 * @details A tabela é um vetor de ponteiros que nunca é compactado nem
 *          liberado durante a execução (não há GC, conforme a diretriz do
 *          professor). Se o ponteiro já foi registrado, devolve o mesmo
 *          índice. Ponteiro nulo devolve a referência 0 (null).
 *
 * @param[in] p  Objeto alocado (HeapObj*).
 * @return     Ref (índice na tabela) que cabe em um slot de 32 bits.
 */
Ref toRef(HeapObj *p);

/**
 * @brief  Recupera o objeto apontado por uma referência.
 *
 * @param[in] r  Referência Java (0 == null).
 * @return     O ponteiro registrado, ou nullptr para r == 0.
 */
HeapObj *fromRef(Ref r);

/**
 * @brief  Conta quantos slots um descritor de método usa para argumentos.
 *
 * @details Percorre a seção de argumentos do descritor "(...)R": tipos
 *          long (J) e double (D) ocupam 2 slots; os demais (int, float,
 *          ref, array) ocupam 1. Não conta o `this` de métodos de
 *          instância, que é acrescentado pelo interpretador.
 *
 * @param[in] desc  Descritor no formato JVM, ex. "(IJLjava/lang/String;)V".
 * @return     Número de slots ocupados pelos argumentos.
 */
int argSlots(const std::string &desc);

/**
 * @brief  Conta quantos slots o valor de retorno de um descritor ocupa.
 *
 * @param[in] desc  Descritor no formato JVM.
 * @return     0 para void, 1 para categoria 1, 2 para long/double.
 */
int returnSlots(const std::string &desc);

/**
 * @brief  Extrai o caractere de tipo do retorno de um descritor.
 *
 * @param[in] desc  Descritor no formato JVM.
 * @return     'V', 'I', 'J', 'F', 'D', 'L' ou '['.
 */
char returnTypeChar(const std::string &desc);
