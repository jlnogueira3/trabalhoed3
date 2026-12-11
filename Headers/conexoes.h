/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Arquivo de dados conectaPoPs (trabalho 1): cabeçalho, registros de tamanho fixo e critérios.
#ifndef TRABALHOED3_CONEXOES_H
#define TRABALHOED3_CONEXOES_H

#include <stdio.h>

#include "arquivo.h"

// status(1) + topo_pilha(4) + proxRRN(4) + nroRegRem(4) + nroPares(4)
#define TAM_CABECALHO 17
// removido(1) + encadeamentoPilha(4) + idPoPs(4) + idPoPsConectado(4) + velocidade(4)
// + unidadeMedida(1)
#define TAM_REGISTRO 18
// Bytes de controle de um registro removido, fora o lixo: removido (1) e encadeamentoPilha (4)
#define TAM_CONTROLE_REMOCAO 5

// Valores nulos guardados no registro: inteiros usam -1 e unidadeMedida usa '$'
#define VALOR_NULO_INTEIRO -1
#define VALOR_NULO_CHAR '$'

// Resultado da leitura de um registro
#define LEITURA_ERRO 0       // falha ao ler o registro
#define LEITURA_OK 1         // registro lido por completo
#define LEITURA_REMOVIDO 2   // registro removido: o conteúdo não foi lido, só pulado

typedef struct registro_cabecalho {
    char status;
    int topo_pilha;
    int proxRRN;
    int nroRegRem;
    int nroPares;
} registro_cabecalho;

typedef struct registro_dados {
    char removido;
    int encadeamentoPilha;
    int idPoPs;
    int idPoPsConectado;
    int velocidade;
    char unidadeMedida;
} registro_dados;

// Par campo/valor lido da entrada padrão nas buscas, remoções e atualizações
typedef struct chave_valor {
    char chave[50];
    char valor[50];
} chave_valor;

// Preenche o cabeçalho de um arquivo novo, ainda inconsistente e sem registros.
void inicializar_cabecalho(registro_cabecalho *cabecalho);

// Lê o cabeçalho a partir da posição corrente, que deve ser o byte 0 (logo após o fopen).
// O status é lido primeiro; os demais campos só são lidos se o arquivo estiver consistente.
// Retorna 1 em sucesso e deixa o cursor no início do primeiro registro (RRN 0).
int leitura_cabecalho(FILE *f, registro_cabecalho *cabecalho);

// Grava o cabeçalho na posição corrente, campo a campo.
void escrever_cabecalho(const registro_cabecalho *cabecalho, FILE *f);

// Volta ao byte 0, regrava o cabeçalho inteiro e força a gravação no disco.
void salvar_cabecalho(FILE *f, const registro_cabecalho *cabecalho);

// Calcula o byte offset do registro de RRN informado.
long posicao_registro(int rrn);

// Lê o registro na posição corrente. Se ele estiver removido, só o byte 'removido' é lido e o
// restante é pulado com fseek. Retorna LEITURA_OK, LEITURA_REMOVIDO ou LEITURA_ERRO.
int leitura_dados(registro_dados *dados, FILE *f);

// Grava um registro completo na posição corrente.
void escrever_dados(const registro_dados *dados, FILE *f);

// Imprime um registro, trocando os valores nulos por NULO.
void print_dados(const registro_dados *dados);

// Lê 'quantidade' pares campo/valor da entrada padrão. NULO vira string vazia.
// Retorna um vetor alocado (liberar com free) ou NULL se a quantidade for inválida.
chave_valor *ler_pares(int quantidade);

// Retorna 1 se o registro atende a todos os critérios e 0 caso contrário.
int atende_criterios(const registro_dados *dado, const chave_valor *criterios, int quantidade);

#endif // TRABALHOED3_CONEXOES_H
