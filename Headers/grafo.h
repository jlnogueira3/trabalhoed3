// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Grafo da rede (trabalho 3): não direcionado, ponderado, com listas encadeadas de adjacência,
// montado a partir da junção dos arquivos ordenados. Usado pelas funcionalidades 17 a 20
#ifndef TRABALHOED3_GRAFO_H
#define TRABALHOED3_GRAFO_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "juncao.h"
#include "pops.h"

// 1 Gbps = 1024 Mbps, como na especificação
#define MBPS_POR_GBPS 1024

// Resultado de uma consulta das funcionalidades 19 e 20
#define CONSULTA_ERRO 0      // falta de memória
#define CONSULTA_AUSENTE 1   // não há caminho entre os PoPs (ou algum PoP não existe)
#define CONSULTA_OK 2

// Aresta: um elemento da lista linear de um vértice
typedef struct adjacencia_grafo {
    int32_t idPoPsConectado;           // idPoPs do vizinho, como pede a especificação
    double peso_gbps;                  // velocidade do enlace em Gbps
    size_t destino;                    // posição do vizinho no vetor de vértices, usada pelos
                                       // algoritmos de 18 a 20 para não refazer a busca binária
    struct adjacencia_grafo *proxima;  // próximo vizinho, em ordem crescente de idPoPsConectado
} adjacencia_grafo;

// Vértice: um elemento do vetor, com os campos do PoP e o início da sua lista de adjacência
typedef struct vertice_grafo {
    dados_pops pop;               // idPoPs, nomePoPs, nomePais e siglaPais (nomes próprios)
    adjacencia_grafo *primeira;   // primeiro vizinho, ou NULL se o PoP não tem enlaces
} vertice_grafo;

// Grafo inteiro
typedef struct grafo {
    vertice_grafo *vertices;   // em ordem crescente de idPoPs, inclusive os PoPs isolados
    size_t quantidade;         // quantidade de vértices
    adjacencia_grafo *nos;     // um único bloco com os nós de todas as listas
} grafo;

// Monta o grafo a partir dos dois arquivos ordenados, que devem ter acabado de ser abertos com rb
// pela funcionalidade (ou ser NULL, o que é erro). Não fecha os arquivos. Retorna NULL em erro
grafo *carregar_grafo(const entrada_rede *entrada, FILE *arquivo_pops, FILE *arquivo_conexoes);

// Abre os dois arquivos em rb, monta o grafo e fecha ambos. Retorna NULL em erro.
grafo *abrir_e_carregar_grafo(const entrada_rede *entrada);

// Exibe a lista de adjacência em Mbps, omitindo os vértices isolados.
void imprimir_grafo(const grafo *rede);

// Libera os vértices, os nomes e as adjacências. Aceita NULL
void destruir_grafo(grafo *rede);

// Busca binária do idPoPs no vetor de vértices. Retorna 1 e a posição se o vértice existir
int localizar_vertice(const grafo *rede, int32_t id, size_t *posicao);

// Converte um peso em Gbps para Mbps. Os pesos são múltiplos de 1/1024, então a conversão é exata
uint64_t peso_em_mbps(double peso_gbps);

#endif // TRABALHOED3_GRAFO_H
