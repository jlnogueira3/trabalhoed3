/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Índice primário de PoPs (trabalho 2): carregado em memória, sempre ordenado por idPoPs.
#ifndef TRABALHOED3_INDICE_H
#define TRABALHOED3_INDICE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "pops.h"

typedef struct entrada_indice_pops {
    int32_t idPoPs;
    int64_t byteoffset;
} entrada_indice_pops;

typedef struct indice_pops {
    entrada_indice_pops *entradas;   // vetor em ordem crescente de idPoPs
    size_t quantidade;
    size_t capacidade;
} indice_pops;

// Lê o arquivo de índice aberto (cursor no byte 0): confere o status e carrega as entradas.
// Retorna 1 em sucesso e 0 se o arquivo estiver inconsistente ou incompleto.
int carregar_indice_pops(FILE *fi, indice_pops *indice);

// Grava o índice inteiro em um arquivo aberto com wb (cursor no byte 0): status '0',
// entradas e, por fim, status '1'. Retorna 0 em erro.
int escrever_indice_pops(FILE *fi, const indice_pops *indice);

// Busca binária do idPoPs. Retorna 1 e a posição da entrada no vetor se achar, e 0 caso
// contrário. Se não achar, *posicao recebe onde o id deveria ser inserido.
int buscar_indice_pops(const indice_pops *indice, int32_t id, size_t *posicao);

// Insere a entrada na posição que mantém o vetor ordenado. Retorna 0 se faltar memória.
int inserir_indice_pops(indice_pops *indice, int32_t id, int64_t byteoffset);

// Retira a entrada do idPoPs informado. Retorna 0 se o id não estiver no índice.
int remover_indice_pops(indice_pops *indice, int32_t id);

// Libera o vetor de entradas.
void liberar_indice_pops(indice_pops *indice);

// Procura os registros ativos que atendem aos critérios e guarda seus byte offsets em
// *posicoes (liberar com free). Com idPoPs entre os critérios, usa a busca binária no índice e lê
// só um registro; sem idPoPs, percorre o arquivo de dados sequencialmente. Retorna 0 em erro.
int buscar_registros_pops(FILE *f, const cabecalho_pops *cabecalho, const indice_pops *indice,
                          const criterio_pops *criterios, int quantidade, int64_t **posicoes,
                          size_t *encontrados);

// Início comum das funcionalidades 12, 13 e 14: abre os dois arquivos com rb+, lê o cabeçalho de
// dados e o índice (conferindo os dois status) e marca os dois arquivos como inconsistentes.
// Retorna 0 em erro; os arquivos que chegaram a ser abertos ficam em *f e *fi.
int iniciar_alteracao_pops(const char *binario, const char *nome_indice, FILE **f, FILE **fi,
                           cabecalho_pops *cabecalho, indice_pops *indice);

// Fim comum das funcionalidades 12, 13 e 14: regrava o índice inteiro (o modo wb descarta as
// entradas antigas) e o cabeçalho de dados com status '1'. Retorna 0 em erro.
int concluir_alteracao_pops(FILE *f, FILE **fi, const char *nome_indice, cabecalho_pops *cabecalho,
                            const indice_pops *indice);

#endif // TRABALHOED3_INDICE_H
