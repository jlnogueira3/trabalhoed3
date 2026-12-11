/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 17: monta o grafo da rede e exibe, para cada PoP com enlaces, seus vizinhos.

#include <inttypes.h>
#include <stdio.h>

#include "funcionalidades.h"
#include "grafo.h"
#include "pops.h"

void funcionalidade17(const entrada_rede *entrada) {
    grafo *rede = carregar_grafo(entrada);
    if (rede == NULL) {
        puts(MSG_FALHA_FUNCIONALIDADE);
        return;
    }
    // Uma linha por vértice com adjacências, em ordem de idPoPs; vértices isolados não aparecem
    for (size_t i = 0; i < rede->quantidade; i++) {
        if (rede->vertices[i].primeira == NULL)
            continue;
        imprimir_campos_pops(&rede->vertices[i].pop);
        // Percorre a lista de adjacência, já em ordem crescente de id do vizinho
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima)
            printf(" %" PRId32 " %" PRIu64 " Mbps", rede->vertices[no->destino].pop.idPoPs,
                   peso_em_mbps(no->peso_gbps));
        putchar('\n');
    }
    destruir_grafo(rede);
}
