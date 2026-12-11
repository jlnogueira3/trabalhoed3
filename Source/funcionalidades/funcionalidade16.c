/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 16: junção dos arquivos ordenados de PoPs e conectaPoPs por idPoPs. Cada PoP
// com conexões gera uma linha com seus campos seguidos das conexões.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conexoes.h"
#include "funcionalidades.h"
#include "juncao.h"
#include "pops.h"

// Texto da resposta. Ele só é exibido depois que a junção termina sem erro, para que uma falha no
// meio do arquivo não deixe uma resposta parcial na saída.
typedef struct {
    char *texto;
    size_t tamanho;
    size_t capacidade;
} texto_saida;

// Acrescenta um texto formatado à resposta. Retorna 0 se faltar memória.
static int acrescentar(texto_saida *saida, const char *formato, const char *valor) {
    int tamanho = snprintf(NULL, 0, formato, valor);
    if (saida->tamanho + tamanho + 1 > saida->capacidade) {
        size_t nova = (saida->tamanho + tamanho + 1) * 2;
        char *novo = realloc(saida->texto, nova);
        if (novo == NULL)
            return 0;
        saida->texto = novo;
        saida->capacidade = nova;
    }
    snprintf(saida->texto + saida->tamanho, tamanho + 1, formato, valor);
    saida->tamanho += tamanho;
    return 1;
}

// Converte um inteiro do conectaPoPs em texto, ou NULO.
static const char *texto_inteiro(int valor, char buffer[16]) {
    if (valor == VALOR_NULO_INTEIRO)
        return "NULO";
    snprintf(buffer, 16, "%d", valor);
    return buffer;
}

// Chamada pela junção para cada PoP com conexões: monta a linha da resposta.
static int guardar_linha(const dados_pops *pop, const registro_dados *conexoes, size_t quantidade,
                         void *contexto) {
    texto_saida *saida = contexto;
    char id[16];
    snprintf(id, sizeof(id), "%d", (int)pop->idPoPs);
    int ok = acrescentar(saida, "%s", id) &&
             acrescentar(saida, " %s", pop->nomePoPs[0] ? pop->nomePoPs : "NULO") &&
             acrescentar(saida, " %s", pop->nomePais[0] ? pop->nomePais : "NULO") &&
             acrescentar(saida, " %s", strcmp(pop->siglaPais, "$$") == 0 ? "NULO" : pop->siglaPais);
    // As conexões já vêm na ordem do arquivo ordenado: idPoPsConectado, velocidade e unidade
    for (size_t i = 0; ok && i < quantidade; i++) {
        char destino[16], velocidade[16];
        char unidade[] = {conexoes[i].unidadeMedida, '\0'};
        snprintf(destino, sizeof(destino), "%d", conexoes[i].idPoPsConectado);
        ok = acrescentar(saida, " %s", destino) &&
             acrescentar(saida, " %s", texto_inteiro(conexoes[i].velocidade, velocidade)) &&
             acrescentar(saida, " %s",
                         conexoes[i].unidadeMedida == VALOR_NULO_CHAR ? "NULO" : unidade);
    }
    return ok && acrescentar(saida, "%s", "\n");
}

void funcionalidade16(const entrada_rede *entrada) {
    texto_saida saida = {NULL, 0, 0};
    // Sem isolados: só os PoPs que têm conexão entram na resposta
    if (!percorrer_juncao(entrada, 0, guardar_linha, &saida))
        falha_processamento_arquivo(NULL);
    else if (saida.tamanho == 0)
        puts(MSG_INEXISTENTE);
    else
        fputs(saida.texto, stdout);
    free(saida.texto);
}
