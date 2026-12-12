// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "entrada.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "conexoes.h"
#include "memoria.h"
#include "pops.h"

// Lê o argumento e confere que ele terminou em um separador (ou no fim da entrada)
int ler_argumento(char argumento[100]) {
    if (scanf("%99s", argumento) != 1)
        return 0;
    int separador = getchar();
    return separador == EOF ? !ferror(stdin) : isspace((unsigned char)separador) != 0;
}

// Lê um valor da entrada: entre aspas (pode ter espaços) ou até o próximo espaço
// NULO sem aspas vira string vazia. Retorna uma string alocada ou NULL em erro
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
    size_t tamanho = 0, capacidade = 0;
    char *valor = NULL;

    // Com aspas, os espaços fazem parte do valor; sem aspas, terminam o valor. O vetor sempre
    // guarda espaço para o '\0' do fim
    do {
        char *novo = reservar_vetor(valor, &capacidade, tamanho + 1, sizeof(char));
        if (novo == NULL) {
            free(valor);
            return NULL;
        }
        valor = novo;
        if (c == EOF || (aspas ? c == '"' : isspace((unsigned char)c) != 0))
            break;
        valor[tamanho++] = (char)c;
        c = getchar();
    } while (1);

    // Aspas abertas e não fechadas: a entrada está malformada
    if (aspas && c != '"') {
        free(valor);
        return NULL;
    }
    valor[tamanho] = '\0';
    if (!aspas && strcmp(valor, "NULO") == 0)
        valor[0] = '\0';
    return valor;
}

// A conversão precisa consumir o valor inteiro e caber em 32 bits
int converter_inteiro(const char *texto, int32_t *numero) {
    char *fim;
    errno = 0;
    long convertido = strtol(texto, &fim, 10);
    if (texto[0] == '\0' || *fim != '\0' || errno == ERANGE || convertido < INT32_MIN ||
        convertido > INT32_MAX)
        return 0;
    *numero = (int32_t)convertido;
    return 1;
}

// Lê o próximo valor da entrada e o converte para inteiro de 32 bits
int ler_inteiro(int32_t *valor) {
    char *texto = ler_valor();
    if (texto == NULL)
        return 0;
    int ok = converter_inteiro(texto, valor);
    free(texto);
    return ok;
}

// Uma quantidade é um inteiro que não pode ser negativo
int ler_quantidade(int *quantidade) {
    int32_t numero;
    if (!ler_inteiro(&numero) || numero < 0)
        return 0;
    *quantidade = (int)numero;
    return 1;
}

// Aceita NULL, o que simplifica a limpeza nos caminhos de erro
void destroi_campos(campo_valor *campos, int quantidade) {
    if (campos == NULL)
        return;
    // Cada par tem as duas strings alocadas por ler_valor
    for (int i = 0; i < quantidade; i++) {
        free(campos[i].chave);
        free(campos[i].valor);
    }
    free(campos);
}

// A mesma leitura serve para busca, remoção e atualização, nos dois arquivos de dados
int ler_campos(campo_valor **campos, int *quantidade) {
    *campos = NULL;
    if (!ler_quantidade(quantidade))
        return 0;
    if (*quantidade == 0)
        return 1;
    // O calloc deixa os ponteiros nulos, então a liberação é segura mesmo se a leitura falhar
    *campos = calloc((size_t)*quantidade, sizeof(campo_valor));
    if (*campos == NULL)
        return 0;

    // Cada iteração lê um nome de campo e o seu valor
    for (int i = 0; i < *quantidade; i++) {
        (*campos)[i].chave = ler_valor();
        (*campos)[i].valor = ler_valor();
        if ((*campos)[i].chave == NULL || (*campos)[i].valor == NULL) {
            destroi_campos(*campos, *quantidade);
            *campos = NULL;
            return 0;
        }
    }
    return 1;
}

// Converte um valor inteiro de conexão: string vazia (NULO) vira -1. Retorna 0 se for inválido
static int inteiro_ou_nulo(const char *valor, int *numero) {
    int32_t convertido = VALOR_NULO_INTEIRO;
    if (valor[0] != '\0' && !converter_inteiro(valor, &convertido))
        return 0;
    *numero = (int)convertido;
    return 1;
}

