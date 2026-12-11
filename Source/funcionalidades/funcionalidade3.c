/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 3: n buscas sequenciais no conectaPoPs, cada uma com seus critérios.

#include <stdio.h>
#include <stdlib.h>

#include "conexoes.h"
#include "funcionalidades.h"

void funcionalidade3(const char *binario, int n) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Cada iteração é uma busca completa no arquivo
    for (int i = 0; i < n; i++) {
        int quantidade;
        scanf("%d", &quantidade);
        chave_valor *criterios = ler_pares(quantidade);
        if (criterios == NULL) {
            falha_processamento_arquivo(f);
            return;
        }

        // Cada busca recomeça do RRN 0: a busca anterior deixou o cursor no fim do arquivo
        fseek(f, TAM_CABECALHO, SEEK_SET);

        // Leitura sequencial de todos os RRNs, sem fseek entre um registro e outro
        int encontrou = 0;
        for (int rrn = 0; rrn < cabecalho.proxRRN; rrn++) {
            registro_dados dados;
            int resultado = leitura_dados(&dados, f);
            if (resultado == LEITURA_ERRO) {
                free(criterios);
                falha_processamento_arquivo(f);
                return;
            }
            if (resultado == LEITURA_OK && atende_criterios(&dados, criterios, quantidade)) {
                encontrou = 1;
                print_dados(&dados);
            }
        }

        if (!encontrou)
            puts(MSG_INEXISTENTE);
        putchar('\n');
        free(criterios);
    }
    fclose(f);
}
