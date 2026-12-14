// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Remoção e escolha de espaços fixos no conectaPoPs
#ifndef TRABALHOED3_PILHA_REMOVIDOS_H
#define TRABALHOED3_PILHA_REMOVIDOS_H

#include <stdio.h>

#include "conexoes/conexoes.h"

// Regrava o último registro lido como removido; cursor termina no registro seguinte
int marcar_conexao_removida(FILE *f, int topo_anterior);

// Reutiliza o topo da pilha ou acrescenta um RRN; retorna offset ou -1 em erro
long escolher_posicao_conexao(FILE *f, registro_cabecalho *cabecalho);

#endif // TRABALHOED3_PILHA_REMOVIDOS_H
