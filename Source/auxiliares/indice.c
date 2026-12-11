/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "indice.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "pops.h"

// O vetor do índice cresce em blocos fixos de entradas
#define BLOCO_INDICE 64

// Lê o status e depois as entradas (idPoPs de 4 bytes e byteoffset de 8 bytes) até o fim.
int carregar_indice_pops(FILE *fi, indice_pops *indice) {
    indice->entradas = NULL;
    indice->quantidade = 0;
    indice->capacidade = 0;
    if (!ler_status(fi))
        return 0;

    // O arquivo de índice não guarda a quantidade de entradas: a leitura vai até o fim do arquivo.
    // As entradas já estão em ordem no disco, então cada uma é colocada no fim do vetor.
    entrada_indice_pops entrada;
    size_t lidos;
    while ((lidos = fread(&entrada.idPoPs, 1, sizeof(int32_t), fi)) > 0) {
        // Uma entrada incompleta indica arquivo truncado
        if (lidos != sizeof(int32_t) || fread(&entrada.byteoffset, sizeof(int64_t), 1, fi) != 1)
            return 0;
        if (indice->quantidade == indice->capacidade) {
            size_t capacidade = indice->capacidade + BLOCO_INDICE;
            entrada_indice_pops *novo = realloc(indice->entradas, capacidade * sizeof(*novo));
            if (novo == NULL)
                return 0;
            indice->entradas = novo;
            indice->capacidade = capacidade;
        }
        indice->entradas[indice->quantidade++] = entrada;
    }
    // O laço termina no fim do arquivo ou em erro de leitura
    return !ferror(fi);
}

// Grava status '0', as entradas em ordem e, por último, o status '1'.
int escrever_indice_pops(FILE *fi, const indice_pops *indice) {
    char status = STATUS_INCONSISTENTE;
    if (fwrite(&status, sizeof(char), 1, fi) != 1)
        return 0;
    // Escrita sequencial: o cursor avança uma entrada a cada iteração
    for (size_t i = 0; i < indice->quantidade; i++) {
        if (fwrite(&indice->entradas[i].idPoPs, sizeof(int32_t), 1, fi) != 1 ||
            fwrite(&indice->entradas[i].byteoffset, sizeof(int64_t), 1, fi) != 1)
            return 0;
    }
    return fflush(fi) == 0 && marcar_status(fi, STATUS_CONSISTENTE);
}

// Busca binária no vetor ordenado. O intervalo [inicio, fim) é o que ainda pode conter o id.
int buscar_indice_pops(const indice_pops *indice, int32_t id, size_t *posicao) {
    size_t inicio = 0, fim = indice->quantidade;
    // A cada iteração, metade do intervalo é descartada
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        int32_t id_meio = indice->entradas[meio].idPoPs;
        if (id_meio == id) {
            *posicao = meio;
            return 1;
        }
        if (id_meio < id)
            inicio = meio + 1;
        else
            fim = meio;
    }
    // Não achou: inicio é a posição onde o id manteria o vetor ordenado
    *posicao = inicio;
    return 0;
}

// Abre espaço na posição certa (achada pela busca binária) deslocando as entradas maiores.
int inserir_indice_pops(indice_pops *indice, int32_t id, int64_t byteoffset) {
    if (indice->quantidade == indice->capacidade) {
        size_t capacidade = indice->capacidade + BLOCO_INDICE;
        entrada_indice_pops *novo = realloc(indice->entradas, capacidade * sizeof(*novo));
        if (novo == NULL)
            return 0;
        indice->entradas = novo;
        indice->capacidade = capacidade;
    }
    size_t posicao;
    buscar_indice_pops(indice, id, &posicao);
    memmove(&indice->entradas[posicao + 1], &indice->entradas[posicao],
            (indice->quantidade - posicao) * sizeof(entrada_indice_pops));
    indice->entradas[posicao].idPoPs = id;
    indice->entradas[posicao].byteoffset = byteoffset;
    indice->quantidade++;
    return 1;
}

// Fecha o buraco da entrada removida deslocando as entradas maiores.
int remover_indice_pops(indice_pops *indice, int32_t id) {
    size_t posicao;
    if (!buscar_indice_pops(indice, id, &posicao))
        return 0;
    memmove(&indice->entradas[posicao], &indice->entradas[posicao + 1],
            (indice->quantidade - posicao - 1) * sizeof(entrada_indice_pops));
    indice->quantidade--;
    return 1;
}

void liberar_indice_pops(indice_pops *indice) {
    free(indice->entradas);
    indice->entradas = NULL;
    indice->quantidade = 0;
    indice->capacidade = 0;
}

