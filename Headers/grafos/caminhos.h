// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Menor caminho ponderado passando por uma parada obrigatória
#ifndef TRABALHOED3_CAMINHOS_H
#define TRABALHOED3_CAMINHOS_H

#include <stddef.h>
#include <stdint.h>

#include "grafos/grafo.h"

// Distância em Gbps com a parte inteira separada da fração. A fração é sempre múltipla de 1/1024;
// guardá-la à parte evita perder 1 Mbps quando a parte inteira fica muito grande para um double
typedef struct {
    uint64_t inteira;
    double fracao;
} distancia_gbps;

// Pontas e parada são posições válidas no vetor de vértices
// Retorna CONSULTA_OK, CONSULTA_AUSENTE ou CONSULTA_ERRO; aceita repetir PoPs no percurso
int caminho_com_parada(const grafo *rede, size_t origem, size_t destino, size_t parada,
                       distancia_gbps *total);

#endif // TRABALHOED3_CAMINHOS_H