// Lê os quatro valores e só depois converte: NULO vale para qualquer campo
int ler_insercao_conexao(registro_dados *dado) {
    // Ordem da entrada: idPoPs, idPoPsConectado, velocidade e unidadeMedida (entre aspas)
    char *valores[4];
    int ok = 1;
    for (int i = 0; i < 4; i++) {
        valores[i] = ok ? ler_valor() : NULL;
        ok = ok && valores[i] != NULL;
    }

    // Registro novo: os campos de controle são definidos aqui; o encadeamento só é usado
    // depois de uma remoção
    if (ok) {
        dado->removido = REGISTRO_ATIVO;
        dado->encadeamentoPilha = -1;
        dado->unidadeMedida = valores[3][0] == '\0' ? VALOR_NULO_CHAR : valores[3][0];
        ok = inteiro_ou_nulo(valores[0], &dado->idPoPs) &&
             inteiro_ou_nulo(valores[1], &dado->idPoPsConectado) &&
             inteiro_ou_nulo(valores[2], &dado->velocidade) && strlen(valores[3]) <= 1;
    }
    for (int i = 0; i < 4; i++)
        free(valores[i]);
    return ok;
}

// '|' é o delimitador dos nomes no arquivo, então não pode aparecer dentro de um nome
static int nome_valido(const char *nome) {
    return strchr(nome, '|') == NULL;
}

// Os campos de controle (removido, encadeamento e tamanho) são definidos na inserção, em
// inserir_registro_pops, e não aqui
int ler_insercao_pops(dados_pops *dado) {
    // Ordem da entrada: idPoPs, nomePoPs, nomePais, siglaPais
    char *id = ler_valor();
    dado->nomePoPs = ler_valor();
    dado->nomePais = ler_valor();
    char *sigla = ler_valor();
    int resultado = ENTRADA_ERRO;
    if (id != NULL && dado->nomePoPs != NULL && dado->nomePais != NULL && sigla != NULL) {
        // idPoPs é a chave primária e não pode ser nulo
        resultado = converter_inteiro(id, &dado->idPoPs) && nome_valido(dado->nomePoPs) &&
                            nome_valido(dado->nomePais) && strlen(sigla) <= 2
                        ? ENTRADA_OK
                        : ENTRADA_INVALIDA;
        preencher_sigla_pops(dado->siglaPais, sigla);
    }
    free(id);
    free(sigla);
    if (resultado != ENTRADA_OK)
        destroi_dados_pops(dado);
    return resultado;
}

// Troca a string só depois que a memória da nova foi reservada
static int trocar_nome(char **nome, const char *valor) {
    char *novo = copiar_texto(valor);
    if (novo == NULL)
        return 0;
    free(*nome);
    *nome = novo;
    return 1;
}

// Altera só o registro em memória; quem chama decide onde regravá-lo
int atualizar_campos_pops(dados_pops *dado, const campo_valor *campos, int quantidade) {
    // Aplica os campos na ordem da entrada: se um campo se repetir, vale o último
    for (int i = 0; i < quantidade; i++) {
        const char *chave = campos[i].chave, *valor = campos[i].valor;
        if (strcmp(chave, "idPoPs") == 0) {
            // Um id nulo ou que não é inteiro não é gravado: converter_inteiro só altera o
            // campo quando a conversão dá certo
            converter_inteiro(valor, &dado->idPoPs);
        } else if (strcmp(chave, "nomePoPs") == 0 && nome_valido(valor)) {
            if (!trocar_nome(&dado->nomePoPs, valor))
                return 0;
        } else if (strcmp(chave, "nomePais") == 0 && nome_valido(valor)) {
            if (!trocar_nome(&dado->nomePais, valor))
                return 0;
        } else if (strcmp(chave, "siglaPais") == 0 && strlen(valor) <= 2) {
            preencher_sigla_pops(dado->siglaPais, valor);
        }
    }
    return 1;
}

// O número da consulta é lido e descartado: ele só indica a vez da consulta
int ler_consulta(int32_t ids[], int quantidade) {
    int32_t numero;
    if (!ler_inteiro(&numero))
        return 0;
    // Lê os idPoPs da linha, na ordem da entrada
    for (int i = 0; i < quantidade; i++) {
        if (!ler_inteiro(&ids[i]))
            return 0;
    }
    return 1;
}

// Não se usa strtok porque ele juntaria vírgulas seguidas e perderia os campos vazios
int separar_campos_csv(char *linha, char *campos[], int max) {
    linha[strcspn(linha, "\r\n")] = '\0';
    if (linha[strspn(linha, " \t")] == '\0')
        return 0;
    int n = 0;
    campos[n++] = linha;
    // Cada vírgula encerra um campo e o próximo começa logo depois dela
    for (char *p = linha; *p != '\0' && n < max; p++) {
        if (*p == ',') {
            *p = '\0';
            campos[n++] = p + 1;
        }
    }
    // Campo só com espaços representa um valor nulo
    for (int i = 0; i < n; i++) {
        if (campos[i][strspn(campos[i], " \t")] == '\0')
            campos[i][0] = '\0';
    }
    return n;
}
