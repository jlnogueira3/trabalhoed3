// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 9: cria o índice primário (idPoPs, byteoffset) a partir do arquivo de PoPs

#include <stdint.h>
#include <stdio.h>

#include "fornecidas.h"
#include "funcionalidades.h"
#include "indice/indice.h"
#include "pops/pops.h"

// Lê o arquivo de dados inteiro e grava o índice com uma entrada por registro ativo, em ordem
// de idPoPs. Exibe BinarioNaTela do índice em sucesso
void funcionalidade9(const char *binario, const char *nome_indice) {
    // O arquivo de dados só é lido
    FILE *f = fopen(binario, "rb");
    cabecalho_pops cabecalho;
    // leitura_cabecalho_pops lê e confere o cabeçalho do arquivo de PoPs, está em pops.c
    if (f == NULL || !leitura_cabecalho_pops(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Leitura sequencial do primeiro registro até proxByteOffset. Cada registro ativo gera uma
    // entrada, inserida já na posição ordenada por idPoPs (busca binária no vetor)
    indice_pops indice = {NULL, 0, 0, 0};
    leitor_pops leitor;
    // iniciar_leitor_pops prepara a leitura sequencial do arquivo de PoPs, está em pops.c
    iniciar_leitor_pops(&leitor, f, &cabecalho);
    dados_pops dado;
    int64_t pos;
    int ok = 1, estado = LEITOR_FIM;
    // proximo_pop entrega o próximo PoP ativo da leitura sequencial, está em pops.c
    while (ok && (estado = proximo_pop(&leitor, &dado, &pos)) == LEITOR_DADO) {
        // inserir_indice_pops insere a entrada no índice mantendo a ordem, está em indice.c
        ok = inserir_indice_pops(&indice, dado.idPoPs, pos);
        destroi_dados_pops(&dado);
    }
    // O leitor confere que o último registro termina exatamente em proxByteOffset
    ok = ok && estado == LEITOR_FIM;
    fclose(f);
    if (!ok) {
        liberar_indice_pops(&indice);
        falha_processamento_arquivo(NULL);
        return;
    }

    // O índice é criado do zero e só recebe escrita
    FILE *fi = fopen(nome_indice, "wb");
    // escrever_indice_pops grava o índice inteiro no arquivo, está em indice.c
    ok = fi != NULL && escrever_indice_pops(fi, &indice);
    liberar_indice_pops(&indice);
    if (!ok) {
        falha_processamento_arquivo(fi);
        return;
    }
    fclose(fi);
    BinarioNaTela((char *)nome_indice);
}
