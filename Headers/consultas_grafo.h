/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#ifndef TRABALHOED3_CONSULTAS_GRAFO_H
#define TRABALHOED3_CONSULTAS_GRAFO_H

#include "arquivos_ordenados.h"

// Conta os ciclos simples de todas as componentes do grafo.
void funcionalidade18(const entrada_rede *entrada);

// Lê os pares da entrada padrão e exibe o fluxo máximo em Mbps para cada par.
void funcionalidade19(const entrada_rede *entrada, int quantidade_consultas);

// Lê as consultas e exibe a menor soma de velocidades passando pela parada.
void funcionalidade20(const entrada_rede *entrada, int quantidade_consultas);

#endif
