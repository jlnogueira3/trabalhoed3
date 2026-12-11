/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 9: cria o índice primário (idPoPs, byteoffset) a partir do arquivo de PoPs.

#include <stdio.h>

#include "fornecidas.h"
#include "funcionalidades.h"
#include "indice.h"
#include "pops.h"

void funcionalidade9(const char *binario, const char *nome_indice) {
    // O arquivo de dados só é lido
    FILE *f = fopen(binario, "rb");
    cabecalho_pops cabecalho;
    if (f == NULL || !leitura_cabecalho_pops(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Leitura sequencial do primeiro registro até proxByteOffset. Cada registro ativo gera uma
    // entrada, inserida já na posição ordenada por idPoPs.
    indice_pops indice = {NULL, 0, 0};
    int64_t pos = CABECALHO_POPS;
    int ok = 1;
    while (ok && pos < cabecalho.proxByteOffset) {
        dados_pops dado;
        ok = ler_proximo_pops(f, &dado);
        if (!ok)
            break;
        if (dado.removido == REGISTRO_ATIVO) {
            ok = inserir_indice_pops(&indice, dado.idPoPs, pos);
            destroi_dados_pops(&dado);
        }
        pos += dado.tamanhoRegistro;
    }
    // O último registro precisa terminar exatamente em proxByteOffset
    ok = ok && pos == cabecalho.proxByteOffset;
    fclose(f);
    if (!ok) {
        liberar_indice_pops(&indice);
        falha_processamento_arquivo(NULL);
        return;
    }

    // O índice é criado do zero e só recebe escrita
    FILE *fi = fopen(nome_indice, "wb");
    ok = fi != NULL && escrever_indice_pops(fi, &indice);
    liberar_indice_pops(&indice);
    if (!ok) {
        falha_processamento_arquivo(fi);
        return;
    }
    fclose(fi);
    BinarioNaTela((char *)nome_indice);
}
