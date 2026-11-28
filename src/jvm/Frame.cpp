#include "jvm/Frame.hpp"

/*
 * Frame.cpp
 * Frame de execução (implementação).
 *
 * Os helpers de pilha (push/pop de int, float, long, double e ref) são
 * inline no header; este .cpp existe para o alvo jvm_core e documenta
 * a unidade de tradução do frame.
 */

// Os membros do Frame são value types gerenciados pelo std::vector<Frame>
// do Interpreter; não há código adicional aqui.
