/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Leitura da entrada padrão: argumentos, quantidades, critérios e registros novos de PoPs.
#ifndef TRABALHOED3_ENTRADA_H
#define TRABALHOED3_ENTRADA_H

#include <stdint.h>

#include "pops.h"

// Lê um argumento de até 99 caracteres. Retorna 0 se ele não existir ou estiver incompleto.
int ler_argumento(char argumento[100]);

// Lê um inteiro não negativo (quantidade de solicitações, de critérios ou de chaves).
// Retorna 1 se o valor for válido e 0 caso contrário.
int ler_quantidade(int *quantidade);

// Lê um inteiro com sinal (números e IDs das consultas 19 e 20). Retorna 0 se for inválido.
int ler_inteiro(int32_t *valor);

// Lê a quantidade m e os m pares campo/valor de uma solicitação. Retorna 0 em erro.
int ler_criterios_pops(criterio_pops **criterios, int *quantidade);

// Libera o vetor de critérios e as strings de cada par.
void destroi_criterios_pops(criterio_pops *criterios, int quantidade);

// Lê os quatro campos de um PoP novo (idPoPs, nomePoPs, nomePais, siglaPais) e prepara o
// registro ativo. Retorna 0 em erro, já liberando a memória alocada.
int ler_insercao_pops(dados_pops *dado);

// Aplica os campos informados ao registro em memória. Retorna 0 se faltar memória ou se um valor
// for inválido.
int atualizar_campos_pops(dados_pops *dado, const criterio_pops *campos, int quantidade);

#endif // TRABALHOED3_ENTRADA_H
