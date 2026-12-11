/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 10: exibe todos os registros ativos do arquivo de PoPs.

#include <stdio.h>

#include "funcionalidades.h"
#include "pops.h"

void funcionalidade10(const char *binario) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    cabecalho_pops cabecalho;
    if (f == NULL || !leitura_cabecalho_pops(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Varredura sequencial do primeiro registro até proxByteOffset. O cursor só é movido com
    // fseek para pular um registro removido (ou a sobra de lixo de um ativo), em ler_proximo_pops.
    int encontrados = 0;
    int64_t pos = CABECALHO_POPS;
    while (pos < cabecalho.proxByteOffset) {
        dados_pops dado;
        if (!ler_proximo_pops(f, &dado)) {
            falha_processamento_arquivo(f);
            return;
        }
        if (dado.removido == REGISTRO_ATIVO) {
            print_dados_pops(&dado);
            encontrados++;
            destroi_dados_pops(&dado);
        }
        pos += dado.tamanhoRegistro;
    }

    if (encontrados == 0)
        puts(MSG_INEXISTENTE);
    fclose(f);
}
