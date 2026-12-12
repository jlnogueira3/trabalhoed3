// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Arquivo de dados conectaPoPs (trabalho 1): cabeçalho, registros de tamanho fixo, leitor
// sequencial, impressão e critérios
#ifndef TRABALHOED3_CONEXOES_H
#define TRABALHOED3_CONEXOES_H

#include <stdio.h>

#include "arquivo.h"

// status(1) + topoPilha(4) + proxRRN(4) + nroRegRem(4) + nroPares(4)
#define TAM_CABECALHO 17
// removido(1) + encadeamentoPilha(4) + idPoPs(4) + idPoPsConectado(4) + velocidade(4)
// + unidadeMedida(1)
#define TAM_REGISTRO 18
// Bytes de controle de um registro removido, fora o lixo: removido (1) e encadeamentoPilha (4)
#define TAM_CONTROLE_REMOCAO 5

// Valores nulos guardados no registro: inteiros usam -1 e unidadeMedida usa '$'
#define VALOR_NULO_INTEIRO -1
#define VALOR_NULO_CHAR '$'

// Resultado da leitura de um registro
#define LEITURA_ERRO 0       // falha ao ler o registro
#define LEITURA_OK 1         // registro lido por completo
#define LEITURA_REMOVIDO 2   // registro removido: o conteúdo não foi lido, só pulado

// Cabeçalho do arquivo, com os nomes de campo da especificação
typedef struct registro_cabecalho {
    char status;     // '0' durante uma alteração, '1' com o arquivo consistente
    int topoPilha;   // RRN do último registro removido (topo da pilha), ou -1
    int proxRRN;     // próximo RRN livre no fim do arquivo
    int nroRegRem;   // quantidade de registros logicamente removidos
    int nroPares;    // quantidade de pares (idPoPs, idPoPsConectado) gravados
} registro_cabecalho;

// Registro de dados de tamanho fixo (TAM_REGISTRO bytes no disco)
typedef struct registro_dados {
    char removido;           // REGISTRO_ATIVO ou REGISTRO_REMOVIDO
    int encadeamentoPilha;   // RRN do próximo removido na pilha, ou -1
    int idPoPs;              // PoP de origem
    int idPoPsConectado;     // PoP de destino
    int velocidade;          // velocidade do enlace, ou -1 (nulo)
    char unidadeMedida;      // 'M' (Mbps), 'G' (Gbps) ou '$' (nulo)
} registro_dados;

// Leitor sequencial dos registros ativos do arquivo
typedef struct leitor_conexoes {
    FILE *arquivo;
    int restantes;   // RRNs que ainda faltam ler, contando os removidos
} leitor_conexoes;

// Preenche o cabeçalho de um arquivo novo, ainda inconsistente e sem registros
void inicializar_cabecalho(registro_cabecalho *cabecalho);

// Lê o cabeçalho a partir da posição corrente, que deve ser o byte 0 (logo após o fopen)
// O status é lido primeiro e os demais campos só são lidos se o arquivo estiver consistente
// Retorna 1 em sucesso e deixa o cursor no início do primeiro registro (RRN 0)
int leitura_cabecalho(FILE *f, registro_cabecalho *cabecalho);

// Grava o cabeçalho na posição corrente, campo a campo. Retorna 0 em erro
int escrever_cabecalho(const registro_cabecalho *cabecalho, FILE *f);

// Volta ao byte 0, regrava o cabeçalho inteiro e força a gravação no disco. Retorna 0 em erro
int salvar_cabecalho(FILE *f, const registro_cabecalho *cabecalho);

// Calcula o byte offset do registro de RRN informado
long posicao_registro(int rrn);

// Lê o registro na posição corrente. Se ele estiver removido, só o byte 'removido' é lido e o
// restante é pulado com fseek. Retorna LEITURA_OK, LEITURA_REMOVIDO ou LEITURA_ERRO
int leitura_dados(registro_dados *dados, FILE *f);

// Grava um registro completo na posição corrente. Retorna 0 em erro
int escrever_dados(const registro_dados *dados, FILE *f);

// Prepara o leitor para um arquivo cujo cabeçalho acabou de ser lido (cursor no RRN 0)
void iniciar_leitor_conexoes(leitor_conexoes *leitor, FILE *f,
                             const registro_cabecalho *cabecalho);

// Entrega em *dado a próxima conexão ativa, pulando os removidos
// Retorna LEITOR_DADO, LEITOR_FIM ou LEITOR_ERRO
int proxima_conexao(leitor_conexoes *leitor, registro_dados *dado);

// Imprime um inteiro do registro ou NULO, sem espaço nem quebra de linha
void imprimir_inteiro(int valor);

// Imprime um registro em uma linha, com unidadeMedida entre aspas e nulos como NULO
void print_dados(const registro_dados *dados);

// Imprime idPoPsConectado, velocidade e unidadeMedida separados por espaço, sem aspas e sem
// quebra de linha (formato da junção)
void imprimir_conexao(const registro_dados *dados);

// Retorna 1 se o registro atende a todos os critérios e 0 caso contrário. Campo desconhecido ou
// valor em formato inválido nunca atende
int atende_criterios(const registro_dados *dado, const campo_valor *criterios, int quantidade);

// Aplica os novos valores ao registro em memória. Campo desconhecido ou valor em formato
// inválido é ignorado
void aplicar_atualizacoes(registro_dados *dado, const campo_valor *atualizacoes, int quantidade);

// Converte unidade vazia em '$'; rejeita mais de um caractere sem alterar *unidade.
int converter_unidade_conexao(const char *valor, char *unidade);

#endif // TRABALHOED3_CONEXOES_H
