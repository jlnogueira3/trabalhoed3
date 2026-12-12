// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 19: fluxo máximo entre pares de PoPs (Edmonds-Karp: Ford-Fulkerson com busca em
// largura), com a velocidade dos enlaces como capacidade

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "grafo.h"

// Arco da rede residual. Os dois sentidos de um enlace ficam em posições vizinhas (2k e 2k+1),
// então o arco inverso de i é i ^ 1
typedef struct {
    size_t destino;
    size_t seguinte;      // próximo arco do mesmo vértice, ou SIZE_MAX no fim da lista
    uint64_t capacidade;  // capacidade restante, em Mbps
} arco_residual;

// Rede residual do Edmonds-Karp e vetores de trabalho da busca em largura
typedef struct {
    size_t quantidade;     // quantidade de vértices (a mesma do grafo)
    size_t *cabecas;       // primeiro arco de cada vértice
    arco_residual *arcos;
    size_t *pais;          // arco pelo qual a busca em largura chegou a cada vértice
    size_t *fila;
} rede_residual;

// Libera os vetores da rede residual. Aceita vetores ainda não alocados (NULL)
static void liberar_residual(rede_residual *residual) {
    free(residual->fila);
    free(residual->pais);
    free(residual->arcos);
    free(residual->cabecas);
}

// Monta a rede residual com as capacidades originais. Como o enlace não tem sentido, os dois
// arcos começam com a mesma capacidade. Retorna 0 se faltar memória
static int montar_residual(const grafo *rede, rede_residual *residual) {
    size_t quantidade = rede->quantidade, total = 0;
    residual->quantidade = quantidade;

    // Conta os enlaces pela ponta de menor posição; laços não transportam fluxo
    for (size_t i = 0; i < quantidade; i++) {
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima) {
            if (i < no->destino)
                total += 2;
        }
    }
    residual->cabecas = malloc(quantidade * sizeof(*residual->cabecas));
    residual->pais = malloc(quantidade * sizeof(*residual->pais));
    residual->fila = malloc(quantidade * sizeof(*residual->fila));
    residual->arcos = total == 0 ? NULL : malloc(total * sizeof(*residual->arcos));
    if (residual->cabecas == NULL || residual->pais == NULL || residual->fila == NULL ||
        (total > 0 && residual->arcos == NULL))
        return 0;

    // Todas as listas de arcos começam vazias
    for (size_t i = 0; i < quantidade; i++)
        residual->cabecas[i] = SIZE_MAX;
    // A ponta de menor posição cria o par de arcos (ida e volta) de cada enlace
    size_t proximo = 0;
    for (size_t i = 0; i < quantidade; i++) {
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima) {
            size_t vizinho = no->destino;
            if (i >= vizinho)
                continue;
            uint64_t capacidade = peso_em_mbps(no->peso_gbps);
            residual->arcos[proximo] = (arco_residual){vizinho, residual->cabecas[i], capacidade};
            residual->cabecas[i] = proximo++;
            residual->arcos[proximo] = (arco_residual){i, residual->cabecas[vizinho], capacidade};
            residual->cabecas[vizinho] = proximo++;
        }
    }
    return 1;
}

// Busca em largura da origem ao destino, guardando em 'pais' o arco de chegada de cada vértice
// Com exigir_capacidade, só usa arcos com capacidade restante (caminho aumentante)
// Retorna 1 se alcançou o destino e 0 caso contrário
static int buscar_caminho(rede_residual *residual, size_t origem, size_t destino,
                          int exigir_capacidade) {
    // SIZE_MAX marca os vértices que ainda não foram alcançados
    for (size_t i = 0; i < residual->quantidade; i++)
        residual->pais[i] = SIZE_MAX;
    size_t inicio = 0, fim = 0;
    residual->fila[fim++] = origem;
    // Expande os vértices em camadas até alcançar o destino ou esgotar os alcançáveis
    while (inicio < fim) {
        size_t atual = residual->fila[inicio++];
        for (size_t i = residual->cabecas[atual]; i != SIZE_MAX; i = residual->arcos[i].seguinte) {
            const arco_residual *arco = &residual->arcos[i];
            if ((exigir_capacidade && arco->capacidade == 0) || arco->destino == origem ||
                residual->pais[arco->destino] != SIZE_MAX)
                continue;
            residual->pais[arco->destino] = i;
            if (arco->destino == destino)
                return 1;
            residual->fila[fim++] = arco->destino;
        }
    }
    return 0;
}

