// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 15: ordena os registros ativos de um arquivo (conectaPoPs ou PoPs) em RAM,
// segundo campos em ordem de prioridade, e grava um novo binário sem registros removidos

#include <stdio.h>
#include <stdlib.h>

#include "conexoes/conexoes.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "ordenacao.h"
#include "pops/pops.h"

// Lê da entrada padrão as m linhas "prioridade campo", ordena os registros ativos do arquivo
// 'entrada' (tipo 1: conectaPoPs, tipo 2: PoPs) e grava o resultado no arquivo novo 'saida'
// O original não é alterado (entrada e saída devem ser arquivos diferentes). Exibe
// BinarioNaTela da saída em sucesso, ou "Falha no processamento do arquivo." em erro. Um erro
// de leitura não cria a saída; um erro de gravação a deixa com status '0'
void funcionalidade15(const char *entrada, int tipo_arquivo, const char *saida,
                      int quantidade_chaves) {
    criterios_ordenacao criterios = {NULL, quantidade_chaves, tipo_arquivo};
    int ok = (tipo_arquivo == TIPO_CONEXOES || tipo_arquivo == TIPO_POPS) && quantidade_chaves >= 1;
    if (ok) {
        criterios.campos = calloc((size_t)quantidade_chaves, sizeof(campo_ordenacao));
        // ler_chaves_ordenacao lê as chaves de ordenação, está em ordenacao.c
        ok = criterios.campos != NULL && ler_chaves_ordenacao(&criterios);
    }

    // A entrada só é lida. Todos os registros ativos vão para a RAM e o arquivo é fechado antes
    // de criar a saída
    registro_dados *conexoes = NULL;
    dados_pops *pops = NULL;
    size_t quantidade = 0;
    if (ok) {
        FILE *f = fopen(entrada, "rb");
        // carregar_pops_ordenacao carrega em memória os registros ativos de PoPs, está em
        // ordenacao.c
        // carregar_conexoes_ordenacao carrega em memória os registros ativos do conectaPoPs, está
        // em ordenacao.c
        if (tipo_arquivo == TIPO_POPS)
            ok = f != NULL && carregar_pops_ordenacao(f, &pops, &quantidade);
        else
            ok = f != NULL && carregar_conexoes_ordenacao(f, &conexoes, &quantidade);
        if (f != NULL)
            fclose(f);
    }

    // Ordena o vetor em RAM pelos campos em ordem de prioridade. Os critérios vão como contexto
    // do comparador. Com menos de dois registros não há o que ordenar
    if (ok && quantidade > 1) {
        // ordenar_registros_ativos ordena os registros pelas chaves lidas, está em ordenacao.c
        if (tipo_arquivo == TIPO_POPS)
            ordenar_registros_ativos(pops, quantidade, &criterios);
        else
            ordenar_registros_ativos(conexoes, quantidade, &criterios);
    }

    // O novo binário é criado do zero (wb). O cabeçalho é gravado com status '0' e só depois
    // dos registros o status passa a '1'
    if (ok) {
        FILE *f = fopen(saida, "wb");
        // gravar_pops_ordenacao grava o arquivo de PoPs ordenado e sem removidos, está em
        // ordenacao.c
        // gravar_conexoes_ordenacao grava o conectaPoPs ordenado e sem removidos, está em
        // ordenacao.c
        // marcar_status grava o status no byte 0 do arquivo, está em arquivo.c
        ok = f != NULL &&
             (tipo_arquivo == TIPO_POPS ? gravar_pops_ordenacao(f, pops, quantidade)
                                        : gravar_conexoes_ordenacao(f, conexoes, quantidade)) &&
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
