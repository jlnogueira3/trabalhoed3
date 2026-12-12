// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Leitura da entrada padrão (argumentos, números, pares campo/valor, registros novos e consultas)
// e separação das linhas dos arquivos CSV
#ifndef TRABALHOED3_ENTRADA_H
#define TRABALHOED3_ENTRADA_H

#include <stdint.h>

#include "arquivo.h"
#include "conexoes.h"
#include "pops.h"

// Resultado da leitura de um registro novo (funcionalidade 13)
#define ENTRADA_ERRO 0       // a entrada acabou ou está malformada
#define ENTRADA_OK 1         // registro lido e válido
#define ENTRADA_INVALIDA 2   // a linha foi lida, mas um valor não pode ser gravado

// Tamanho máximo de uma linha dos arquivos CSV, contando a quebra de linha e o '\0'
#define TAM_LINHA_CSV 512

// Lê um argumento de até 99 caracteres. Retorna 0 se ele não existir ou estiver incompleto
int ler_argumento(char argumento[100]);

// Converte um texto inteiro em número de 32 bits. O texto precisa ser consumido por completo
// ("12abc" não vale). Retorna 1 se a conversão deu certo e 0 caso contrário
int converter_inteiro(const char *texto, int32_t *numero);

// Lê um inteiro não negativo (quantidade de solicitações, de critérios ou de chaves)
// Retorna 1 se o valor for válido e 0 caso contrário
int ler_quantidade(int *quantidade);

// Lê um inteiro com sinal. Retorna 0 se faltar ou se for inválido
int ler_inteiro(int32_t *valor);

// Lê a quantidade m e os m pares campo/valor de uma solicitação. Valores entre aspas podem ter
// espaços e NULO sem aspas vira string vazia. Com m = 0, *campos fica NULL
// Retorna 0 se a entrada acabar ou estiver malformada
int ler_campos(campo_valor **campos, int *quantidade);

// Libera o vetor de pares e as strings de cada par
void destroi_campos(campo_valor *campos, int quantidade);

// Lê os quatro campos de uma conexão nova (idPoPs, idPoPsConectado, velocidade e
// unidadeMedida) e prepara o registro ativo. Retorna 0 se a entrada acabar ou estiver malformada
int ler_insercao_conexao(registro_dados *dado);

// Lê os quatro campos de um PoP novo (idPoPs, nomePoPs, nomePais, siglaPais). Os nomes são
// alocados (liberar com destroi_dados_pops). Retorna ENTRADA_OK, ENTRADA_INVALIDA ou
// ENTRADA_ERRO; nos dois últimos casos a memória já foi liberada
int ler_insercao_pops(dados_pops *dado);

// Aplica os novos valores ao registro em memória, na ordem da entrada. Campo desconhecido ou
// valor que não pode ser gravado é ignorado. Retorna 0 se faltar memória
int atualizar_campos_pops(dados_pops *dado, const campo_valor *campos, int quantidade);

// Lê uma linha de consulta das funcionalidades 19 e 20: o número da consulta, que só indica a
// vez, seguido de 'quantidade' idPoPs. Retorna 0 se faltar um valor ou se ele for inválido
int ler_consulta(int32_t ids[], int quantidade);

// Separa uma linha do CSV em até 'max' campos, trocando cada vírgula por '\0' e removendo a
// quebra de linha. Um campo vazio ou só com espaços vira string vazia (valor nulo); os demais
// ficam como estão. Retorna a quantidade de campos, ou 0 se a linha estiver em branco
int separar_campos_csv(char *linha, char *campos[], int max);

#endif // TRABALHOED3_ENTRADA_H
