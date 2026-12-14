// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 8: cria o arquivo binário de PoPs a partir do CSV

#include <stdio.h>

#include "csv.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "pops/pops.h"

// Lê o CSV (nome em 'csv') e grava o arquivo de dados (nome em 'binario'). Exibe BinarioNaTela
// em sucesso, ou "Falha no processamento do arquivo." se um arquivo não abrir ou o CSV estiver
// malformado
void funcionalidade8(const char *csv, const char *binario) {
    // O CSV é texto; o binário é criado do zero e só recebe escrita
    FILE *leitura = fopen(csv, "r");
    if (leitura == NULL) {
        falha_processamento_arquivo(NULL);
        return;
    }
    FILE *escrita = fopen(binario, "wb");
    if (escrita == NULL) {
        fclose(leitura);
        falha_processamento_arquivo(NULL);
        return;
    }

    // Cabeçalho do arquivo novo, gravado no byte 0 com status '0' enquanto o arquivo é construído
    cabecalho_pops cabecalho;
    // inicializar_cabecalho_pops preenche o cabeçalho de um arquivo de PoPs novo, está em pops.c
    inicializar_cabecalho_pops(&cabecalho);
    // escrever_cabecalho_pops grava o cabeçalho do arquivo de PoPs, está em pops.c
    int ok = escrever_cabecalho_pops(escrita, &cabecalho);

    // A primeira linha do CSV tem os nomes das colunas: cada coluna é localizada pelo nome
    char linha[TAM_LINHA_CSV];
    char *campos[MAX_COLUNAS_CSV];
    colunas_pops colunas;
    // localizar_colunas_pops_csv acha as colunas de PoPs pelo cabeçalho do CSV, está em csv.c
    ok = ok && fgets(linha, sizeof(linha), leitura) != NULL &&
         localizar_colunas_pops_csv(linha, &colunas);

    // Cada linha de dados vira um registro. A escrita é sequencial: o cursor já está no fim do
    // registro anterior, então nenhum fseek é feito dentro do laço
    while (ok && fgets(linha, sizeof(linha), leitura) != NULL) {
        // separar_campos_csv separa uma linha do CSV em campos, está em csv.c
        int quantidade = separar_campos_csv(linha, campos, MAX_COLUNAS_CSV);
        if (quantidade == 0)
            continue; // linha em branco
        dados_pops dado;
        // montar_pop_csv monta um registro de PoPs a partir dos campos do CSV, está em csv.c
        // escrever_registro_pops grava um registro de PoPs na posição corrente, está em pops.c
        ok = montar_pop_csv(campos, quantidade, &colunas, &dado) &&
             escrever_registro_pops(escrita, &dado);
        if (ok) {
            cabecalho.proxByteOffset += dado.tamanhoRegistro;
            cabecalho.nroPoPs++;
        }
    }
    fclose(leitura);

    // Arquivo completo: regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    // salvar_cabecalho_pops regrava o cabeçalho do arquivo de PoPs no byte 0, está em pops.c
    if (!ok || !salvar_cabecalho_pops(escrita, &cabecalho)) {
        falha_processamento_arquivo(escrita);
        return;
    }
    fclose(escrita);
    BinarioNaTela((char *)binario);
}
