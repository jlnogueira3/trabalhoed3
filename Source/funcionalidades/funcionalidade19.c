// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 19: fluxo máximo entre pares de PoPs (Edmonds-Karp: Ford-Fulkerson com busca em
// largura), com a velocidade dos enlaces como capacidade

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "grafos/fluxo.h"
#include "grafos/grafo.h"

// Monta o grafo e responde 'quantidade_consultas' linhas "número origem destino" com o fluxo
// máximo do par em Mbps, ou -1 se não houver caminho. Em erro, exibe "Falha na execução da
// funcionalidade."
void funcionalidade19(const entrada_rede *entrada, int quantidade_consultas) {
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

    // Cada iteração lê uma linha "número origem destino" e exibe o fluxo máximo do par
    for (int i = 0; ok && i < quantidade_consultas; i++) {
        int32_t ids[2];
        // ler_consulta lê uma linha de consulta (número e idPoPs), está em entrada.c
        if (!ler_consulta(ids, 2)) {
            ok = 0;
            break;
        }
        int32_t id_origem = ids[0], id_destino = ids[1];
        size_t origem, destino;
        uint64_t total = 0;
        int resultado = CONSULTA_AUSENTE;
        // localizar_vertice acha o vértice do idPoPs por busca binária, está em grafo.c
        // fluxo_maximo calcula o fluxo máximo entre dois vértices (Edmonds-Karp), está em fluxo.c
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
