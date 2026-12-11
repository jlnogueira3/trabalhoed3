/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funções comuns aos três arquivos binários (conectaPoPs, PoPs e índice):
// status do cabeçalho e mensagens de falha.
#ifndef TRABALHOED3_ARQUIVO_H
#define TRABALHOED3_ARQUIVO_H

#include <stdio.h>

// Valores possíveis do campo status, que é sempre o byte 0 de cada arquivo
#define STATUS_CONSISTENTE '1'
#define STATUS_INCONSISTENTE '0'

// Valores possíveis do campo removido de um registro
#define REGISTRO_ATIVO '0'
#define REGISTRO_REMOVIDO '1'

// Mensagens de saída padronizadas pela especificação
#define MSG_FALHA_ARQUIVO "Falha no processamento do arquivo."
#define MSG_FALHA_FUNCIONALIDADE "Falha na execução da funcionalidade."
#define MSG_INEXISTENTE "Registro inexistente."

// Lê o byte de status na posição corrente (logo após o fopen, o byte 0).
// Retorna 1 se o arquivo está consistente e 0 se está inconsistente ou se a leitura falhou.
// Ao retornar 1, o cursor fica logo após o status.
int ler_status(FILE *f);

// Grava o status no byte 0 e força a gravação no disco.
// O cursor fica logo após o status: quem chama deve reposicioná-lo antes de ler ou gravar registros.
int marcar_status(FILE *f, char status);

// Exibe a mensagem padrão de falha e fecha o arquivo, se estiver aberto.
void falha_processamento_arquivo(FILE *f);

#endif // TRABALHOED3_ARQUIVO_H
