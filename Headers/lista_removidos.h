/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Lista de removidos de PoPs (trabalho 2): remoção lógica e inserção com Worst Fit.
#ifndef TRABALHOED3_LISTA_REMOVIDOS_H
#define TRABALHOED3_LISTA_REMOVIDOS_H

#include <stdint.h>
#include <stdio.h>

#include "indice.h"
#include "pops.h"

// Remove logicamente o registro ativo em pos: ele entra no início da lista de removidos,
// o espaço recebe lixo e a chave sai do índice. Retorna 0 em erro.
int remover_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice, int64_t pos,
                          const dados_pops *dado);

// Insere um registro novo no maior espaço removido que couber (Worst Fit) ou no fim do arquivo.
// Atualiza a lista, o cabeçalho e o índice. Retorna 0 em erro.
int inserir_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                          dados_pops *dado);

#endif // TRABALHOED3_LISTA_REMOVIDOS_H
