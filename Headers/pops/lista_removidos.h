// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Lista de removidos de PoPs (trabalho 2): remoção lógica e inserção com Worst Fit
// A lista é mantida em ordem decrescente de tamanhoRegistro, então o maior espaço é sempre o
// primeiro (topoLista)
#ifndef TRABALHOED3_LISTA_REMOVIDOS_H
#define TRABALHOED3_LISTA_REMOVIDOS_H

#include <stdint.h>
#include <stdio.h>

#include "indice/indice.h"
#include "pops/pops.h"

// Remove logicamente o registro ativo em pos: ele entra na lista na posição do seu tamanho, o
// espaço recebe lixo e a chave sai do índice. Deixa o cursor no fim do registro removido
// Retorna 0 em erro
int remover_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice, int64_t pos,
                          const dados_pops *dado);

// Insere um registro novo no primeiro espaço da lista (o maior) se ele couber, ou no fim do
// arquivo. Atualiza a lista, o cabeçalho e o índice. Retorna 0 em erro
int inserir_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                          dados_pops *dado);

// Atualiza no mesmo espaço ou remove e reinsere por Worst Fit
// *realocado indica se o cursor precisa voltar ao ponto de continuação da busca
int atualizar_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                            int64_t pos, dados_pops *dado, const campo_valor *atualizacoes,
                            int quantidade, int *realocado);

#endif // TRABALHOED3_LISTA_REMOVIDOS_H
