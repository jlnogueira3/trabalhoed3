/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "conexoes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "fornecidas.h"

// Valores da especificação para um arquivo novo. Só é usada quando o arquivo é criado
// (funcionalidades 1 e 15).
void inicializar_cabecalho(registro_cabecalho *cabecalho) {
    cabecalho->status = STATUS_INCONSISTENTE; // arquivo em construção
    cabecalho->topo_pilha = -1;
    cabecalho->proxRRN = 0;
    cabecalho->nroRegRem = 0;
    cabecalho->nroPares = 0;
}

// Lê o cabeçalho a partir da posição corrente (byte 0, logo após o fopen).
int leitura_cabecalho(FILE *f, registro_cabecalho *cabecalho) {
    // Primeiro só o status: se o arquivo estiver inconsistente, os demais campos não são lidos
    if (!ler_status(f))
        return 0;
    cabecalho->status = STATUS_CONSISTENTE;

    // Arquivo consistente: lê o restante do cabeçalho, na ordem do disco
    return fread(&cabecalho->topo_pilha, sizeof(int), 1, f) == 1 &&
           fread(&cabecalho->proxRRN, sizeof(int), 1, f) == 1 &&
           fread(&cabecalho->nroRegRem, sizeof(int), 1, f) == 1 &&
           fread(&cabecalho->nroPares, sizeof(int), 1, f) == 1;
}

// Grava os campos do cabeçalho na posição corrente, na ordem do disco.
void escrever_cabecalho(const registro_cabecalho *cabecalho, FILE *f) {
    fwrite(&cabecalho->status, sizeof(char), 1, f);
    fwrite(&cabecalho->topo_pilha, sizeof(int), 1, f);
    fwrite(&cabecalho->proxRRN, sizeof(int), 1, f);
    fwrite(&cabecalho->nroRegRem, sizeof(int), 1, f);
    fwrite(&cabecalho->nroPares, sizeof(int), 1, f);
}

// O cabeçalho fica no byte 0: volta ao início, regrava e força a gravação no disco.
void salvar_cabecalho(FILE *f, const registro_cabecalho *cabecalho) {
    fseek(f, 0, SEEK_SET);
    escrever_cabecalho(cabecalho, f);
    fflush(f);
}

// Os registros têm tamanho fixo e começam logo após o cabeçalho.
long posicao_registro(int rrn) {
    return (long)TAM_CABECALHO + (long)rrn * TAM_REGISTRO;
}

// Lê o registro na posição corrente. Ao terminar, o cursor está no início do próximo registro.
int leitura_dados(registro_dados *dados, FILE *f) {
    // O primeiro byte indica se o registro foi removido
    if (fread(&dados->removido, sizeof(char), 1, f) != 1)
        return LEITURA_ERRO;

    // Registro removido: o conteúdo não é lido, os bytes restantes são pulados
    if (dados->removido == REGISTRO_REMOVIDO) {
        if (fseek(f, TAM_REGISTRO - 1, SEEK_CUR) != 0)
            return LEITURA_ERRO;
        return LEITURA_REMOVIDO;
    }

    // Registro ativo: lê os demais campos na ordem do disco
    if (fread(&dados->encadeamentoPilha, sizeof(int), 1, f) != 1 ||
        fread(&dados->idPoPs, sizeof(int), 1, f) != 1 ||
        fread(&dados->idPoPsConectado, sizeof(int), 1, f) != 1 ||
        fread(&dados->velocidade, sizeof(int), 1, f) != 1 ||
        fread(&dados->unidadeMedida, sizeof(char), 1, f) != 1)
        return LEITURA_ERRO;
    return LEITURA_OK;
}

// Grava os campos do registro na posição corrente, na ordem do disco.
void escrever_dados(const registro_dados *dados, FILE *f) {
    fwrite(&dados->removido, sizeof(char), 1, f);
    fwrite(&dados->encadeamentoPilha, sizeof(int), 1, f);
    fwrite(&dados->idPoPs, sizeof(int), 1, f);
    fwrite(&dados->idPoPsConectado, sizeof(int), 1, f);
    fwrite(&dados->velocidade, sizeof(int), 1, f);
    fwrite(&dados->unidadeMedida, sizeof(char), 1, f);
}

// Imprime um inteiro ou NULO, seguido de espaço.
static void print_inteiro(int valor) {
    if (valor == VALOR_NULO_INTEIRO)
        printf("NULO ");
    else
        printf("%d ", valor);
}

// Imprime os quatro campos de dados em uma linha.
void print_dados(const registro_dados *dados) {
    print_inteiro(dados->idPoPs);
    print_inteiro(dados->idPoPsConectado);
    print_inteiro(dados->velocidade);
    if (dados->unidadeMedida == VALOR_NULO_CHAR)
        printf("NULO\n");
    else
        printf("\"%c\"\n", dados->unidadeMedida);
}

// Lê os pares campo/valor. Só unidadeMedida vem entre aspas; os demais campos são inteiros.
chave_valor *ler_pares(int quantidade) {
    if (quantidade <= 0)
        return NULL;
    chave_valor *pares = calloc(quantidade, sizeof(chave_valor));
    if (pares == NULL)
        return NULL;

    // Cada iteração lê um campo e o valor correspondente
    for (int j = 0; j < quantidade; j++) {
        scanf("%49s", pares[j].chave);
        if (strcmp(pares[j].chave, "unidadeMedida") == 0) {
            ScanQuoteString(pares[j].valor);
        } else {
            scanf("%49s", pares[j].valor);
            if (strcmp(pares[j].valor, "NULO") == 0)
                pares[j].valor[0] = '\0';
        }
    }
    return pares;
}

// Converte o valor de um critério inteiro. String vazia representa NULO.
static long valor_inteiro(const char *valor) {
    if (valor[0] == '\0')
        return VALOR_NULO_INTEIRO;
    return strtol(valor, NULL, 10);
}

// Compara cada critério com o campo correspondente. Campo desconhecido nunca atende.
int atende_criterios(const registro_dados *dado, const chave_valor *criterios, int quantidade) {
    // Basta um critério falhar para o registro não atender
    for (int j = 0; j < quantidade; j++) {
        const char *chave = criterios[j].chave;
        const char *valor = criterios[j].valor;
        int atende;
        if (strcmp(chave, "idPoPs") == 0)
            atende = dado->idPoPs == strtol(valor, NULL, 10);
        else if (strcmp(chave, "idPoPsConectado") == 0)
            atende = dado->idPoPsConectado == valor_inteiro(valor);
        else if (strcmp(chave, "velocidade") == 0)
            atende = dado->velocidade == valor_inteiro(valor);
        else if (strcmp(chave, "unidadeMedida") == 0)
            atende = dado->unidadeMedida == (valor[0] == '\0' ? VALOR_NULO_CHAR : valor[0]);
        else
            atende = 0;
        if (!atende)
            return 0;
    }
    return 1;
}
