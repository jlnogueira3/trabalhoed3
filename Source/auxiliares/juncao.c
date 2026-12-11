/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "juncao.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "conexoes.h"
#include "pops.h"

// Resultado de cada leitor
#define LEITOR_ERRO (-1)
#define LEITOR_FIM 0
#define LEITOR_DADO 1

// Leitor sequencial do conectaPoPs: quantos RRNs ainda faltam ler.
typedef struct {
    FILE *arquivo;
    int restantes;
} leitor_conexoes;

// Leitor sequencial do PoPs: byte offset do próximo registro e fim da área de dados.
typedef struct {
    FILE *arquivo;
    int64_t posicao;
    int64_t fim;
} leitor_pops;

// Devolve a próxima conexão ativa. Os removidos são pulados por leitura_dados.
static int proxima_conexao(leitor_conexoes *leitor, registro_dados *dado) {
    // restantes conta todos os RRNs, inclusive os removidos
    while (leitor->restantes > 0) {
        int leitura = leitura_dados(dado, leitor->arquivo);
        leitor->restantes--;
        if (leitura == LEITURA_ERRO)
            return LEITOR_ERRO;
        if (leitura == LEITURA_OK)
            return dado->removido == REGISTRO_ATIVO ? LEITOR_DADO : LEITOR_ERRO;
    }
    return LEITOR_FIM;
}

// Devolve o próximo PoP ativo. Os nomes passam a ser de quem chamou (liberar com
// destroi_dados_pops).
static int proximo_pop(leitor_pops *leitor, dados_pops *dado) {
    // Avança registro a registro; os removidos são pulados por ler_proximo_pops
    while (leitor->posicao < leitor->fim) {
        if (!ler_proximo_pops(leitor->arquivo, dado))
            return LEITOR_ERRO;
        leitor->posicao += dado->tamanhoRegistro;
        if (dado->removido == REGISTRO_ATIVO)
            return LEITOR_DADO;
    }
    return LEITOR_FIM;
}

// Percorre os dois arquivos ao mesmo tempo, como um merge: para cada PoP, junta as conexões com
// o mesmo idPoPs. Uma conexão fica lida antecipadamente em 'corrente'.
static int visitar_grupos(leitor_pops *pops, leitor_conexoes *conexoes, int incluir_isolados,
                          visitar_grupo visitar, void *contexto) {
    registro_dados corrente;
    int estado_conexao = proxima_conexao(conexoes, &corrente);
    if (estado_conexao == LEITOR_ERRO)
        return 0;
    registro_dados *grupo = NULL;
    size_t capacidade = 0;
    int estado_pop = LEITOR_FIM;
    int ok = 1;

    // Sem isolados (func 16), para quando acabam as conexões; com isolados (grafo), lê todos os PoPs
    while (estado_conexao == LEITOR_DADO || incluir_isolados) {
        dados_pops pop;
        estado_pop = proximo_pop(pops, &pop);
        if (estado_pop != LEITOR_DADO)
            break;

        // Conexões com id menor que o do PoP atual não têm PoP correspondente: são descartadas
        while (estado_conexao == LEITOR_DADO && corrente.idPoPs < pop.idPoPs)
            estado_conexao = proxima_conexao(conexoes, &corrente);

        // Junta no vetor todas as conexões com o mesmo id do PoP
        size_t quantidade = 0;
        while (estado_conexao == LEITOR_DADO && corrente.idPoPs == pop.idPoPs) {
            if (quantidade == capacidade) {
                size_t nova = capacidade == 0 ? 16 : capacidade * 2;
                registro_dados *novo = realloc(grupo, nova * sizeof(*grupo));
                if (novo == NULL) {
                    ok = 0;
                    break;
                }
                grupo = novo;
                capacidade = nova;
            }
            grupo[quantidade++] = corrente;
            estado_conexao = proxima_conexao(conexoes, &corrente);
        }
        if (ok && estado_conexao != LEITOR_ERRO && (quantidade > 0 || incluir_isolados))
            ok = visitar(&pop, grupo, quantidade, contexto);
        destroi_dados_pops(&pop);
        if (!ok || estado_conexao == LEITOR_ERRO)
            break;
    }
    free(grupo);
    return ok && estado_pop != LEITOR_ERRO && estado_conexao != LEITOR_ERRO;
}

int percorrer_juncao(const entrada_rede *entrada, int incluir_isolados, visitar_grupo visitar,
                     void *contexto) {
    // Os dois arquivos precisam estar ordenados pelo campo idPoPs
    if (strcmp(entrada->campo_pops, "idPoPs") != 0 ||
        strcmp(entrada->campo_conexoes, "idPoPs") != 0)
        return 0;

    // Somente leitura. Cada cabeçalho é lido logo após o fopen e deixa o cursor no 1º registro.
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    cabecalho_pops cabecalho_pops;
    registro_cabecalho cabecalho_conexoes;
    int ok = arquivo_pops != NULL && arquivo_conexoes != NULL &&
             leitura_cabecalho_pops(arquivo_pops, &cabecalho_pops) &&
             leitura_cabecalho(arquivo_conexoes, &cabecalho_conexoes);
    if (ok) {
        leitor_pops pops = {arquivo_pops, CABECALHO_POPS, cabecalho_pops.proxByteOffset};
        leitor_conexoes conexoes = {arquivo_conexoes, cabecalho_conexoes.proxRRN};
        ok = visitar_grupos(&pops, &conexoes, incluir_isolados, visitar, contexto);
    }
    if (arquivo_pops != NULL)
        fclose(arquivo_pops);
    if (arquivo_conexoes != NULL)
        fclose(arquivo_conexoes);
    return ok;
}
