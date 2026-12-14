// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Índice primário de PoPs (trabalho 2): carregado em memória, sempre ordenado por idPoPs, e a
// busca por critérios que usa o índice quando o idPoPs é informado
#ifndef TRABALHOED3_INDICE_H
#define TRABALHOED3_INDICE_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "arquivo.h"
#include "pops/pops.h"

// Entrada do arquivo de índice: idPoPs (4 bytes) e byteoffset (8 bytes)
typedef struct entrada_indice_pops {
    int32_t idPoPs;
    int64_t byteoffset;
} entrada_indice_pops;

// Índice em memória
typedef struct indice_pops {
    entrada_indice_pops *entradas;   // vetor em ordem crescente de idPoPs
    size_t quantidade;               // entradas em uso
    size_t capacidade;               // entradas que cabem no vetor alocado
    size_t quantidade_lida;          // entradas que o arquivo tinha quando foi carregado
} indice_pops;

// Estado de uma busca por critérios no arquivo de PoPs. Os registros encontrados são entregues
// um por vez, já lidos, por proximo_encontrado_pops
typedef struct busca_pops {
    FILE *f;
    const campo_valor *criterios;
    int quantidade;
    int por_indice;       // 1 se o idPoPs está entre os critérios: a busca usa o índice
    int64_t pos_indice;   // byte offset dado pelo índice, ou -1 depois de usado ou se não há
    leitor_pops leitor;   // varredura sequencial, usada quando não há idPoPs
} busca_pops;

// Lê o arquivo de índice aberto (cursor no byte 0): confere o status e carrega as entradas
// Retorna 1 em sucesso e 0 se o arquivo estiver inconsistente ou incompleto
int carregar_indice_pops(FILE *fi, indice_pops *indice);

// Grava o índice inteiro a partir do byte 0 (cursor já no byte 0): status '0', entradas e, por
// fim, status '1'. Retorna 0 em erro
int escrever_indice_pops(FILE *fi, const indice_pops *indice);

// Busca binária do idPoPs. Retorna 1 e a posição da entrada no vetor se achar, e 0 caso
// contrário. Se não achar, *posicao recebe onde o id deveria ser inserido
int buscar_indice_pops(const indice_pops *indice, int32_t id, size_t *posicao);

// Insere a entrada na posição que mantém o vetor ordenado. Retorna 0 se faltar memória
int inserir_indice_pops(indice_pops *indice, int32_t id, int64_t byteoffset);

// Retira a entrada do idPoPs informado. Retorna 0 se o id não estiver no índice
int remover_indice_pops(indice_pops *indice, int32_t id);

// Libera o vetor de entradas
void liberar_indice_pops(indice_pops *indice);

// Prepara uma busca. Com idPoPs entre os critérios, faz a busca binária no índice e não lê o
// arquivo de dados; sem idPoPs, a busca será sequencial do primeiro registro até o
// proxByteOffset atual. Com cursor_no_inicio = 0, posiciona o arquivo no primeiro registro
// Os critérios precisam continuar válidos até o fim da busca. Retorna 0 em erro
int iniciar_busca_pops(busca_pops *busca, FILE *f, const cabecalho_pops *cabecalho,
                       const indice_pops *indice, const campo_valor *criterios, int quantidade,
                       int cursor_no_inicio);

// Entrega o próximo registro ativo que atende a todos os critérios, já lido (nomes alocados,
// liberar com destroi_dados_pops), e o seu byte offset. Cada registro é lido uma única vez
// Na busca sequencial, o cursor precisa estar no fim do registro entregue antes; quem altera o
// arquivo entre duas chamadas deve chamar retomar_busca_pops ou garantir isso
// Retorna LEITOR_DADO, LEITOR_FIM ou LEITOR_ERRO
int proximo_encontrado_pops(busca_pops *busca, dados_pops *dado, int64_t *pos);

// Devolve o cursor ao ponto em que a busca sequencial parou. Retorna 0 em erro
int retomar_busca_pops(busca_pops *busca);

// Início comum das funcionalidades 12, 13 e 14: abre os dois arquivos com rb+, lê o cabeçalho de
// dados e o índice (conferindo os dois status) e marca os dois arquivos como inconsistentes
// Retorna 0 em erro; os arquivos que chegaram a ser abertos ficam em *f e *fi
int iniciar_alteracao_pops(const char *binario, const char *nome_indice, FILE **f, FILE **fi,
                           cabecalho_pops *cabecalho, indice_pops *indice);

// Fim comum das funcionalidades 12, 13 e 14. Se ok = 1, regrava o índice inteiro e o cabeçalho
// de dados, os dois com status '1'. Depois libera o índice, fecha os dois arquivos e exibe
// BinarioNaTela dos dados e do índice, ou a mensagem de falha se algo deu errado
void finalizar_alteracao_pops(int ok, FILE *f, FILE *fi, const char *binario,
                              const char *nome_indice, cabecalho_pops *cabecalho,
                              indice_pops *indice);

#endif // TRABALHOED3_INDICE_H
