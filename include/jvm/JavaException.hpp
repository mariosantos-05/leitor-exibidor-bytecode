#pragma once

#include "jvm/Value.hpp"

/*
 * JavaException.hpp
 * Exceção C++ usada para propagar exceções Java pelo interpretador.
 *
 * Quando uma exceção Java é lançada (athrow ou gerada pela própria JVM,
 * como ArithmeticException), o interpretador cria o objeto de exceção na
 * tabela de objetos e lança esta struct em C++. O laço principal captura,
 * procura um handler na exception_table dos frames (subindo a pilha) e,
 * se não encontrar, imprime o rastro padrão em stderr e termina com código 1.
 */

/**
 * @brief  Transporta a referência do objeto de exceção Java pelo código C++.
 *
 * @details O campo `ex` é a Ref do objeto Throwable alocado na tabela
 *          global de objetos. Nunca é 0: athrow com null vira
 *          NullPointerException antes de lançar.
 */
struct JavaException {
    Ref ex; ///< Referência ao objeto de exceção Java (Throwable).

    /**
     * @brief  Constrói a exceção C++ a partir da referência Java.
     * @param[in] exRef  Referência ao objeto de exceção Java lançado.
     */
    explicit JavaException(Ref exRef)
        : ex(exRef) {}
};
