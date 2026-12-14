// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Critérios, carga, ordenação em memória e gravação de arquivos compactados
#ifndef TRABALHOED3_ORDENACAO_H
#define TRABALHOED3_ORDENACAO_H

#include <stddef.h>
#include <stdio.h>

#include "conexoes/conexoes.h"
#include "pops/pops.h"

// Tipos de arquivo aceitos na entrada da funcionalidade
#define TIPO_CONEXOES 1
#define TIPO_POPS 2

// Campos que podem ser critério de ordenação. CAMPO_INVALIDO vale zero de propósito: o calloc
// deixa o vetor de critérios com essa marca nas prioridades ainda não lidas
typedef enum {
    CAMPO_INVALIDO, ID_POPS, ID_CONECTADO, VELOCIDADE, UNIDADE, NOME_POPS, NOME_PAIS, SIGLA
} campo_ordenacao;

// Campos em ordem de prioridade (campos[0] é o mais importante) e tipo do arquivo
typedef struct {
    campo_ordenacao *campos;
    int quantidade;
    int tipo;
} criterios_ordenacao;

// O vetor de critérios deve estar alocado e zerado; prioridades vão de 1 a quantidade
int ler_chaves_ordenacao(criterios_ordenacao *criterios);

// Carga sequencial dos registros ativos; vetor e quantidade devem começar em NULL e 0
// Mesmo em erro, o chamador libera o vetor e os nomes dos PoPs já carregados
int carregar_conexoes_ordenacao(FILE *f, registro_dados **vetor, size_t *quantidade);
int carregar_pops_ordenacao(FILE *f, dados_pops **vetor, size_t *quantidade);

// Ordena pelo contexto local, com os nulos no fim; quantidade deve ser maior que 1
void ordenar_registros_ativos(void *vetor, size_t quantidade, criterios_ordenacao *criterios);

// Grava arquivo novo na posição zero, sem removidos e ainda com status inconsistente
int gravar_conexoes_ordenacao(FILE *saida, registro_dados *vetor, size_t quantidade);
int gravar_pops_ordenacao(FILE *saida, dados_pops *vetor, size_t quantidade);

#endif // TRABALHOED3_ORDENACAO_H
