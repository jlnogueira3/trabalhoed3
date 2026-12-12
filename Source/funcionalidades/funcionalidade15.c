// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 15: ordena os registros ativos de um arquivo (conectaPoPs ou PoPs) em RAM,
// segundo campos em ordem de prioridade, e grava um novo binário sem registros removidos

// qsort_r (extensão GNU) só é declarada em stdlib.h se _GNU_SOURCE vier antes de qualquer include
#define _GNU_SOURCE

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conexoes.h"
#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "memoria.h"
#include "pops.h"

// Tipos de arquivo aceitos na entrada da funcionalidade
#define TIPO_CONEXOES 1
#define TIPO_POPS 2

// Campos que podem ser critério de ordenação. CAMPO_INVALIDO vale zero de propósito: o calloc
// deixa o vetor de critérios com essa marca nas prioridades ainda não lidas
typedef enum {
    CAMPO_INVALIDO, ID_POPS, ID_CONECTADO, VELOCIDADE, UNIDADE, NOME_POPS, NOME_PAIS, SIGLA
} campo_ordenacao;

// Campos em ordem de prioridade (campos[0] é o mais importante) e tipo do arquivo
typedef struct {
    campo_ordenacao *campos;
    int quantidade;
    int tipo;
} criterios_ordenacao;

// Converte o nome do campo no identificador usado pela comparação
static campo_ordenacao identificar_campo(const char *nome, int tipo) {
    if (strcmp(nome, "idPoPs") == 0)
        return ID_POPS;
    if (tipo == TIPO_CONEXOES) {
        if (strcmp(nome, "idPoPsConectado") == 0)
            return ID_CONECTADO;
        if (strcmp(nome, "velocidade") == 0)
            return VELOCIDADE;
        if (strcmp(nome, "unidadeMedida") == 0)
            return UNIDADE;
    } else {
        if (strcmp(nome, "nomePoPs") == 0)
            return NOME_POPS;
        if (strcmp(nome, "nomePais") == 0)
            return NOME_PAIS;
        if (strcmp(nome, "siglaPais") == 0)
            return SIGLA;
    }
    return CAMPO_INVALIDO;
}

// Lê as m linhas "prioridade campo". As linhas podem vir fora de ordem: cada campo é guardado na
// posição da sua prioridade. Retorna 0 se um campo ou uma prioridade forem inválidos
static int ler_chaves(criterios_ordenacao *criterios) {
    // Cada iteração lê uma linha: a prioridade e o nome do campo
    for (int i = 0; i < criterios->quantidade; i++) {
        char nome[40];
        int prioridade;
        if (!ler_quantidade(&prioridade) || prioridade < 1 || prioridade > criterios->quantidade ||
            scanf("%39s", nome) != 1)
            return 0;
        campo_ordenacao campo = identificar_campo(nome, criterios->tipo);
        // calloc deixou CAMPO_INVALIDO (zero) nas prioridades ainda não preenchidas
        if (campo == CAMPO_INVALIDO || criterios->campos[prioridade - 1] != CAMPO_INVALIDO)
            return 0;
        criterios->campos[prioridade - 1] = campo;
    }
    return 1;
}

// Compara dois inteiros sem risco de estouro: retorna -1, 0 ou 1
static int comparar_numero(int32_t a, int32_t b) {
    return (a > b) - (a < b);
}

// Compara textos pela ordem dos bytes. Valores nulos vão para o fim
static int comparar_texto(const char *a, const char *b, const char *nulo) {
    int a_nulo = strcmp(a, nulo) == 0;
    int b_nulo = strcmp(b, nulo) == 0;
    if (a_nulo || b_nulo)
        return a_nulo - b_nulo;
    return strcmp(a, b);
}

// Compara dois inteiros que podem ser nulos (-1): os nulos vão para o fim e empatam entre si
static int comparar_inteiro_nulo(int32_t a, int32_t b) {
    if (a == VALOR_NULO_INTEIRO || b == VALOR_NULO_INTEIRO)
        return (a == VALOR_NULO_INTEIRO) - (b == VALOR_NULO_INTEIRO);
    return comparar_numero(a, b);
}

// Compara um campo de dois registros do conectaPoPs. Valores nulos vão para o fim
static int comparar_campo_conexao(const registro_dados *a, const registro_dados *b,
                                  campo_ordenacao campo) {
    switch (campo) {
        case ID_POPS:
            return comparar_inteiro_nulo(a->idPoPs, b->idPoPs);
        case ID_CONECTADO:
            return comparar_inteiro_nulo(a->idPoPsConectado, b->idPoPsConectado);
        case VELOCIDADE:
            return comparar_inteiro_nulo(a->velocidade, b->velocidade);
        case UNIDADE: {
            char unidade_a[] = {a->unidadeMedida, '\0'};
            char unidade_b[] = {b->unidadeMedida, '\0'};
            return comparar_texto(unidade_a, unidade_b, "$");
        }
        default:
            return 0;
    }
}

