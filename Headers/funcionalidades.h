/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidades 1 a 20. Cada uma está em Source/funcionalidades/funcionalidadeX.c.
#ifndef TRABALHOED3_FUNCIONALIDADES_H
#define TRABALHOED3_FUNCIONALIDADES_H

#include "juncao.h"

// Trabalho 1: arquivo conectaPoPs
void funcionalidade1(const char *csv, const char *binario);
void funcionalidade2(const char *binario);
void funcionalidade3(const char *binario, int n);
void funcionalidade4(const char *binario, int rrn);
void funcionalidade5(const char *binario, int n);
void funcionalidade6(const char *binario, int n);
void funcionalidade7(const char *binario, int n);

// Trabalho 2: arquivo PoPs e índice primário
void funcionalidade8(const char *csv, const char *binario);
void funcionalidade9(const char *binario, const char *nome_indice);
void funcionalidade10(const char *binario);
void funcionalidade11(const char *binario, const char *nome_indice, int n);
void funcionalidade12(const char *binario, const char *nome_indice, int n);
void funcionalidade13(const char *binario, const char *nome_indice, int n);
void funcionalidade14(const char *binario, const char *nome_indice, int n);

// Trabalho 3: ordenação, junção e grafo
void funcionalidade15(const char *entrada, int tipo_arquivo, const char *saida,
                      int quantidade_chaves);
void funcionalidade16(const entrada_rede *entrada);
void funcionalidade17(const entrada_rede *entrada);
void funcionalidade18(const entrada_rede *entrada);
void funcionalidade19(const entrada_rede *entrada, int quantidade_consultas);
void funcionalidade20(const entrada_rede *entrada, int quantidade_consultas);

#endif // TRABALHOED3_FUNCIONALIDADES_H
