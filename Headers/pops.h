// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Arquivo de dados PoPs (trabalho 2): cabeçalho, registros de tamanho variável, leitor
// sequencial, impressão e critérios
#ifndef TRABALHOED3_POPS_H
#define TRABALHOED3_POPS_H

#include <stdint.h>
#include <stdio.h>

#include "arquivo.h"

// Os tamanhos abaixo são do arquivo, não do sizeof das structs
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
// Caractere de lixo e de preenchimento da siglaPais nula
#define LIXO_POPS '$'

// Cabeçalho do arquivo, com os nomes de campo da especificação
typedef struct cabecalho_pops {
    char status;              // '0' durante uma alteração, '1' com o arquivo consistente
    int64_t topoLista;        // byte offset do primeiro removido da lista, ou -1
    int64_t proxByteOffset;   // fim da área de dados: onde entra um registro no fim do arquivo
    int32_t nroRegRem;        // quantidade de registros logicamente removidos
    int32_t nroPoPs;          // quantidade de PoPs ativos
} cabecalho_pops;

// Registro de dados em memória
typedef struct dados_pops {
    char removido;             // REGISTRO_ATIVO ou REGISTRO_REMOVIDO
    int32_t tamanhoRegistro;   // tamanho físico, incluindo o controle e a sobra de lixo
    int64_t encadeamentoLista; // byte offset do próximo removido da lista, ou -1
    int32_t idPoPs;            // chave primária
    char siglaPais[3];         // o '\0' existe só na memória; no disco são 2 bytes
    char *nomePoPs;            // string alocada; vazia representa NULO
    char *nomePais;            // string alocada; vazia representa NULO
} dados_pops;

// Leitor sequencial dos registros ativos, do primeiro registro até o fim da área de dados
typedef struct leitor_pops {
    FILE *arquivo;
    int64_t posicao;   // byte offset do próximo registro a ler
    int64_t fim;       // proxByteOffset no momento em que o leitor foi iniciado
} leitor_pops;

// Preenche o cabeçalho de um arquivo novo, ainda inconsistente e sem registros
void inicializar_cabecalho_pops(cabecalho_pops *cabecalho);

// Lê o cabeçalho a partir da posição corrente, que deve ser o byte 0 (logo após o fopen)
// O status é lido primeiro e os demais campos só são lidos se o arquivo estiver consistente
// Retorna 1 em sucesso e deixa o cursor no início do primeiro registro
int leitura_cabecalho_pops(FILE *f, cabecalho_pops *cabecalho);

// Grava o cabeçalho na posição corrente, campo a campo. Retorna 0 em erro
int escrever_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho);

// Volta ao byte 0, regrava o cabeçalho inteiro e força a gravação no disco. Retorna 0 em erro
int salvar_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho);

// Posiciona o cursor no byte offset informado. Retorna 0 em erro
int posicionar_pops(FILE *f, int64_t pos);

// Lê o registro que começa na posição corrente e deixa o cursor no início do próximo
// Registro removido: só removido e tamanhoRegistro são lidos e o restante é pulado com fseek
// Registro ativo: os nomes são alocados (liberar com destroi_dados_pops)
// Retorna 1 em sucesso e 0 em erro
int ler_proximo_pops(FILE *f, dados_pops *dado);

// Acesso direto pelo índice: posiciona no byte offset e lê o registro, sem pular a sobra de lixo
// do fim, porque nenhuma leitura sequencial continua dali. Retorna 1 em sucesso e 0 em erro
int ler_registro_pops(FILE *f, int64_t pos, dados_pops *dado);

// Posiciona no byte offset e lê só os campos de controle (removido, tamanho e encadeamento)
// Usada ao percorrer a lista de removidos. Retorna 0 em erro
int ler_controle_pops(FILE *f, int64_t pos, dados_pops *dado);

// Libera os nomes alocados em dado e zera os ponteiros
void destroi_dados_pops(dados_pops *dado);

// Prepara o leitor para um arquivo cujo cabeçalho acabou de ser lido (cursor no 1º registro)
void iniciar_leitor_pops(leitor_pops *leitor, FILE *f, const cabecalho_pops *cabecalho);

// Entrega em *dado o próximo PoP ativo e em *pos (se não for NULL) o seu byte offset. Os nomes
// passam a ser de quem chamou. Retorna LEITOR_DADO, LEITOR_FIM ou LEITOR_ERRO
int proximo_pop(leitor_pops *leitor, dados_pops *dado, int64_t *pos);

// Copia o valor para os 2 bytes de siglaPais: vazio (NULO) vira "$$" e um único caractere é
// completado com '$'
void preencher_sigla_pops(char sigla[3], const char *valor);

// Calcula o espaço usado pelo registro (controle, id, sigla e nomes com delimitadores)
int32_t tamanho_dados_pops(const dados_pops *dado);

// Grava 'quantidade' bytes de lixo ('$') na posição corrente. Retorna 0 em erro
int escrever_lixo_pops(FILE *f, int32_t quantidade);

// Grava o registro na posição corrente, campo a campo, e completa o espaço físico
// (tamanhoRegistro) com lixo. Deixa o cursor no fim do espaço. Retorna 0 em erro
int escrever_registro_pops(FILE *f, const dados_pops *dado);

// Imprime idPoPs, nomePoPs, nomePais e siglaPais separados por espaço, sem quebra de linha
// Valores nulos aparecem como NULO
void imprimir_campos_pops(const dados_pops *dado);

// Imprime o registro inteiro em uma linha
void print_dados_pops(const dados_pops *dado);

// Retorna 1 se o registro atende a todos os critérios e 0 caso contrário. Campo desconhecido ou
// valor em formato inválido nunca atende
int atende_criterios_pops(const dados_pops *dado, const campo_valor *criterios, int quantidade);

// Nomes não podem conter '|', delimitador reservado no arquivo.
int nome_pops_valido(const char *nome);

#endif // TRABALHOED3_POPS_H
