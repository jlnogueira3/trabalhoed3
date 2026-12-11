/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "grafo.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "juncao.h"
#include "pops.h"

// Enlace lido do conectaPoPs, guardado pelas duas pontas em ordem (menor id, maior id).
// O registro A->B e o registro B->A descrevem o mesmo enlace.
typedef struct enlace {
    int32_t menor_id;
    int32_t maior_id;
    double peso_gbps;
} enlace;

// Estado usado só durante a montagem do grafo.
typedef struct construcao_grafo {
    grafo *rede;
    size_t capacidade_vertices;
    enlace *enlaces;
    size_t quantidade_enlaces;
    size_t capacidade_enlaces;
} construcao_grafo;

// Garante espaço para 'necessario' elementos, dobrando a capacidade. Retorna NULL se faltar
// memória; nesse caso o vetor antigo continua válido.
static void *reservar_vetor(void *vetor, size_t *capacidade, size_t necessario, size_t tamanho) {
    if (necessario <= *capacidade)
        return vetor;
    size_t nova = *capacidade == 0 ? 16 : *capacidade * 2;
    if (nova < necessario)
        nova = necessario;
    void *novo = realloc(vetor, nova * tamanho);
    if (novo != NULL)
        *capacidade = nova;
    return novo;
}

// Copia uma string para memória própria do grafo.
static char *copiar_nome(const char *nome) {
    char *copia = malloc(strlen(nome) + 1);
    if (copia != NULL)
        strcpy(copia, nome);
    return copia;
}

// Chamada pela junção para cada PoP: guarda o vértice e os enlaces das suas conexões.
static int guardar_grupo(const dados_pops *pop, const registro_dados *conexoes, size_t quantidade,
                         void *contexto) {
    construcao_grafo *construcao = contexto;
    grafo *rede = construcao->rede;
    // A junção entrega os PoPs em ordem crescente de id; um id repetido é erro
    if (rede->quantidade > 0 && pop->idPoPs <= rede->vertices[rede->quantidade - 1].pop.idPoPs)
        return 0;

    vertice_grafo *vertices = reservar_vetor(rede->vertices, &construcao->capacidade_vertices,
                                             rede->quantidade + 1, sizeof(*vertices));
    if (vertices == NULL)
        return 0;
    rede->vertices = vertices;
    vertice_grafo *vertice = &vertices[rede->quantidade++];
    vertice->primeira = NULL;
    vertice->pop = *pop;
    vertice->pop.nomePoPs = copiar_nome(pop->nomePoPs);
    vertice->pop.nomePais = copiar_nome(pop->nomePais);
    if (vertice->pop.nomePoPs == NULL || vertice->pop.nomePais == NULL)
        return 0;

    enlace *enlaces = reservar_vetor(construcao->enlaces, &construcao->capacidade_enlaces,
                                     construcao->quantidade_enlaces + quantidade, sizeof(*enlaces));
    if (enlaces == NULL)
        return quantidade == 0;
    construcao->enlaces = enlaces;

    // Cada conexão com velocidade e unidade válidas vira um enlace, com o peso em Gbps
    for (size_t i = 0; i < quantidade; i++) {
        const registro_dados *conexao = &conexoes[i];
        if (conexao->velocidade < 0 ||
            (conexao->unidadeMedida != 'M' && conexao->unidadeMedida != 'G'))
            continue;
        int32_t destino = conexao->idPoPsConectado;
        enlace *atual = &enlaces[construcao->quantidade_enlaces++];
        atual->menor_id = pop->idPoPs < destino ? pop->idPoPs : destino;
        atual->maior_id = pop->idPoPs < destino ? destino : pop->idPoPs;
        atual->peso_gbps = conexao->velocidade;
        if (conexao->unidadeMedida == 'M')
            atual->peso_gbps /= MBPS_POR_GBPS;
    }
    return 1;
}

