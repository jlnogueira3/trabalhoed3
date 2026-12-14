// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Contagem de ciclos simples no grafo da rede
#ifndef TRABALHOED3_CICLOS_H
#define TRABALHOED3_CICLOS_H

#include <stdint.h>

#include "grafos/grafo.h"

// Conta cada ciclo uma vez, incluindo laços; retorna 0 em falta de memória
int contar_ciclos(const grafo *rede, uint64_t *total);

#endif // TRABALHOED3_CICLOS_H