// Acrescenta um byte offset ao vetor de resultados. Retorna 0 se faltar memória.
static int guardar_posicao(int64_t **posicoes, size_t *encontrados, size_t *capacidade,
                           int64_t pos) {
    if (*encontrados == *capacidade) {
        size_t nova = *capacidade + BLOCO_INDICE;
        int64_t *novo = realloc(*posicoes, nova * sizeof(int64_t));
        if (novo == NULL)
            return 0;
        *posicoes = novo;
        *capacidade = nova;
    }
    (*posicoes)[(*encontrados)++] = pos;
    return 1;
}

// Guarda só os byte offsets: as funcionalidades 12 e 14 alteram o arquivo depois da busca, e
// assim um registro realocado mais adiante não é visitado duas vezes.
int buscar_registros_pops(FILE *f, const cabecalho_pops *cabecalho, const indice_pops *indice,
                          const criterio_pops *criterios, int quantidade, int64_t **posicoes,
                          size_t *encontrados) {
    *posicoes = NULL;
    *encontrados = 0;
    size_t capacidade = 0;
    dados_pops dado;

    // Procura o idPoPs entre todos os critérios antes de ler qualquer registro
    int campo_id = -1;
    for (int i = 0; i < quantidade && campo_id == -1; i++) {
        if (strcmp(criterios[i].chave, "idPoPs") == 0)
            campo_id = i;
    }

    // Com idPoPs: busca binária no índice e leitura de um único registro pelo byte offset.
    // Como o id é único, os demais critérios só são conferidos nesse registro.
    if (campo_id != -1) {
        size_t entrada;
        int32_t id = (int32_t)strtol(criterios[campo_id].valor, NULL, 10);
        if (!buscar_indice_pops(indice, id, &entrada))
            return 1; // o id não existe: nenhum registro atende
        int64_t pos = indice->entradas[entrada].byteoffset;
        if (!ler_registro_pops(f, pos, &dado))
            return 0;
        int atende = atende_criterios_pops(&dado, criterios, quantidade);
        destroi_dados_pops(&dado);
        return !atende || guardar_posicao(posicoes, encontrados, &capacidade, pos);
    }

    // Sem idPoPs: percorre o arquivo do primeiro registro até proxByteOffset.
    // O fseek inicial é necessário porque o cursor pode estar em qualquer lugar após uma alteração.
    int64_t pos = CABECALHO_POPS;
    if (!posicionar_pops(f, pos))
        return 0;
    while (pos < cabecalho->proxByteOffset) {
        if (!ler_proximo_pops(f, &dado))
            goto falha;
        int atende = dado.removido == REGISTRO_ATIVO &&
                     atende_criterios_pops(&dado, criterios, quantidade);
        destroi_dados_pops(&dado);
        if (atende && !guardar_posicao(posicoes, encontrados, &capacidade, pos))
            goto falha;
        pos += dado.tamanhoRegistro;
    }
    return 1;

falha:
    free(*posicoes);
    *posicoes = NULL;
    *encontrados = 0;
    return 0;
}

// Abre os dois arquivos para alteração e só marca o status '0' depois que ambos foram lidos.
int iniciar_alteracao_pops(const char *binario, const char *nome_indice, FILE **f, FILE **fi,
                           cabecalho_pops *cabecalho, indice_pops *indice) {
    indice->entradas = NULL;
    indice->quantidade = 0;
    *fi = NULL;
    *f = fopen(binario, "rb+");
    if (*f == NULL || !leitura_cabecalho_pops(*f, cabecalho))
        return 0;
    *fi = fopen(nome_indice, "rb+");
    if (*fi == NULL || !carregar_indice_pops(*fi, indice))
        return 0;
    return marcar_status(*f, STATUS_INCONSISTENTE) && marcar_status(*fi, STATUS_INCONSISTENTE);
}

// O índice em memória já está ordenado: basta regravá-lo do início ao fim.
int concluir_alteracao_pops(FILE *f, FILE **fi, const char *nome_indice, cabecalho_pops *cabecalho,
                            const indice_pops *indice) {
    // freopen com wb zera o arquivo de índice, pois uma remoção deixa o índice menor
    *fi = freopen(nome_indice, "wb", *fi);
    if (*fi == NULL || !escrever_indice_pops(*fi, indice))
        return 0;
    // O status '1' do arquivo de dados é a última alteração
    cabecalho->status = STATUS_CONSISTENTE;
    return salvar_cabecalho_pops(f, cabecalho);
}
