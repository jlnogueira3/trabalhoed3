/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Grafo da rede (trabalho 3): lista de adjacência montada a partir da junção dos arquivos.
#ifndef TRABALHOED3_GRAFO_H
#define TRABALHOED3_GRAFO_H

#include <stddef.h>
#include <stdint.h>

#include "juncao.h"
#include "pops.h"

#define MBPS_POR_GBPS 1024

typedef struct adjacencia_grafo {
    size_t destino;                    // posição do vizinho no vetor de vértices
    double peso_gbps;                  // velocidade do enlace em Gbps
    struct adjacencia_grafo *proxima;  // próximo vizinho, em ordem crescente de idPoPs
} adjacencia_grafo;

typedef struct vertice_grafo {
    dados_pops pop;
    adjacencia_grafo *primeira;
} vertice_grafo;

typedef struct grafo {
    vertice_grafo *vertices;   // em ordem crescente de idPoPs, inclusive os isolados
    size_t quantidade;
    adjacencia_grafo *nos;     // um único bloco com os nós de todas as listas
} grafo;

// Monta o grafo a partir dos dois arquivos. Retorna NULL em erro.
grafo *carregar_grafo(const entrada_rede *entrada);

// Libera os vértices, os nomes e as adjacências.
void destruir_grafo(grafo *rede);

// Busca binária do idPoPs no vetor de vértices. Retorna 1 e a posição se o vértice existir.
int localizar_vertice(const grafo *rede, int32_t id, size_t *posicao);

// Converte um peso em Gbps para Mbps. Os pesos são múltiplos de 1/1024, então a conversão é exata.
uint64_t peso_em_mbps(double peso_gbps);

#endif // TRABALHOED3_GRAFO_H
