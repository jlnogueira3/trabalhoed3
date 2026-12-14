// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Leitura e montagem de registros a partir dos dois formatos CSV
#ifndef TRABALHOED3_CSV_H
#define TRABALHOED3_CSV_H

#include "conexoes/conexoes.h"
#include "pops/pops.h"

#define TAM_LINHA_CSV 512
#define COLUNAS_CONEXOES 4

#define MAX_COLUNAS_CSV 16

// Posição de cada coluna usada na linha do CSV, achada pelo nome na primeira linha
typedef struct {
    int id, nome, pais, sigla;
    int maior;   // maior das quatro posições: uma linha precisa ter pelo menos maior + 1 campos
} colunas_pops;

// Separa uma linha do CSV em até 'max' campos, trocando cada vírgula por '\0' e removendo a
// quebra de linha. Um campo vazio ou só com espaços vira string vazia (valor nulo); os demais
// ficam como estão. Retorna a quantidade de campos, ou 0 se a linha estiver em branco
int separar_campos_csv(char *linha, char *campos[], int max);

// Localiza as colunas de PoPs pelos nomes do cabeçalho do CSV
int localizar_colunas_pops_csv(char *linha, colunas_pops *colunas);

// Montam registros usando campos emprestados da linha; não alocam nem liberam nomes
int montar_conexao_csv(char *campos[], int colunas, registro_dados *dados);
int montar_pop_csv(char *campos[], int quantidade, const colunas_pops *colunas,
                   dados_pops *dado);

#endif // TRABALHOED3_CSV_H
