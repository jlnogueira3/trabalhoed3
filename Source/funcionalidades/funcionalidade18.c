// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 18: conta os ciclos simples do grafo da rede
// Cada ciclo é contado uma única vez: ele parte do seu vértice de menor posição e é percorrido
// em um único sentido

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "funcionalidades.h"
#include "grafos/ciclos.h"
#include "grafos/grafo.h"

// Monta o grafo a partir dos dois arquivos ordenados e exibe a quantidade de ciclos simples
// Em erro, exibe "Falha na execução da funcionalidade."
void funcionalidade18(const entrada_rede *entrada) {
    // Somente leitura: os dois arquivos são abertos aqui, lidos por inteiro para montar o grafo e
    // fechados antes da contagem
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    // carregar_grafo monta o grafo a partir dos dois arquivos ordenados, está em grafo.c
    grafo *rede = carregar_grafo(entrada, arquivo_pops, arquivo_conexoes);
    // fechar_arquivos_juncao fecha os arquivos de PoPs e de conexões, está em juncao.c
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);
    uint64_t total;
    // contar_ciclos conta os ciclos simples do grafo, está em ciclos.c
    if (rede != NULL && contar_ciclos(rede, &total))
        printf("Quantidade de ciclos: %" PRIu64 "\n", total);
    else
        puts(MSG_FALHA_FUNCIONALIDADE);
    destruir_grafo(rede);
}
