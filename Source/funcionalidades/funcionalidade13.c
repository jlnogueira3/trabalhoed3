/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 13: n inserções no arquivo de PoPs com Worst Fit, atualizando o índice.

#include <stdio.h>

#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "indice.h"
#include "lista_removidos.h"
#include "pops.h"

void funcionalidade13(const char *binario, const char *nome_indice, int n) {
    // Abre dados e índice com rb+, confere os status, carrega o índice e marca os status '0'
    FILE *f, *fi;
    cabecalho_pops cabecalho;
    indice_pops indice;
    int ok = iniciar_alteracao_pops(binario, nome_indice, &f, &fi, &cabecalho, &indice);

    // Cada iteração lê um registro novo e o grava no maior espaço removido que couber ou no fim
    for (int i = 0; ok && i < n; i++) {
        dados_pops dado;
        ok = ler_insercao_pops(&dado);
        if (ok) {
            ok = inserir_registro_pops(f, &cabecalho, &indice, &dado);
            destroi_dados_pops(&dado);
        }
    }

    // Regrava o índice e o cabeçalho de dados, os dois com status '1'
    if (ok)
        ok = concluir_alteracao_pops(f, &fi, nome_indice, &cabecalho, &indice);
    liberar_indice_pops(&indice);
    if (fi != NULL)
        fclose(fi);
    if (!ok) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
    BinarioNaTela((char *)binario);
    BinarioNaTela((char *)nome_indice);
}
