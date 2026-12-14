// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 20: menor caminho entre dois PoPs passando obrigatoriamente por um terceiro
// O comprimento é a soma das velocidades dos enlaces; usa Dijkstra duas vezes
// (origem -> parada e parada -> destino)

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "grafos/caminhos.h"
#include "grafos/grafo.h"

// Monta o grafo e responde 'quantidade_consultas' linhas "número origem destino parada" com o
// comprimento do menor caminho que passa pela parada, em Mbps, ou -1 se não houver
// Em erro, exibe "Falha na execução da funcionalidade."
void funcionalidade20(const entrada_rede *entrada, int quantidade_consultas) {
    // O grafo é montado uma vez e usado em todas as consultas
    // Somente leitura: os dois arquivos são abertos aqui, lidos por inteiro para montar o grafo e
    // fechados antes das consultas
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    // carregar_grafo monta o grafo a partir dos dois arquivos ordenados, está em grafo.c
    grafo *rede = carregar_grafo(entrada, arquivo_pops, arquivo_conexoes);
    // fechar_arquivos_juncao fecha os arquivos de PoPs e de conexões, está em juncao.c
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);
    int ok = rede != NULL;

    // Cada iteração lê uma linha "número origem destino parada" e exibe o comprimento do caminho
    for (int i = 0; ok && i < quantidade_consultas; i++) {
        int32_t ids[3];
        // ler_consulta lê uma linha de consulta (número e idPoPs), está em entrada.c
        if (!ler_consulta(ids, 3)) {
            ok = 0;
            break;
        }
        int32_t id_origem = ids[0], id_destino = ids[1], id_parada = ids[2];
        size_t origem, destino, parada;
        distancia_gbps caminho;
        int resultado = CONSULTA_AUSENTE;
        // localizar_vertice acha o vértice do idPoPs por busca binária, está em grafo.c
        // caminho_com_parada calcula o menor caminho passando pela parada (Dijkstra), está em
        // caminhos.c
        if (localizar_vertice(rede, id_origem, &origem) &&
            localizar_vertice(rede, id_destino, &destino) &&
            localizar_vertice(rede, id_parada, &parada))
            resultado = caminho_com_parada(rede, origem, destino, parada, &caminho);
        if (resultado == CONSULTA_ERRO) {
            ok = 0;
            break;
        }
        printf("Comprimento do caminho entre %" PRId32 " e %" PRId32 " parando em %" PRId32 ": ",
               id_origem, id_destino, id_parada);
        // A soma em Gbps é convertida para Mbps só na saída
        // peso_em_mbps converte um peso de Gbps para Mbps, está em grafo.c
        if (resultado == CONSULTA_AUSENTE)
            puts("-1");
        else
            printf("%" PRIu64 " Mbps\n",
                   caminho.inteira * MBPS_POR_GBPS + peso_em_mbps(caminho.fracao));
    }
    if (!ok)
        puts(MSG_FALHA_FUNCIONALIDADE);
    destruir_grafo(rede);
}
