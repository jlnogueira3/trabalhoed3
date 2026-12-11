/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 12: n remoções lógicas no arquivo de PoPs, atualizando a lista e o índice.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "indice.h"
#include "lista_removidos.h"
#include "pops.h"

void funcionalidade12(const char *binario, const char *nome_indice, int n) {
    // Abre dados e índice com rb+, confere os status, carrega o índice e marca os status '0'
    FILE *f, *fi;
    cabecalho_pops cabecalho;
    indice_pops indice;
    int ok = iniciar_alteracao_pops(binario, nome_indice, &f, &fi, &cabecalho, &indice);

    // Cada iteração é uma remoção, com seus próprios critérios
    for (int i = 0; ok && i < n; i++) {
        criterio_pops *criterios;
        int quantidade;
        if (!ler_criterios_pops(&criterios, &quantidade)) {
            ok = 0;
            break;
        }
        // Primeiro encontra todos os registros (pelo índice se houver idPoPs), depois remove
        int64_t *posicoes;
        size_t encontrados;
        ok = buscar_registros_pops(f, &cabecalho, &indice, criterios, quantidade, &posicoes,
                                   &encontrados);
        destroi_criterios_pops(criterios, quantidade);

        // Cada registro encontrado é lido pelo byte offset e entra no início da lista de removidos
        for (size_t j = 0; ok && j < encontrados; j++) {
            dados_pops dado;
            ok = ler_registro_pops(f, posicoes[j], &dado);
            if (ok) {
                ok = remover_registro_pops(f, &cabecalho, &indice, posicoes[j], &dado);
                destroi_dados_pops(&dado);
            }
        }
        free(posicoes);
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
