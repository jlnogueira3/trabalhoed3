/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#ifndef TRABALHOED3_GRAFO_H
#define TRABALHOED3_GRAFO_H

#include <stddef.h>
#include <stdint.h>

#include "arquivos_ordenados.h"

#define GRAFO_MBPS_POR_GBPS 1024

typedef struct grafo grafo;
typedef struct adjacencia_grafo adjacencia_grafo;

// Carrega a rede dos dois binários e exibe cada adjacência em ordem de ID.
void funcionalidade17(const entrada_rede *entrada);

// Devolve o grafo ordenado, inclusive se vazio, ou NULL em caso de falha.
grafo *carregar_grafo(const entrada_rede *entrada);

// Libera os vértices, os nomes copiados e as adjacências de uma rede.
void destruir_grafo(grafo *rede);

// Devolve a quantidade de posições do vetor de vértices, incluindo os isolados.
size_t quantidade_vertices(const grafo *rede);

// Procura o ID e grava sua posição no vetor. Retorna 1 se o vértice existir.
int localizar_vertice(const grafo *rede, int32_t id, size_t *posicao);

// Devolve a cabeça da lista do vértice ou NULL; os nós pertencem ao grafo.
const adjacencia_grafo *primeira_adjacencia(const grafo *rede, size_t vertice);

// Lê o índice do vizinho e seu peso em Gbps e devolve o próximo nó.
// Cada saída pode ser NULL quando a consulta só precisa da outra.
const adjacencia_grafo *ler_adjacencia(const adjacencia_grafo *atual, size_t *destino,
                                      double *peso_gbps);

#endif // TRABALHOED3_GRAFO_H