// Compara um campo de dois registros de PoPs
static int comparar_campo_pop(const dados_pops *a, const dados_pops *b, campo_ordenacao campo) {
    switch (campo) {
        case ID_POPS:
            return comparar_numero(a->idPoPs, b->idPoPs);
        case NOME_POPS:
            return comparar_texto(a->nomePoPs, b->nomePoPs, "");
        case NOME_PAIS:
            return comparar_texto(a->nomePais, b->nomePais, "");
        case SIGLA:
            return comparar_texto(a->siglaPais, b->siglaPais, "$$");
        default:
            return 0;
    }
}

// Comparação do qsort_r: o primeiro campo, em ordem de prioridade, que for diferente decide
// Os critérios chegam pelo contexto, sem variável global
static int comparar_registros(const void *a, const void *b, void *contexto) {
    const criterios_ordenacao *criterios = contexto;
    // Percorre os campos do mais importante para o menos importante
    for (int i = 0; i < criterios->quantidade; i++) {
        campo_ordenacao campo = criterios->campos[i];
        int ordem = criterios->tipo == TIPO_POPS ? comparar_campo_pop(a, b, campo)
                                                 : comparar_campo_conexao(a, b, campo);
        if (ordem != 0)
            return ordem;
    }
    return 0;
}

// Chave primária de um registro: idPoPs nos PoPs, par (idPoPs, idPoPsConectado) nas conexões
typedef struct {
    int32_t origem;
    int32_t destino;
} chave_primaria;

// Ordena as chaves primárias por origem e depois por destino
static int comparar_chaves(const void *a, const void *b) {
    const chave_primaria *x = a, *y = b;
    int ordem = comparar_numero(x->origem, y->origem);
    return ordem != 0 ? ordem : comparar_numero(x->destino, y->destino);
}

// Conta as chaves primárias distintas (nroPoPs ou nroPares do arquivo novo), ordenando uma cópia
// das chaves e contando as trocas de valor. Retorna -1 se faltar memória
static int contar_distintos(const void *vetor, size_t quantidade, int tipo) {
    if (quantidade == 0)
        return 0;
    chave_primaria *chaves = malloc(quantidade * sizeof(*chaves));
    if (chaves == NULL)
        return -1;
    const dados_pops *pops = vetor;
    const registro_dados *conexoes = vetor;
    // Copia a chave de cada registro para o vetor auxiliar
    for (size_t i = 0; i < quantidade; i++) {
        chaves[i].origem = tipo == TIPO_POPS ? pops[i].idPoPs : conexoes[i].idPoPs;
        chaves[i].destino = tipo == TIPO_POPS ? 0 : conexoes[i].idPoPsConectado;
    }
    qsort(chaves, quantidade, sizeof(*chaves), comparar_chaves);
    int distintos = 1;
    // No vetor ordenado, cada mudança de chave começa um grupo novo
    for (size_t i = 1; i < quantidade; i++) {
        if (comparar_chaves(&chaves[i - 1], &chaves[i]) != 0)
            distintos++;
    }
    free(chaves);
    return distintos;
}

// Lê para a RAM todas as conexões ativas. Deve ser chamada logo após o fopen: lê o cabeçalho,
// conferindo o status, e deixa o cursor no RRN 0. Retorna 0 em erro
static int carregar_conexoes(FILE *f, registro_dados **vetor, size_t *quantidade) {
    registro_cabecalho cabecalho;
    if (!leitura_cabecalho(f, &cabecalho))
        return 0;
    // Leitura sequencial de todos os RRNs; os removidos são pulados pelo leitor
    leitor_conexoes leitor;
    iniciar_leitor_conexoes(&leitor, f, &cabecalho);
    registro_dados dado;
    size_t capacidade = 0;
    int estado;
    while ((estado = proxima_conexao(&leitor, &dado)) == LEITOR_DADO) {
        registro_dados *novo = reservar_vetor(*vetor, &capacidade, *quantidade + 1, sizeof(*novo));
        if (novo == NULL)
            return 0;
        *vetor = novo;
        (*vetor)[(*quantidade)++] = dado;
    }
    return estado == LEITOR_FIM;
}

// Lê para a RAM todos os PoPs ativos, com os nomes alocados. Deve ser chamada logo após o
// fopen: lê o cabeçalho, conferindo o status, e deixa o cursor no primeiro registro
// Retorna 0 em erro
static int carregar_pops(FILE *f, dados_pops **vetor, size_t *quantidade) {
    cabecalho_pops cabecalho;
    if (!leitura_cabecalho_pops(f, &cabecalho))
        return 0;
    // Leitura sequencial até proxByteOffset; os removidos são pulados pelo leitor
    leitor_pops leitor;
    iniciar_leitor_pops(&leitor, f, &cabecalho);
    dados_pops dado;
    size_t capacidade = 0;
    int estado;
    while ((estado = proximo_pop(&leitor, &dado, NULL)) == LEITOR_DADO) {
        dados_pops *novo = reservar_vetor(*vetor, &capacidade, *quantidade + 1, sizeof(*novo));
        if (novo == NULL) {
            destroi_dados_pops(&dado);
            return 0;
        }
        *vetor = novo;
        (*vetor)[(*quantidade)++] = dado;
    }
    return estado == LEITOR_FIM;
}