// Calcula em *total o fluxo máximo entre duas pontas, em Mbps
// Retorna CONSULTA_OK, CONSULTA_AUSENTE (sem caminho, ou origem igual ao destino) ou CONSULTA_ERRO
static int fluxo_maximo(const grafo *rede, size_t origem, size_t destino, uint64_t *total) {
    if (origem == destino)
        return CONSULTA_AUSENTE;
    rede_residual residual = {0, NULL, NULL, NULL, NULL};
    if (!montar_residual(rede, &residual)) {
        liberar_residual(&residual);
        return CONSULTA_ERRO;
    }
    *total = 0;
    // Enquanto houver caminho aumentante, envia por ele o máximo possível (o gargalo)
    while (buscar_caminho(&residual, origem, destino, 1)) {
        uint64_t aumento = UINT64_MAX;
        // Volta do destino à origem pelos pais para achar o gargalo do caminho
        for (size_t atual = destino; atual != origem;) {
            size_t arco = residual.pais[atual];
            if (residual.arcos[arco].capacidade < aumento)
                aumento = residual.arcos[arco].capacidade;
            atual = residual.arcos[arco ^ 1].destino;
        }
        // Atualiza o caminho: a ida perde capacidade e a volta ganha (permite desfazer o fluxo)
        for (size_t atual = destino; atual != origem;) {
            size_t arco = residual.pais[atual];
            residual.arcos[arco].capacidade -= aumento;
            residual.arcos[arco ^ 1].capacidade += aumento;
            atual = residual.arcos[arco ^ 1].destino;
        }
        *total += aumento;
    }
    // Fluxo zero só é resposta válida se existir caminho (com enlaces de capacidade zero)
    int resultado = CONSULTA_OK;
    if (*total == 0 && !buscar_caminho(&residual, origem, destino, 0))
        resultado = CONSULTA_AUSENTE;
    liberar_residual(&residual);
    return resultado;
}

// Monta o grafo e responde 'quantidade_consultas' linhas "número origem destino" com o fluxo
// máximo do par em Mbps, ou -1 se não houver caminho. Em erro, exibe "Falha na execução da
// funcionalidade."
void funcionalidade19(const entrada_rede *entrada, int quantidade_consultas) {
    // O grafo é montado uma vez e usado em todas as consultas
    // Somente leitura: os dois arquivos são abertos aqui, lidos por inteiro para montar o grafo e
    // fechados antes das consultas
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    grafo *rede = carregar_grafo(entrada, arquivo_pops, arquivo_conexoes);
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);
    int ok = rede != NULL;

    // Cada iteração lê uma linha "número origem destino" e exibe o fluxo máximo do par
    for (int i = 0; ok && i < quantidade_consultas; i++) {
        int32_t ids[2];
        if (!ler_consulta(ids, 2)) {
            ok = 0;
            break;
        }
        int32_t id_origem = ids[0], id_destino = ids[1];
        size_t origem, destino;
        uint64_t total = 0;
        int resultado = CONSULTA_AUSENTE;
        if (localizar_vertice(rede, id_origem, &origem) &&
            localizar_vertice(rede, id_destino, &destino))
            resultado = fluxo_maximo(rede, origem, destino, &total);
        if (resultado == CONSULTA_ERRO) {
            ok = 0;
            break;
        }
        printf("Fluxo máximo entre %" PRId32 " e %" PRId32 ": ", id_origem, id_destino);
        if (resultado == CONSULTA_AUSENTE)
            puts("-1");
        else
            printf("%" PRIu64 " Mbps\n", total);
    }
    if (!ok)
        puts(MSG_FALHA_FUNCIONALIDADE);
    destruir_grafo(rede);
}
