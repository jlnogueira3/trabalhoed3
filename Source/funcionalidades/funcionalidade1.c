// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 1: cria o arquivo binário conectaPoPs a partir do CSV

#include <stdio.h>

#include "conexoes.h"
#include "csv.h"
#include "fornecidas.h"
#include "funcionalidades.h"

// Lê o CSV (nome em 'csv') e grava o binário (nome em 'binario'). Exibe BinarioNaTela do
// binário em sucesso, ou "Falha no processamento do arquivo." se um arquivo não abrir ou se uma
// linha estiver malformada
void funcionalidade1(const char *csv, const char *binario) {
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
    registro_cabecalho cabecalho;
    inicializar_cabecalho(&cabecalho);
    int ok = escrever_cabecalho(&cabecalho, escrita);

    // A primeira linha do CSV só tem os nomes das colunas. Um CSV vazio gera um arquivo sem
    // registros, por isso o fim da leitura aqui não é erro
    char linha[TAM_LINHA_CSV];
    char *campos[COLUNAS_CONEXOES + 1];
    int tem_dados = ok && fgets(linha, sizeof(linha), leitura) != NULL;

    // Cada linha do CSV vira um registro, gravado em sequência logo após o anterior
    while (ok && tem_dados && fgets(linha, sizeof(linha), leitura) != NULL) {
        // Uma linha em branco não é registro. Lê até uma coluna a mais para detectar excesso
        int colunas = separar_campos_csv(linha, campos, COLUNAS_CONEXOES + 1);
        if (colunas == 0)
            continue;
        registro_dados dados;
        ok = montar_conexao_csv(campos, colunas, &dados);

        // Escrita sequencial: o cursor já está no fim do registro anterior, sem fseek
        ok = ok && escrever_dados(&dados, escrita);
        cabecalho.proxRRN++;
        cabecalho.nroPares++; // o CSV garante que os pares não se repetem
    }
    fclose(leitura);

    // Arquivo completo: regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    if (!ok || !salvar_cabecalho(escrita, &cabecalho)) {
        falha_processamento_arquivo(escrita);
        return;
    }
    fclose(escrita);
    BinarioNaTela((char *)binario);
}
