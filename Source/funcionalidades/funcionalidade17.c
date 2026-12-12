// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 17: monta o grafo da rede e exibe, para cada PoP com enlaces, seus vizinhos

#include <inttypes.h>
#include <stdio.h>

#include "funcionalidades.h"
#include "grafo.h"
#include "pops.h"

// Monta o grafo a partir dos dois arquivos ordenados e exibe uma linha por PoP com enlaces: os
// campos do PoP e, para cada vizinho, idPoPsConectado e velocidade em Mbps
// Em erro, exibe "Falha na execução da funcionalidade."
void funcionalidade17(const entrada_rede *entrada) {
    // Somente leitura: os dois arquivos são abertos aqui, lidos por inteiro para montar o grafo e
    // fechados antes da saída
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    grafo *rede = carregar_grafo(entrada, arquivo_pops, arquivo_conexoes);
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);
    if (rede == NULL) {
        puts(MSG_FALHA_FUNCIONALIDADE);
        return;
    }

    // Uma linha por vértice com adjacências, em ordem de idPoPs; vértices isolados não aparecem
    for (size_t i = 0; i < rede->quantidade; i++) {
        if (rede->vertices[i].primeira == NULL)
            continue;
        imprimir_campos_pops(&rede->vertices[i].pop);
        // Percorre a lista de adjacência, já em ordem crescente de idPoPsConectado
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima)
            printf(" %" PRId32 " %" PRIu64 " Mbps", no->idPoPsConectado,
                   peso_em_mbps(no->peso_gbps));
        putchar('\n');
    }
    destruir_grafo(rede);
}
