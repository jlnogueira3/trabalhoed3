/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 8: cria o arquivo binário de PoPs a partir do CSV.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fornecidas.h"
#include "funcionalidades.h"
#include "pops.h"

#define TAM_LINHA_CSV 512
#define MAX_COLUNAS_CSV 16

// Separa uma linha do CSV em campos, trocando cada vírgula por '\0'.
// Campos vazios ou só com espaços viram strings vazias (valor nulo).
// Retorna a quantidade de campos.
static int separar_campos(char *linha, char *campos[], int max) {
    int n = 0;
    campos[n++] = linha;
    // Cada vírgula encerra um campo e o próximo começa logo depois dela
    for (char *p = linha; *p != '\0' && n < max; p++) {
        if (*p == ',') {
            *p = '\0';
            campos[n++] = p + 1;
        }
    }
    // Campo só com espaços é tratado como vazio
    for (int i = 0; i < n; i++) {
        if (campos[i][strspn(campos[i], " \t")] == '\0')
            campos[i][0] = '\0';
    }
    return n;
}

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
    inicializar_cabecalho_pops(&cabecalho);
    escrever_cabecalho_pops(escrita, &cabecalho);

    // A primeira linha do CSV tem os nomes das colunas: cada coluna é localizada pelo nome
    char linha[TAM_LINHA_CSV];
    char *campos[MAX_COLUNAS_CSV];
    int col_id = -1, col_nome = -1, col_pais = -1, col_sigla = -1;
    if (fgets(linha, sizeof(linha), leitura) != NULL) {
        linha[strcspn(linha, "\r\n")] = '\0';
        int ncolunas = separar_campos(linha, campos, MAX_COLUNAS_CSV);
        for (int i = 0; i < ncolunas; i++) {
            if (strcmp(campos[i], "idPoPs") == 0)
                col_id = i;
            else if (strcmp(campos[i], "nomePoPs") == 0)
                col_nome = i;
            else if (strcmp(campos[i], "nomePais") == 0)
                col_pais = i;
            else if (strcmp(campos[i], "siglaPais") == 0)
                col_sigla = i;
        }
    }
    int ok = col_id >= 0 && col_nome >= 0 && col_pais >= 0 && col_sigla >= 0;
    int maior_coluna = col_id;
    if (col_nome > maior_coluna) maior_coluna = col_nome;
    if (col_pais > maior_coluna) maior_coluna = col_pais;
    if (col_sigla > maior_coluna) maior_coluna = col_sigla;

    // Cada linha de dados vira um registro. A escrita é sequencial: o cursor já está no fim do
    // registro anterior, então nenhum fseek é feito dentro do laço.
    while (ok && fgets(linha, sizeof(linha), leitura) != NULL) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0')
            continue; // linha vazia
        int ncolunas = separar_campos(linha, campos, MAX_COLUNAS_CSV);

        // A linha precisa ter todas as colunas, e '|' é reservado como delimitador dos nomes
        if (ncolunas <= maior_coluna || strchr(campos[col_nome], '|') != NULL ||
            strchr(campos[col_pais], '|') != NULL) {
            ok = 0;
            break;
        }

        // Registro novo: os campos de controle precisam de valor inicial.
        // siglaPais tem 2 bytes: vazia vira "$$" (nulo) e caractere faltante vira '$'.
        dados_pops dado;
        dado.removido = REGISTRO_ATIVO;
        dado.encadeamentoLista = -1;
        dado.idPoPs = atoi(campos[col_id]);
        size_t tamanho_sigla = strlen(campos[col_sigla]);
        dado.siglaPais[0] = tamanho_sigla > 0 ? campos[col_sigla][0] : '$';
        dado.siglaPais[1] = tamanho_sigla > 1 ? campos[col_sigla][1] : '$';
        dado.siglaPais[2] = '\0';
        dado.nomePoPs = campos[col_nome];
        dado.nomePais = campos[col_pais];
        dado.tamanhoRegistro = tamanho_dados_pops(&dado);

        ok = escrever_registro_pops(escrita, &dado);
        cabecalho.proxByteOffset += dado.tamanhoRegistro;
        cabecalho.nroPoPs++;
    }
    fclose(leitura);

    // Arquivo completo: regrava o cabeçalho com os contadores finais e status '1'
    if (ok) {
        cabecalho.status = STATUS_CONSISTENTE;
        ok = salvar_cabecalho_pops(escrita, &cabecalho);
    }
    if (!ok) {
        falha_processamento_arquivo(escrita);
        return;
    }
    fclose(escrita);
    BinarioNaTela((char *)binario);
}