// Ordena os enlaces pelo menor id e depois pelo maior id.
static int comparar_enlaces(const void *a, const void *b) {
    const enlace *primeiro = a, *segundo = b;
    if (primeiro->menor_id != segundo->menor_id)
        return primeiro->menor_id < segundo->menor_id ? -1 : 1;
    return (primeiro->maior_id > segundo->maior_id) - (primeiro->maior_id < segundo->maior_id);
}

// Busca binária no vetor de vértices, que está em ordem crescente de idPoPs.
int localizar_vertice(const grafo *rede, int32_t id, size_t *posicao) {
    size_t inicio = 0, fim = rede->quantidade;
    // O intervalo [inicio, fim) é o que ainda pode conter o id
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        int32_t id_meio = rede->vertices[meio].pop.idPoPs;
        if (id_meio == id) {
            *posicao = meio;
            return 1;
        }
        if (id_meio < id)
            inicio = meio + 1;
        else
            fim = meio;
    }
    return 0;
}

// Coloca o nó no início da lista de adjacência do vértice de origem.
static void ligar_vizinho(grafo *rede, size_t origem, size_t destino, double peso_gbps,
                          adjacencia_grafo *no) {
    no->destino = destino;
    no->peso_gbps = peso_gbps;
    no->proxima = rede->vertices[origem].primeira;
    rede->vertices[origem].primeira = no;
}

// Monta as listas de adjacência depois que todos os vértices foram lidos.
static int montar_adjacencias(construcao_grafo *construcao) {
    grafo *rede = construcao->rede;
    size_t quantidade = construcao->quantidade_enlaces;
    if (quantidade == 0)
        return 1;
    // Cada enlace gera até dois nós (um em cada ponta)
    rede->nos = malloc(2 * quantidade * sizeof(*rede->nos));
    if (rede->nos == NULL)
        return 0;
    qsort(construcao->enlaces, quantidade, sizeof(enlace), comparar_enlaces);

    size_t usados = 0;
    // Percorre os enlaces do maior para o menor: como cada nó entra no início da lista,
    // as listas terminam em ordem crescente de id do vizinho
    for (size_t i = quantidade; i > 0; i--) {
        const enlace *atual = &construcao->enlaces[i - 1];
        size_t origem, destino;
        // Enlace para um PoP que não está no arquivo de PoPs é ignorado
        if (!localizar_vertice(rede, atual->menor_id, &origem) ||
            !localizar_vertice(rede, atual->maior_id, &destino))
            continue;

        // A->B e B->A ficam vizinhos após a ordenação: são o mesmo enlace, com o mesmo peso
        if (i < quantidade && comparar_enlaces(atual, &construcao->enlaces[i]) == 0) {
            if (atual->peso_gbps != construcao->enlaces[i].peso_gbps)
                return 0;
            continue;
        }
        ligar_vizinho(rede, origem, destino, atual->peso_gbps, &rede->nos[usados++]);
        if (origem != destino)
            ligar_vizinho(rede, destino, origem, atual->peso_gbps, &rede->nos[usados++]);
    }
    return 1;
}

grafo *carregar_grafo(const entrada_rede *entrada) {
    grafo *rede = calloc(1, sizeof(*rede));
    if (rede == NULL)
        return NULL;
    construcao_grafo construcao = {.rede = rede};
    // A junção inclui os PoPs isolados, para que todos os vértices existam
    int ok = percorrer_juncao(entrada, 1, guardar_grupo, &construcao) &&
             montar_adjacencias(&construcao);
    free(construcao.enlaces);
    if (!ok) {
        destruir_grafo(rede);
        return NULL;
    }
    return rede;
}

void destruir_grafo(grafo *rede) {
    if (rede == NULL)
        return;
    // Cada vértice tem suas próprias cópias dos nomes
    for (size_t i = 0; i < rede->quantidade; i++)
        destroi_dados_pops(&rede->vertices[i].pop);
    free(rede->nos);
    free(rede->vertices);
    free(rede);
}

uint64_t peso_em_mbps(double peso_gbps) {
    return (uint64_t)(peso_gbps * MBPS_POR_GBPS);
}
