/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "entrada.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "pops.h"

// Bloco de crescimento das strings lidas da entrada
#define BLOCO_VALOR 64

// Lê o argumento e confere que ele terminou em um separador (ou no fim da entrada).
int ler_argumento(char argumento[100]) {
    if (scanf("%99s", argumento) != 1)
        return 0;
    int separador = getchar();
    return separador == EOF ? !ferror(stdin) : isspace((unsigned char)separador) != 0;
}

// Lê um valor da entrada: entre aspas (pode ter espaços) ou até o próximo espaço.
// NULO sem aspas vira string vazia. Retorna uma string alocada ou NULL em erro.
static char *ler_valor(void) {
    int c;
    // Pula os separadores antes do valor
    do {
        c = getchar();
    } while (c != EOF && isspace((unsigned char)c));
    if (c == EOF)
        return NULL;

    int aspas = c == '"';
    if (aspas)
        c = getchar();
    size_t tamanho = 0, capacidade = BLOCO_VALOR;
    char *valor = malloc(capacidade);
    if (valor == NULL)
        return NULL;

    // Com aspas, os espaços fazem parte do valor; sem aspas, terminam o valor
    while (c != EOF && (aspas ? c != '"' : !isspace((unsigned char)c))) {
        if (tamanho + 1 == capacidade) {
            char *novo = realloc(valor, capacidade + BLOCO_VALOR);
            if (novo == NULL) {
                free(valor);
                return NULL;
            }
            valor = novo;
            capacidade += BLOCO_VALOR;
        }
        valor[tamanho++] = (char)c;
        c = getchar();
    }
    if (aspas && c != '"') {
        free(valor);
        return NULL;
    }
    valor[tamanho] = '\0';
    if (!aspas && strcmp(valor, "NULO") == 0)
        valor[0] = '\0';
    return valor;
}

// A conversão precisa consumir o valor inteiro: "12abc" não é aceito como 12.
static int converter_inteiro(const char *valor, int32_t *numero) {
    char *fim;
    errno = 0;
    long convertido = strtol(valor, &fim, 10);
    if (valor[0] == '\0' || *fim != '\0' || errno == ERANGE || convertido < INT32_MIN ||
        convertido > INT32_MAX)
        return 0;
    *numero = (int32_t)convertido;
    return 1;
}

int ler_quantidade(int *quantidade) {
    char *valor = ler_valor();
    if (valor == NULL)
        return 0;
    int32_t numero;
    int ok = converter_inteiro(valor, &numero) && numero >= 0;
    free(valor);
    if (ok)
        *quantidade = (int)numero;
    return ok;
}

int ler_inteiro(int32_t *valor) {
    char *texto = ler_valor();
    if (texto == NULL)
        return 0;
    int ok = converter_inteiro(texto, valor);
    free(texto);
    return ok;
}

// Confere o nome do campo e o formato do valor antes de usá-lo como critério ou atualização.
static int validar_campo(const char *chave, const char *valor) {
    if (strcmp(chave, "idPoPs") == 0) {
        int32_t id;
        return converter_inteiro(valor, &id) && id != -1;
    }
    if (strcmp(chave, "siglaPais") == 0)
        return valor[0] == '\0' || strlen(valor) == 2;
    if (strcmp(chave, "nomePoPs") == 0 || strcmp(chave, "nomePais") == 0)
        return strchr(valor, '|') == NULL; // '|' é o delimitador no arquivo
    return 0;
}

void destroi_criterios_pops(criterio_pops *criterios, int quantidade) {
    if (criterios == NULL)
        return;
    for (int i = 0; i < quantidade; i++) {
        free(criterios[i].chave);
        free(criterios[i].valor);
    }
    free(criterios);
}

// A mesma leitura serve para busca, remoção e atualização.
int ler_criterios_pops(criterio_pops **criterios, int *quantidade) {
    *criterios = NULL;
    if (!ler_quantidade(quantidade) || *quantidade <= 0)
        return 0;
    // O calloc deixa os ponteiros nulos, então a liberação é segura mesmo se a leitura falhar
    *criterios = calloc((size_t)*quantidade, sizeof(criterio_pops));
    if (*criterios == NULL)
        return 0;

    // Cada iteração lê um par campo/valor e valida o par
    for (int i = 0; i < *quantidade; i++) {
        (*criterios)[i].chave = ler_valor();
        (*criterios)[i].valor = ler_valor();
        if ((*criterios)[i].chave == NULL || (*criterios)[i].valor == NULL ||
            !validar_campo((*criterios)[i].chave, (*criterios)[i].valor)) {
            destroi_criterios_pops(*criterios, *quantidade);
            *criterios = NULL;
            return 0;
        }
    }
    return 1;
}

// A sigla nula ocupa dois '$' no disco.
static void copiar_sigla(char sigla[3], const char *valor) {
    sigla[0] = valor[0] == '\0' ? '$' : valor[0];
    sigla[1] = valor[0] == '\0' ? '$' : valor[1];
    sigla[2] = '\0';
}

int ler_insercao_pops(dados_pops *dado) {
    // Ordem da entrada: idPoPs, nomePoPs, nomePais, siglaPais
    char *id = ler_valor();
    dado->nomePoPs = ler_valor();
    dado->nomePais = ler_valor();
    char *sigla = ler_valor();
    int ok = id != NULL && dado->nomePoPs != NULL && dado->nomePais != NULL && sigla != NULL &&
             validar_campo("idPoPs", id) && validar_campo("nomePoPs", dado->nomePoPs) &&
             validar_campo("nomePais", dado->nomePais) && validar_campo("siglaPais", sigla);
    if (ok) {
        converter_inteiro(id, &dado->idPoPs);
        copiar_sigla(dado->siglaPais, sigla);
        dado->removido = REGISTRO_ATIVO;
        dado->encadeamentoLista = -1;
        dado->tamanhoRegistro = tamanho_dados_pops(dado);
    }
    free(id);
    free(sigla);
    if (!ok)
        destroi_dados_pops(dado);
    return ok;
}

// Troca a string só depois que a memória da nova foi reservada.
static int trocar_nome(char **nome, const char *valor) {
    char *novo = malloc(strlen(valor) + 1);
    if (novo == NULL)
        return 0;
    strcpy(novo, valor);
    free(*nome);
    *nome = novo;
    return 1;
}

int atualizar_campos_pops(dados_pops *dado, const criterio_pops *campos, int quantidade) {
    // Aplica os campos na ordem da entrada: se um campo se repetir, vale o último
    for (int i = 0; i < quantidade; i++) {
        const char *chave = campos[i].chave, *valor = campos[i].valor;
        if (strcmp(chave, "idPoPs") == 0) {
            if (!converter_inteiro(valor, &dado->idPoPs))
                return 0;
        } else if (strcmp(chave, "nomePoPs") == 0) {
            if (!trocar_nome(&dado->nomePoPs, valor))
                return 0;
        } else if (strcmp(chave, "nomePais") == 0) {
            if (!trocar_nome(&dado->nomePais, valor))
                return 0;
        } else if (strcmp(chave, "siglaPais") == 0) {
            copiar_sigla(dado->siglaPais, valor);
        }
    }
    return 1;
}
