// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 18: conta os ciclos simples do grafo da rede
// Cada ciclo é contado uma única vez: ele parte do seu vértice de menor posição e é percorrido
// em um único sentido

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "funcionalidades.h"
#include "grafo.h"

// Marcas de cada vértice durante a contagem
typedef struct {
    size_t grau;     // vizinhos distintos que ainda podem estar em um ciclo
    int no_caminho;  // o vértice está no caminho atual da busca em profundidade
    int na_fila;     // o vértice já entrou na fila da busca em largura de existe_fecho
} marca_ciclo;

// Um nível da pilha da busca em profundidade: o vértice e o próximo vizinho a visitar
typedef struct {
    size_t vertice;
    const adjacencia_grafo *seguinte;
} passo_ciclo;

// Busca em largura que verifica se, a partir de 'candidato', ainda dá para voltar à origem sem
// passar pelos vértices do caminho atual. Evita aprofundar caminhos que não fecham ciclo
// O retorno precisa chegar por um vértice maior que 'primeiro', para fixar um único sentido
static int existe_fecho(const grafo *rede, size_t origem, size_t primeiro, size_t candidato,
                        marca_ciclo *marcas, size_t *fila) {
    size_t inicio = 0, fim = 0;
    int encontrou = 0;
    fila[fim++] = candidato;
    marcas[candidato].na_fila = 1;

    // Visita os vértices em camadas até achar um retorno à origem
    while (inicio < fim && !encontrou) {
        size_t atual = fila[inicio++];
        // Examina cada vizinho do vértice atual
        for (const adjacencia_grafo *no = rede->vertices[atual].primeira; no; no = no->proxima) {
            size_t vizinho = no->destino;
            if (vizinho == origem && atual > primeiro) {
                encontrou = 1;
                break;
            }
            if (vizinho > origem && marcas[vizinho].grau >= 2 && !marcas[vizinho].no_caminho &&
                !marcas[vizinho].na_fila) {
                marcas[vizinho].na_fila = 1;
                fila[fim++] = vizinho;
            }
        }
    }

    // Limpa a marca só dos vértices visitados nesta busca
    for (size_t i = 0; i < fim; i++)
        marcas[fila[i]].na_fila = 0;
    return encontrou;
}

// Conta os laços (enlace de um vértice com ele mesmo), que já são ciclos, e calcula o grau dos
// demais vértices. Depois retira as folhas em sequência: nenhum ciclo passa por elas
static void preparar_ciclos(const grafo *rede, marca_ciclo *marcas, size_t *fila,
                            uint64_t *total) {
    size_t fim = 0;

    // Grau de cada vértice, sem contar laços
    for (size_t i = 0; i < rede->quantidade; i++) {
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima) {
            if (no->destino == i)
                (*total)++;
            else
                marcas[i].grau++;
        }
        if (marcas[i].grau == 1)
            fila[fim++] = i;
    }

    // Retirar uma folha diminui o grau do vizinho, que pode virar uma nova folha
    for (size_t inicio = 0; inicio < fim; inicio++) {
        for (const adjacencia_grafo *no = rede->vertices[fila[inicio]].primeira; no;
             no = no->proxima) {
            size_t vizinho = no->destino;
            if (marcas[vizinho].grau >= 2 && --marcas[vizinho].grau == 1)
                fila[fim++] = vizinho;
        }
    }
}

// Busca em profundidade a partir de cada vértice, com pilha explícita guardando o caminho atual
// Retorna 0 se faltar memória
static int contar_ciclos(const grafo *rede, uint64_t *total) {
    size_t quantidade = rede->quantidade;
    *total = 0;
    if (quantidade == 0)
        return 1;
    marca_ciclo *marcas = calloc(quantidade, sizeof(*marcas));
    passo_ciclo *pilha = calloc(quantidade, sizeof(*pilha));
    size_t *fila = calloc(quantidade, sizeof(*fila));
    int ok = marcas != NULL && pilha != NULL && fila != NULL;
    if (ok)
        preparar_ciclos(rede, marcas, fila, total);

    // Cada origem só inicia os ciclos em que ela é o vértice de menor posição
    for (size_t origem = 0; ok && origem < quantidade; origem++) {
        if (marcas[origem].grau < 2)
            continue;
        size_t profundidade = 1;
        pilha[0].vertice = origem;
        pilha[0].seguinte = rede->vertices[origem].primeira;
        marcas[origem].no_caminho = 1;

        // Cada iteração avança um vizinho do topo da pilha; sem vizinhos, o topo é desempilhado
        while (profundidade > 0) {
            passo_ciclo *passo = &pilha[profundidade - 1];
            if (passo->seguinte == NULL) {
                marcas[passo->vertice].no_caminho = 0;
                profundidade--;
                continue;
            }
            size_t vizinho = passo->seguinte->destino;
            passo->seguinte = passo->seguinte->proxima;

            // Voltou à origem com pelo menos 3 vértices, no sentido escolhido: um ciclo novo
            if (vizinho == origem && profundidade >= 3 && passo->vertice > pilha[1].vertice)
                (*total)++;
            // Podas: um vizinho de posição menor que a origem já foi origem antes (os ciclos dele
            // já foram contados), um vértice de grau menor que 2 não fecha ciclo e um vértice
            // do caminho atual não pode se repetir
            if (vizinho <= origem || marcas[vizinho].grau < 2 || marcas[vizinho].no_caminho)
                continue;
            size_t primeiro = profundidade == 1 ? vizinho : pilha[1].vertice;
            if (!existe_fecho(rede, origem, primeiro, vizinho, marcas, fila))
                continue;

            // Empilha o vizinho e continua o caminho por ele
            pilha[profundidade].vertice = vizinho;
            pilha[profundidade].seguinte = rede->vertices[vizinho].primeira;
            marcas[vizinho].no_caminho = 1;
            profundidade++;
        }
    }

    free(fila);
    free(pilha);
    free(marcas);
    return ok;
}

// Monta o grafo a partir dos dois arquivos ordenados e exibe a quantidade de ciclos simples
// Em erro, exibe "Falha na execução da funcionalidade."
void funcionalidade18(const entrada_rede *entrada) {
    // Somente leitura: os dois arquivos são abertos aqui, lidos por inteiro para montar o grafo e
    // fechados antes da contagem
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    grafo *rede = carregar_grafo(entrada, arquivo_pops, arquivo_conexoes);
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);
    uint64_t total;
    if (rede != NULL && contar_ciclos(rede, &total))
        printf("Quantidade de ciclos: %" PRIu64 "\n", total);
    else
        puts(MSG_FALHA_FUNCIONALIDADE);
    destruir_grafo(rede);
}
