// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 8: cria o arquivo binário de PoPs a partir do CSV

#include <stdio.h>
#include <string.h>

#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "pops.h"

#define MAX_COLUNAS_CSV 16

// Posição de cada coluna usada na linha do CSV, achada pelo nome na primeira linha
typedef struct {
    int id, nome, pais, sigla;
    int maior;   // maior das quatro posições: uma linha precisa ter pelo menos maior + 1 campos
} colunas_pops;

// Localiza as quatro colunas pelos nomes da primeira linha. Retorna 0 se faltar alguma
static int localizar_colunas(char *linha, colunas_pops *colunas) {
    char *campos[MAX_COLUNAS_CSV];
    int quantidade = separar_campos_csv(linha, campos, MAX_COLUNAS_CSV);
    *colunas = (colunas_pops){-1, -1, -1, -1, -1};
    // Compara o nome de cada coluna com os nomes de campo da especificação
    for (int i = 0; i < quantidade; i++) {
        if (strcmp(campos[i], "idPoPs") == 0)
            colunas->id = i;
        else if (strcmp(campos[i], "nomePoPs") == 0)
            colunas->nome = i;
        else if (strcmp(campos[i], "nomePais") == 0)
            colunas->pais = i;
        else if (strcmp(campos[i], "siglaPais") == 0)
            colunas->sigla = i;
    }
    if (colunas->id < 0 || colunas->nome < 0 || colunas->pais < 0 || colunas->sigla < 0)
        return 0;
    colunas->maior = colunas->id;
    int outras[] = {colunas->nome, colunas->pais, colunas->sigla};
    for (int i = 0; i < 3; i++) {
        if (outras[i] > colunas->maior)
            colunas->maior = outras[i];
    }
    return 1;
}

// Monta o registro de uma linha de dados já separada em campos. Os nomes apontam para a
// própria linha. Retorna 0 se faltar coluna, se o id não for inteiro ou se um nome tiver '|',
// que é reservado como delimitador
static int montar_registro(char *campos[], int quantidade, const colunas_pops *colunas,
                           dados_pops *dado) {
    if (quantidade <= colunas->maior || !converter_inteiro(campos[colunas->id], &dado->idPoPs) ||
        strchr(campos[colunas->nome], '|') != NULL || strchr(campos[colunas->pais], '|') != NULL)
        return 0;
    // Registro novo: os campos de controle precisam de valor inicial
    dado->removido = REGISTRO_ATIVO;
    dado->encadeamentoLista = -1;
    preencher_sigla_pops(dado->siglaPais, campos[colunas->sigla]);
    dado->nomePoPs = campos[colunas->nome];
    dado->nomePais = campos[colunas->pais];
    dado->tamanhoRegistro = tamanho_dados_pops(dado);
    return 1;
}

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
    inicializar_cabecalho_pops(&cabecalho);
    int ok = escrever_cabecalho_pops(escrita, &cabecalho);

    // A primeira linha do CSV tem os nomes das colunas: cada coluna é localizada pelo nome
    char linha[TAM_LINHA_CSV];
    char *campos[MAX_COLUNAS_CSV];
    colunas_pops colunas;
    ok = ok && fgets(linha, sizeof(linha), leitura) != NULL && localizar_colunas(linha, &colunas);

    // Cada linha de dados vira um registro. A escrita é sequencial: o cursor já está no fim do
    // registro anterior, então nenhum fseek é feito dentro do laço
    while (ok && fgets(linha, sizeof(linha), leitura) != NULL) {
        int quantidade = separar_campos_csv(linha, campos, MAX_COLUNAS_CSV);
        if (quantidade == 0)
            continue; // linha em branco
        dados_pops dado;
        ok = montar_registro(campos, quantidade, &colunas, &dado) &&
             escrever_registro_pops(escrita, &dado);
        if (ok) {
            cabecalho.proxByteOffset += dado.tamanhoRegistro;
            cabecalho.nroPoPs++;
        }
    }
    fclose(leitura);

    // Arquivo completo: regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    if (!ok || !salvar_cabecalho_pops(escrita, &cabecalho)) {
        falha_processamento_arquivo(escrita);
        return;
    }
    fclose(escrita);
    BinarioNaTela((char *)binario);
}
