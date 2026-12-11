/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Junção dos arquivos ordenados (trabalho 3): percorre PoPs e conectaPoPs juntos, por idPoPs.
#ifndef TRABALHOED3_JUNCAO_H
#define TRABALHOED3_JUNCAO_H

#include <stddef.h>

#include "conexoes.h"
#include "pops.h"

// Argumentos comuns das funcionalidades 16 a 20, na ordem da entrada.
typedef struct entrada_rede {
    const char *arquivo_pops;
    const char *campo_pops;
    const char *arquivo_conexoes;
    const char *campo_conexoes;
} entrada_rede;

// Função chamada uma vez para cada PoP, com as conexões que têm o mesmo idPoPs.
// O PoP e o vetor só valem durante a chamada. Retorna 1 para continuar e 0 em erro.
typedef int (*visitar_grupo)(const dados_pops *pop, const registro_dados *conexoes,
                             size_t quantidade, void *contexto);

// Abre os dois arquivos (ordenados por idPoPs) e chama 'visitar' para cada PoP ativo, em ordem.
// Com incluir_isolados = 0, PoPs sem conexão são pulados. Fecha os arquivos e retorna 1 em
// sucesso e 0 em erro.
int percorrer_juncao(const entrada_rede *entrada, int incluir_isolados, visitar_grupo visitar,
                     void *contexto);

#endif // TRABALHOED3_JUNCAO_H
