/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */
#ifndef TRABALHOED3_ARQUIVOS_ORDENADOS_H
#define TRABALHOED3_ARQUIVOS_ORDENADOS_H

#include <stddef.h>

#include "pops.h"
#include "registros.h"

// Nomes emprestados do despacho, na ordem dos argumentos das funcionalidades 16 a 20.
typedef struct entrada_rede {
    const char *arquivo_pops;
    const char *campo_pops;
    const char *arquivo_conexoes;
    const char *campo_conexoes;
} entrada_rede;

// O PoP e o vetor de conexões só são válidos durante a visita. Um grupo pode ter zero conexões.
// O consumidor retorna 1 para prosseguir, ou 0 em caso de falha.
typedef int (*visitar_grupo_pops)(const dados_pops *pop, const registro_dados *conexoes,
                                  size_t quantidade, void *contexto);

// Lê as prioridades da entrada padrão e exibe o novo binário ordenado após fechá-lo.
void funcionalidade15(const char *entrada, int tipo_arquivo, const char *saida,
                      int quantidade_chaves);

// Exibe somente os grupos com correspondência, preservando a unidade original das conexões.
void funcionalidade16(const entrada_rede *entrada);

// Visita uma vez cada PoP ativo em ordem, inclusive os isolados; o consumidor recebe as
// conexões do mesmo idPoPs. Fecha os dois arquivos e retorna 1 em sucesso ou 0 em erro.
int percorrer_juncao(const entrada_rede *entrada, visitar_grupo_pops visitar, void *contexto);

// Imprime idPoPs, nome, país e sigla, com NULO nos campos ausentes e sem terminar a linha.
void imprimir_campos_pop(const dados_pops *pop);

#endif
