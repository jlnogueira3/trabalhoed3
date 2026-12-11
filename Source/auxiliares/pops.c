/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "pops.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"

// Bloco de crescimento das strings lidas do disco
#define BLOCO_NOME 64

// Valores da especificação para um arquivo novo. Só é usada quando o arquivo é criado
// (funcionalidades 8 e 15).
void inicializar_cabecalho_pops(cabecalho_pops *cabecalho) {
    cabecalho->status = STATUS_INCONSISTENTE; // arquivo em construção
    cabecalho->topoLista = -1;
    cabecalho->proxByteOffset = CABECALHO_POPS;
    cabecalho->nroRegRem = 0;
    cabecalho->nroPoPs = 0;
}

// Lê o cabeçalho a partir da posição corrente (byte 0, logo após o fopen).
int leitura_cabecalho_pops(FILE *f, cabecalho_pops *cabecalho) {
    // Primeiro só o status: se o arquivo estiver inconsistente, os demais campos não são lidos
    if (!ler_status(f))
        return 0;
    cabecalho->status = STATUS_CONSISTENTE;

    // Arquivo consistente: lê o restante do cabeçalho, na ordem do disco
    return fread(&cabecalho->topoLista, sizeof(int64_t), 1, f) == 1 &&
           fread(&cabecalho->proxByteOffset, sizeof(int64_t), 1, f) == 1 &&
           fread(&cabecalho->nroRegRem, sizeof(int32_t), 1, f) == 1 &&
           fread(&cabecalho->nroPoPs, sizeof(int32_t), 1, f) == 1;
}

// Os campos são gravados um a um, para não levar o preenchimento da struct para o arquivo.
int escrever_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho) {
    return fwrite(&cabecalho->status, sizeof(char), 1, f) == 1 &&
           fwrite(&cabecalho->topoLista, sizeof(int64_t), 1, f) == 1 &&
           fwrite(&cabecalho->proxByteOffset, sizeof(int64_t), 1, f) == 1 &&
           fwrite(&cabecalho->nroRegRem, sizeof(int32_t), 1, f) == 1 &&
           fwrite(&cabecalho->nroPoPs, sizeof(int32_t), 1, f) == 1;
}

// O cabeçalho fica no byte 0: volta ao início, regrava e força a gravação no disco.
int salvar_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho) {
    return fseek(f, 0, SEEK_SET) == 0 && escrever_cabecalho_pops(f, cabecalho) && fflush(f) == 0;
}

// Acesso direto a um byte offset (índice, lista de removidos ou regravação de um registro).
int posicionar_pops(FILE *f, int64_t pos) {
    return pos >= 0 && fseek(f, (long)pos, SEEK_SET) == 0;
}

// Lê uma string terminada por '|'. 'restante' limita a leitura ao espaço do registro, para que
// uma string sem delimitador não avance sobre o registro seguinte.
static char *ler_nome_pops(FILE *f, int32_t *restante) {
    size_t tamanho = 0, capacidade = BLOCO_NOME;
    char *nome = malloc(capacidade);
    if (nome == NULL)
        return NULL;

    // Lê um caractere por vez até o delimitador; o vetor cresce em blocos quando enche
    while (*restante > 0) {
        int c = fgetc(f);
        (*restante)--;
        if (c == EOF)
            break;
        if (c == '|') {
            nome[tamanho] = '\0';
            return nome;
        }
        if (tamanho + 1 == capacidade) {
            char *novo = realloc(nome, capacidade + BLOCO_NOME);
            if (novo == NULL)
                break;
            nome = novo;
            capacidade += BLOCO_NOME;
        }
        nome[tamanho++] = (char)c;
    }
    free(nome);
    return NULL;
}

// Libera os nomes e zera os ponteiros, evitando liberação dupla.
void destroi_dados_pops(dados_pops *dado) {
    free(dado->nomePoPs);
    free(dado->nomePais);
    dado->nomePoPs = NULL;
    dado->nomePais = NULL;
}

// Lê o registro da posição corrente. O cursor só é movido com fseek para pular bytes que não
// são lidos: o conteúdo de um removido ou a sobra de lixo de um ativo.
int ler_proximo_pops(FILE *f, dados_pops *dado) {
    // Os ponteiros começam nulos para que a liberação seja segura em qualquer caso de erro
    dado->nomePoPs = NULL;
    dado->nomePais = NULL;

    // removido e tamanhoRegistro são lidos em qualquer registro: o tamanho diz onde está o próximo
    if (fread(&dado->removido, sizeof(char), 1, f) != 1 ||
        fread(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) != 1)
        return 0;
    if ((dado->removido != REGISTRO_ATIVO && dado->removido != REGISTRO_REMOVIDO) ||
        dado->tamanhoRegistro < REGISTRO_POPS_MINIMO)
        return 0;

    // Registro removido: o conteúdo não é lido, os bytes restantes são pulados
    if (dado->removido == REGISTRO_REMOVIDO)
        return fseek(f, dado->tamanhoRegistro - OFFSET_ENCADEAMENTO_POPS, SEEK_CUR) == 0;

    // Registro ativo: campos fixos e depois os dois nomes, na ordem do disco
    if (fread(&dado->encadeamentoLista, sizeof(int64_t), 1, f) != 1 ||
        fread(&dado->idPoPs, sizeof(int32_t), 1, f) != 1 ||
        fread(dado->siglaPais, sizeof(char), 2, f) != 2)
        return 0;
    dado->siglaPais[2] = '\0';
    int32_t restante = dado->tamanhoRegistro - TAM_FIXO_ATE_NOMES_POPS;
    dado->nomePoPs = ler_nome_pops(f, &restante);
    if (dado->nomePoPs != NULL)
        dado->nomePais = ler_nome_pops(f, &restante);
    if (dado->nomePais == NULL) {
        destroi_dados_pops(dado);
        return 0;
    }

    // Se o registro ocupa um espaço reaproveitado maior que ele (Worst Fit), o fim do espaço é
    // lixo '$'. Esse é o único caso em que um registro ativo precisa de fseek para o próximo.
    if (restante > 0 && fseek(f, restante, SEEK_CUR) != 0) {
        destroi_dados_pops(dado);
        return 0;
    }
    return 1;
}