// Grava o conectaPoPs ordenado: cabeçalho (status '0') e registros em sequência, sem fseek
// entre eles. Retorna 0 em erro
static int gravar_conexoes(FILE *saida, registro_dados *vetor, size_t quantidade) {
    registro_cabecalho cabecalho;
    inicializar_cabecalho(&cabecalho);
    cabecalho.proxRRN = (int)quantidade;
    cabecalho.nroPares = contar_distintos(vetor, quantidade, TIPO_CONEXOES);
    if (cabecalho.nroPares < 0)
        return 0;
    // Gravação do cabeçalho na posição corrente (byte 0)
    int ok = escrever_cabecalho(&cabecalho, saida);
    // Escrita sequencial: o cursor já está no fim do registro anterior
    for (size_t i = 0; ok && i < quantidade; i++) {
        vetor[i].encadeamentoPilha = -1;
        ok = escrever_dados(&vetor[i], saida);
    }
    return ok;
}

// Grava o PoPs ordenado e compactado: cada registro ocupa só o espaço que usa. Cabeçalho com
// status '0' e registros em sequência, sem fseek entre eles. Retorna 0 em erro
static int gravar_pops(FILE *saida, dados_pops *vetor, size_t quantidade) {
    cabecalho_pops cabecalho;
    inicializar_cabecalho_pops(&cabecalho);
    cabecalho.nroPoPs = contar_distintos(vetor, quantidade, TIPO_POPS);
    if (cabecalho.nroPoPs < 0)
        return 0;
    // O fim da área de dados é conhecido antes da escrita, porque os tamanhos são recalculados
    for (size_t i = 0; i < quantidade; i++) {
        vetor[i].tamanhoRegistro = tamanho_dados_pops(&vetor[i]);
        vetor[i].encadeamentoLista = -1;
        cabecalho.proxByteOffset += vetor[i].tamanhoRegistro;
    }
    // Gravação do cabeçalho na posição corrente (byte 0)
    int ok = escrever_cabecalho_pops(saida, &cabecalho);
    // Escrita sequencial: o cursor já está no fim do registro anterior
    for (size_t i = 0; ok && i < quantidade; i++)
        ok = escrever_registro_pops(saida, &vetor[i]);
    return ok;
}

// Lê da entrada padrão as m linhas "prioridade campo", ordena os registros ativos do arquivo
// 'entrada' (tipo 1: conectaPoPs, tipo 2: PoPs) e grava o resultado no arquivo novo 'saida'
// O original não é alterado. Exibe BinarioNaTela da saída em sucesso, ou "Falha no
// processamento do arquivo." em erro, sem criar a saída
void funcionalidade15(const char *entrada, int tipo_arquivo, const char *saida,
                      int quantidade_chaves) {
    criterios_ordenacao criterios = {NULL, quantidade_chaves, tipo_arquivo};
    int ok = (tipo_arquivo == TIPO_CONEXOES || tipo_arquivo == TIPO_POPS) && quantidade_chaves >= 1;
    if (ok) {
        criterios.campos = calloc((size_t)quantidade_chaves, sizeof(campo_ordenacao));
        ok = criterios.campos != NULL && ler_chaves(&criterios);
    }

    // A entrada só é lida. Todos os registros ativos vão para a RAM e o arquivo é fechado antes
    // de criar a saída
    registro_dados *conexoes = NULL;
    dados_pops *pops = NULL;
    size_t quantidade = 0;
    if (ok) {
        FILE *f = fopen(entrada, "rb");
        if (tipo_arquivo == TIPO_POPS)
            ok = f != NULL && carregar_pops(f, &pops, &quantidade);
        else
            ok = f != NULL && carregar_conexoes(f, &conexoes, &quantidade);
        if (f != NULL)
            fclose(f);
    }

    // Ordena o vetor em RAM pelos campos em ordem de prioridade. Os critérios vão como contexto
    // do comparador. Com menos de dois registros não há o que ordenar
    if (ok && quantidade > 1) {
        if (tipo_arquivo == TIPO_POPS)
            qsort_r(pops, quantidade, sizeof(*pops), comparar_registros, &criterios);
        else
            qsort_r(conexoes, quantidade, sizeof(*conexoes), comparar_registros, &criterios);
    }

    // O novo binário é criado do zero (wb). O cabeçalho é gravado com status '0' e só depois
    // dos registros o status passa a '1'
    if (ok) {
        FILE *f = fopen(saida, "wb");
        ok = f != NULL && (tipo_arquivo == TIPO_POPS ? gravar_pops(f, pops, quantidade)
                                                     : gravar_conexoes(f, conexoes, quantidade)) &&
             fflush(f) == 0 && marcar_status(f, STATUS_CONSISTENTE);
        if (f != NULL && fclose(f) != 0)
            ok = 0;
    }

    // Cada PoP tem seus próprios nomes alocados na leitura
    for (size_t i = 0; i < quantidade && pops != NULL; i++)
        destroi_dados_pops(&pops[i]);
    free(pops);
    free(conexoes);
    free(criterios.campos);
    if (ok)
        BinarioNaTela((char *)saida);
    else
        falha_processamento_arquivo(NULL);
}
