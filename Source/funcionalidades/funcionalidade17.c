// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 17: monta o grafo da rede e exibe, para cada PoP com enlaces, seus vizinhos

#include <stdio.h>

#include "funcionalidades.h"
#include "grafo.h"

// Monta o grafo a partir dos dois arquivos ordenados e exibe uma linha por PoP com enlaces: os
// campos do PoP e, para cada vizinho, idPoPsConectado e velocidade em Mbps
// Em erro, exibe "Falha na execução da funcionalidade."
void funcionalidade17(const entrada_rede *entrada) {
    // Carrega o grafo dos dois arquivos e fecha os arquivos antes de prosseguir.
    grafo *rede = abrir_e_carregar_grafo(entrada);
    if (rede == NULL) {
        puts(MSG_FALHA_FUNCIONALIDADE);
        return;
    }

    imprimir_grafo(rede);
    destruir_grafo(rede);
}
