// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "indice/indice.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "entrada.h"
#include "fornecidas.h"
#include "memoria.h"
#include "pops/pops.h"

// Lê o status e depois as entradas (idPoPs de 4 bytes e byteoffset de 8 bytes) até o fim
int carregar_indice_pops(FILE *fi, indice_pops *indice) {
    indice->entradas = NULL;
    indice->quantidade = 0;
    indice->capacidade = 0;
    indice->quantidade_lida = 0;
    if (!ler_status(fi))
        return 0;

    // O arquivo de índice não guarda a quantidade de entradas: a leitura vai até o fim do arquivo
    // As entradas já estão em ordem no disco, então cada uma é colocada no fim do vetor
    entrada_indice_pops entrada;
    size_t lidos;
    while ((lidos = fread(&entrada.idPoPs, 1, sizeof(int32_t), fi)) > 0) {
        // Uma entrada incompleta indica arquivo truncado
        if (lidos != sizeof(int32_t) || fread(&entrada.byteoffset, sizeof(int64_t), 1, fi) != 1)
            return 0;
        entrada_indice_pops *novo = reservar_vetor(indice->entradas, &indice->capacidade,
                                                   indice->quantidade + 1, sizeof(*novo));
        if (novo == NULL)
            return 0;
        indice->entradas = novo;
        indice->entradas[indice->quantidade++] = entrada;
    }
    indice->quantidade_lida = indice->quantidade;
    // O laço termina no fim do arquivo ou em erro de leitura
    return !ferror(fi);
}

// Grava status '0', as entradas em ordem e, por último, o status '1'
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

// Busca binária no vetor ordenado. O intervalo [inicio, fim) é o que ainda pode conter o id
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

// Abre espaço na posição certa (achada pela busca binária) deslocando as entradas maiores
int inserir_indice_pops(indice_pops *indice, int32_t id, int64_t byteoffset) {
    entrada_indice_pops *novo = reservar_vetor(indice->entradas, &indice->capacidade,
                                               indice->quantidade + 1, sizeof(*novo));
    if (novo == NULL)
        return 0;
    indice->entradas = novo;
    size_t posicao;
    buscar_indice_pops(indice, id, &posicao);
    memmove(&indice->entradas[posicao + 1], &indice->entradas[posicao],
            (indice->quantidade - posicao) * sizeof(entrada_indice_pops));
    indice->entradas[posicao].idPoPs = id;
    indice->entradas[posicao].byteoffset = byteoffset;
    indice->quantidade++;
    return 1;
}

// Fecha o buraco da entrada removida deslocando as entradas maiores
int remover_indice_pops(indice_pops *indice, int32_t id) {
    size_t posicao;
    if (!buscar_indice_pops(indice, id, &posicao))
        return 0;
    memmove(&indice->entradas[posicao], &indice->entradas[posicao + 1],
            (indice->quantidade - posicao - 1) * sizeof(entrada_indice_pops));
    indice->quantidade--;
    return 1;
}

// Libera o vetor e zera os contadores, evitando liberação dupla
void liberar_indice_pops(indice_pops *indice) {
    free(indice->entradas);
    indice->entradas = NULL;
    indice->quantidade = 0;
    indice->capacidade = 0;
}

// O idPoPs é procurado entre todos os critérios antes de qualquer leitura do arquivo de dados
int iniciar_busca_pops(busca_pops *busca, FILE *f, const cabecalho_pops *cabecalho,
                       const indice_pops *indice, const campo_valor *criterios, int quantidade,
                       int cursor_no_inicio) {
    busca->f = f;
    busca->criterios = criterios;
    busca->quantidade = quantidade;
    busca->por_indice = 0;
    busca->pos_indice = -1;
    for (int i = 0; i < quantidade && !busca->por_indice; i++) {
        if (strcmp(criterios[i].chave, "idPoPs") != 0)
            continue;
        // Com idPoPs: busca binária no índice em memória. Como o id é chave primária, no máximo
        // um registro é lido. Um id NULO ou ausente do índice não acha nada
        busca->por_indice = 1;
        int32_t id;
        size_t entrada;
        if (converter_inteiro(criterios[i].valor, &id) && buscar_indice_pops(indice, id, &entrada))
            busca->pos_indice = indice->entradas[entrada].byteoffset;
    }
    if (busca->por_indice)
        return 1;

    // Sem idPoPs: varredura sequencial. O fseek só é feito se o cursor não estiver no primeiro
    // registro (depois de outra busca ou de uma alteração)
    iniciar_leitor_pops(&busca->leitor, f, cabecalho);
    return cursor_no_inicio || posicionar_pops(f, CABECALHO_POPS);
}

// Entrega um registro por chamada: pelo índice (no máximo um) ou pela varredura sequencial
int proximo_encontrado_pops(busca_pops *busca, dados_pops *dado, int64_t *pos) {
    // Pelo índice: acesso direto ao byte offset e conferência dos demais critérios
    if (busca->por_indice) {
        if (busca->pos_indice == -1)
            return LEITOR_FIM;
        *pos = busca->pos_indice;
        busca->pos_indice = -1; // a próxima chamada encerra a busca
        if (!ler_registro_pops(busca->f, *pos, dado))
            return LEITOR_ERRO;
        // Um índice desatualizado pode apontar para um registro removido: não é resultado
        if (dado->removido == REGISTRO_ATIVO &&
            atende_criterios_pops(dado, busca->criterios, busca->quantidade))
            return LEITOR_DADO;
        destroi_dados_pops(dado);
        return LEITOR_FIM;
    }

    // Sequencial: lê os registros ativos até achar um que atenda a todos os critérios
    int estado;
    while ((estado = proximo_pop(&busca->leitor, dado, pos)) == LEITOR_DADO) {
        if (atende_criterios_pops(dado, busca->criterios, busca->quantidade))
            return LEITOR_DADO;
        destroi_dados_pops(dado);
    }
    return estado;
}

// Só a busca sequencial depende da posição do cursor
int retomar_busca_pops(busca_pops *busca) {
    return busca->por_indice || posicionar_pops(busca->f, busca->leitor.posicao);
}

// Abre os dois arquivos para alteração e só marca o status '0' depois que ambos foram lidos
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

// O índice em memória já está ordenado: basta regravá-lo do início ao fim
void finalizar_alteracao_pops(int ok, FILE *f, FILE *fi, const char *binario,
                              const char *nome_indice, cabecalho_pops *cabecalho,
                              indice_pops *indice) {
    if (ok) {
        // Com menos entradas que o arquivo (remoções), o modo wb zera o índice para que não
        // sobrem entradas antigas no fim, já que fwrite não diminui o arquivo. Sem remoções, o
        // arquivo aberto com rb+ é regravado por cima a partir do byte 0
        if (indice->quantidade < indice->quantidade_lida)
            fi = freopen(nome_indice, "wb", fi);
        else
            ok = fseek(fi, 0, SEEK_SET) == 0;
        ok = ok && fi != NULL && escrever_indice_pops(fi, indice);
        // O status '1' do arquivo de dados é a última alteração
        cabecalho->status = STATUS_CONSISTENTE;
        ok = ok && salvar_cabecalho_pops(f, cabecalho);
    }
    liberar_indice_pops(indice);
    if (fi != NULL)
        fclose(fi);
    if (!ok) {
        falha_processamento_arquivo(f);
        return;
    }
    // BinarioNaTela abre os arquivos de novo, então só é chamada depois do fclose
    fclose(f);
    BinarioNaTela((char *)binario);
    BinarioNaTela((char *)nome_indice);
}
