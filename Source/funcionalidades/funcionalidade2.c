/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 2: exibe todos os registros ativos do conectaPoPs.

#include <stdio.h>

#include "conexoes.h"
#include "funcionalidades.h"

void funcionalidade2(const char *binario) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Leitura sequencial de todos os RRNs: leitura_cabecalho deixou o cursor no RRN 0 e cada
    // leitura deixa o cursor no registro seguinte
    int encontrou = 0;
    for (int rrn = 0; rrn < cabecalho.proxRRN; rrn++) {
        registro_dados dados;
        int resultado = leitura_dados(&dados, f);
        if (resultado == LEITURA_ERRO) {
            falha_processamento_arquivo(f);
            return;
        }
        // Registro removido: leitura_dados já pulou seus bytes
        if (resultado == LEITURA_REMOVIDO)
            continue;
        encontrou = 1;
        print_dados(&dados);
    }

    if (!encontrou)
        puts(MSG_INEXISTENTE);
    fclose(f);
}
