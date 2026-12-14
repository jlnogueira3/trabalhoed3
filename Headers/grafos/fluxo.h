// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Fluxo máximo por Edmonds-Karp com residual próprio por consulta
#ifndef TRABALHOED3_FLUXO_H
#define TRABALHOED3_FLUXO_H

#include <stddef.h>
#include <stdint.h>

#include "grafos/grafo.h"

// Pontas são posições válidas no vetor de vértices. Total em Mbps
// Retorna CONSULTA_OK, CONSULTA_AUSENTE ou CONSULTA_ERRO
int fluxo_maximo(const grafo *rede, size_t origem, size_t destino, uint64_t *total);

#endif // TRABALHOED3_FLUXO_H