// Acesso direto: posiciona no byte offset e lê o registro.
int ler_registro_pops(FILE *f, int64_t pos, dados_pops *dado) {
    if (!posicionar_pops(f, pos)) {
        dado->nomePoPs = NULL;
        dado->nomePais = NULL;
        return 0;
    }
    return ler_proximo_pops(f, dado);
}

// Lê só os campos de controle do registro em pos (usada na lista de removidos).
int ler_controle_pops(FILE *f, int64_t pos, dados_pops *dado) {
    return posicionar_pops(f, pos) && fread(&dado->removido, sizeof(char), 1, f) == 1 &&
           fread(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) == 1 &&
           fread(&dado->encadeamentoLista, sizeof(int64_t), 1, f) == 1;
}

// Espaço usado: parte fixa mínima (com os dois '|') mais o tamanho dos nomes.
int32_t tamanho_dados_pops(const dados_pops *dado) {
    return (int32_t)(REGISTRO_POPS_MINIMO + strlen(dado->nomePoPs) + strlen(dado->nomePais));
}

// Grava o lixo em blocos de um buffer cheio de '$', em vez de um byte por vez.
int escrever_lixo_pops(FILE *f, int32_t quantidade) {
    char lixo[BLOCO_NOME];
    memset(lixo, '$', sizeof(lixo));
    // Cada iteração grava no máximo um bloco do buffer
    while (quantidade > 0) {
        size_t parte = quantidade < BLOCO_NOME ? (size_t)quantidade : sizeof(lixo);
        if (fwrite(lixo, sizeof(char), parte, f) != parte)
            return 0;
        quantidade -= (int32_t)parte;
    }
    return 1;
}

// Grava o registro na posição corrente. Se ele ocupa um espaço maior (reaproveitado), a sobra
// recebe '$' e o tamanhoRegistro continua sendo o do espaço.
int escrever_registro_pops(FILE *f, const dados_pops *dado) {
    char delimitador = '|';
    size_t nome = strlen(dado->nomePoPs), pais = strlen(dado->nomePais);
    int32_t usado = tamanho_dados_pops(dado);
    if (usado > dado->tamanhoRegistro)
        return 0;
    return fwrite(&dado->removido, sizeof(char), 1, f) == 1 &&
           fwrite(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) == 1 &&
           fwrite(&dado->encadeamentoLista, sizeof(int64_t), 1, f) == 1 &&
           fwrite(&dado->idPoPs, sizeof(int32_t), 1, f) == 1 &&
           fwrite(dado->siglaPais, sizeof(char), 2, f) == 2 &&
           fwrite(dado->nomePoPs, sizeof(char), nome, f) == nome &&
           fwrite(&delimitador, sizeof(char), 1, f) == 1 &&
           fwrite(dado->nomePais, sizeof(char), pais, f) == pais &&
           fwrite(&delimitador, sizeof(char), 1, f) == 1 &&
           escrever_lixo_pops(f, dado->tamanhoRegistro - usado);
}

// Campos vazios (nomes) ou "$$" (sigla) são valores nulos.
void imprimir_campos_pops(const dados_pops *dado) {
    printf("%d %s %s %s", (int)dado->idPoPs, dado->nomePoPs[0] == '\0' ? "NULO" : dado->nomePoPs,
           dado->nomePais[0] == '\0' ? "NULO" : dado->nomePais,
           strcmp(dado->siglaPais, "$$") == 0 ? "NULO" : dado->siglaPais);
}

// Uma linha por registro.
void print_dados_pops(const dados_pops *dado) {
    imprimir_campos_pops(dado);
    putchar('\n');
}

// Compara cada critério com o campo correspondente. Campo desconhecido nunca atende.
int atende_criterios_pops(const dados_pops *dado, const criterio_pops *criterios, int quantidade) {
    // Basta um critério falhar para o registro não atender
    for (int i = 0; i < quantidade; i++) {
        const char *chave = criterios[i].chave, *valor = criterios[i].valor;
        int atende;
        if (strcmp(chave, "idPoPs") == 0)
            atende = dado->idPoPs == strtol(valor, NULL, 10);
        else if (strcmp(chave, "nomePoPs") == 0)
            atende = strcmp(dado->nomePoPs, valor) == 0;
        else if (strcmp(chave, "nomePais") == 0)
            atende = strcmp(dado->nomePais, valor) == 0;
        else if (strcmp(chave, "siglaPais") == 0)
            atende = strcmp(dado->siglaPais, valor[0] == '\0' ? "$$" : valor) == 0;
        else
            atende = 0;
        if (!atende)
            return 0;
    }
    return 1;
}
