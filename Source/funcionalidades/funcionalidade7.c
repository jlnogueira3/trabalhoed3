/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 7: n atualizações no conectaPoPs, cada uma com critérios e novos valores.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conexoes.h"
#include "fornecidas.h"
#include "funcionalidades.h"

// Converte o novo valor de um campo inteiro. String vazia representa NULO.
static int converter_campo_inteiro(const char *valor) {
    if (valor[0] == '\0')
        return VALOR_NULO_INTEIRO;
    return (int)strtol(valor, NULL, 10);
}

// Aplica os novos valores ao registro em memória.
static void aplicar_atualizacoes(registro_dados *dado, const chave_valor *atualizacoes,
                                 int quantidade) {
    for (int j = 0; j < quantidade; j++) {
        const char *chave = atualizacoes[j].chave;
        const char *valor = atualizacoes[j].valor;
        if (strcmp(chave, "idPoPs") == 0)
            dado->idPoPs = converter_campo_inteiro(valor);
        else if (strcmp(chave, "idPoPsConectado") == 0)
            dado->idPoPsConectado = converter_campo_inteiro(valor);
        else if (strcmp(chave, "velocidade") == 0)
            dado->velocidade = converter_campo_inteiro(valor);
        else if (strcmp(chave, "unidadeMedida") == 0)
            dado->unidadeMedida = valor[0] == '\0' ? VALOR_NULO_CHAR : valor[0];
    }
}

void funcionalidade7(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    // O arquivo fica inconsistente enquanto é alterado
    marcar_status(f, STATUS_INCONSISTENTE);

    // Cada iteração é uma atualização, com seus critérios e seus novos valores
    for (int i = 0; i < n; i++) {
        int quantidade_criterios, quantidade_atualizacoes;
        scanf("%d", &quantidade_criterios);
        chave_valor *criterios = ler_pares(quantidade_criterios);
        if (criterios == NULL) {
            falha_processamento_arquivo(f);
            return;
        }
        scanf("%d", &quantidade_atualizacoes);
        chave_valor *atualizacoes = ler_pares(quantidade_atualizacoes);
        if (atualizacoes == NULL) {
            free(criterios);
            falha_processamento_arquivo(f);
            return;
        }

        // Cada atualização percorre o arquivo desde o RRN 0
        fseek(f, TAM_CABECALHO, SEEK_SET);

        // Leitura sequencial: cada leitura ou regravação deixa o cursor no registro seguinte
        for (int rrn = 0; rrn < cabecalho.proxRRN; rrn++) {
            registro_dados dado;
            int resultado = leitura_dados(&dado, f);
            if (resultado == LEITURA_ERRO) {
                free(criterios);
                free(atualizacoes);
                falha_processamento_arquivo(f);
                return;
            }
            if (resultado == LEITURA_REMOVIDO ||
                !atende_criterios(&dado, criterios, quantidade_criterios))
                continue;

            aplicar_atualizacoes(&dado, atualizacoes, quantidade_atualizacoes);
            // Volta ao início do registro que acabou de ser lido e o regrava inteiro
            fseek(f, -TAM_REGISTRO, SEEK_CUR);
            escrever_dados(&dado, f);
            // Pelo padrão C, uma leitura depois de uma escrita exige fflush (ou fseek)
            fflush(f);
        }
        free(criterios);
        free(atualizacoes);
    }

    // Regrava o cabeçalho com status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    salvar_cabecalho(f, &cabecalho);
    fclose(f);
    BinarioNaTela((char *)binario);
}
