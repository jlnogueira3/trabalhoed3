/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Arquivo de dados PoPs (trabalho 2): cabeçalho, registros de tamanho variável e critérios.
#ifndef TRABALHOED3_POPS_H
#define TRABALHOED3_POPS_H

#include <stdint.h>
#include <stdio.h>

#include "arquivo.h"

// Os tamanhos abaixo são do arquivo, não do sizeof das structs.
// status(1) + topoLista(8) + proxByteOffset(8) + nroRegRem(4) + nroPoPs(4)
#define CABECALHO_POPS 25
// Menor registro possível: controle, idPoPs, siglaPais e os dois delimitadores '|'
#define REGISTRO_POPS_MINIMO 21
// removido (1) + tamanhoRegistro (4): posição do campo encadeamentoLista no registro
#define OFFSET_ENCADEAMENTO_POPS 5
// removido (1) + tamanhoRegistro (4) + encadeamentoLista (8)
#define TAM_CONTROLE_REMOCAO_POPS 13
// Controle (13) + idPoPs (4) + siglaPais (2): onde começam os campos variáveis
#define TAM_FIXO_ATE_NOMES_POPS 19

typedef struct cabecalho_pops {
    char status;
    int64_t topoLista;
    int64_t proxByteOffset;
    int32_t nroRegRem;
    int32_t nroPoPs;
} cabecalho_pops;

typedef struct dados_pops {
    char removido;
    int32_t tamanhoRegistro;   // tamanho físico, incluindo o controle e a sobra de lixo
    int64_t encadeamentoLista;
    int32_t idPoPs;
    char siglaPais[3];         // o '\0' existe só na memória; no disco são 2 bytes
    char *nomePoPs;
    char *nomePais;
} dados_pops;

// Par campo/valor lido da entrada padrão. NULO é guardado como string vazia.
typedef struct criterio_pops {
    char *chave;
    char *valor;
} criterio_pops;

// Preenche o cabeçalho de um arquivo novo, ainda inconsistente e sem registros.
void inicializar_cabecalho_pops(cabecalho_pops *cabecalho);

// Lê o cabeçalho a partir da posição corrente, que deve ser o byte 0 (logo após o fopen).
// O status é lido primeiro; os demais campos só são lidos se o arquivo estiver consistente.
// Retorna 1 em sucesso e deixa o cursor no início do primeiro registro.
int leitura_cabecalho_pops(FILE *f, cabecalho_pops *cabecalho);

// Grava o cabeçalho na posição corrente, campo a campo. Retorna 0 em erro.
int escrever_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho);

// Volta ao byte 0, regrava o cabeçalho inteiro e força a gravação no disco. Retorna 0 em erro.
int salvar_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho);

// Posiciona o cursor no byte offset informado. Retorna 0 em erro.
int posicionar_pops(FILE *f, int64_t pos);

// Lê o registro que começa na posição corrente e deixa o cursor no início do próximo.
// Registro removido: só removido e tamanhoRegistro são lidos e o restante é pulado com fseek.
// Registro ativo: os nomes são alocados (liberar com destroi_dados_pops).
// Retorna 1 em sucesso e 0 em erro.
int ler_proximo_pops(FILE *f, dados_pops *dado);

// Posiciona no byte offset e lê o registro (acesso direto, usado com o índice).
int ler_registro_pops(FILE *f, int64_t pos, dados_pops *dado);

// Posiciona no byte offset e lê só os campos de controle (removido, tamanho e encadeamento).
// Usada ao percorrer a lista de removidos.
int ler_controle_pops(FILE *f, int64_t pos, dados_pops *dado);

// Libera os nomes alocados em dado e zera os ponteiros.
void destroi_dados_pops(dados_pops *dado);

// Calcula o espaço usado pelo registro (controle, id, sigla e nomes com delimitadores).
int32_t tamanho_dados_pops(const dados_pops *dado);

// Grava 'quantidade' bytes de lixo ('$') na posição corrente. Retorna 0 em erro.
int escrever_lixo_pops(FILE *f, int32_t quantidade);

// Grava o registro na posição corrente, campo a campo, e completa o espaço físico
// (tamanhoRegistro) com lixo. Retorna 0 em erro.
int escrever_registro_pops(FILE *f, const dados_pops *dado);

// Imprime idPoPs, nomePoPs, nomePais e siglaPais separados por espaço, sem quebra de linha.
// Valores nulos aparecem como NULO.
void imprimir_campos_pops(const dados_pops *dado);

// Imprime o registro inteiro em uma linha.
void print_dados_pops(const dados_pops *dado);

// Retorna 1 se o registro atende a todos os critérios e 0 caso contrário.
int atende_criterios_pops(const dados_pops *dado, const criterio_pops *criterios, int quantidade);

#endif // TRABALHOED3_POPS_H
