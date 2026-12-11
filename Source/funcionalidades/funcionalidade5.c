/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 5: n remoções lógicas no conectaPoPs, com pilha de removidos.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conexoes.h"
#include "fornecidas.h"
#include "funcionalidades.h"

void funcionalidade5(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    // O arquivo fica inconsistente enquanto é alterado
    marcar_status(f, STATUS_INCONSISTENTE);

    // Lixo que completa um registro removido depois de removido(1) e encadeamentoPilha(4)
    char lixo[TAM_REGISTRO - TAM_CONTROLE_REMOCAO];
    memset(lixo, VALOR_NULO_CHAR, sizeof(lixo));

    // Cada iteração é uma remoção, com seus próprios critérios
    for (int i = 0; i < n; i++) {
        int quantidade;
        scanf("%d", &quantidade);
        chave_valor *criterios = ler_pares(quantidade);
        if (criterios == NULL) {
            falha_processamento_arquivo(f);
            return;
        }

        // Cada remoção percorre o arquivo desde o RRN 0
        fseek(f, TAM_CABECALHO, SEEK_SET);

        // Leitura sequencial: cada leitura ou regravação deixa o cursor no registro seguinte
        for (int rrn = 0; rrn < cabecalho.proxRRN; rrn++) {
            registro_dados dado;
            int resultado = leitura_dados(&dado, f);
            if (resultado == LEITURA_ERRO) {
                free(criterios);
                falha_processamento_arquivo(f);
                return;
            }
            if (resultado == LEITURA_REMOVIDO || !atende_criterios(&dado, criterios, quantidade))
                continue;

            // Volta ao início do registro que acabou de ser lido para regravá-lo como removido,
            // encadeado no topo da pilha, com o restante preenchido por lixo
            fseek(f, -TAM_REGISTRO, SEEK_CUR);
            char removido = REGISTRO_REMOVIDO;
            fwrite(&removido, sizeof(char), 1, f);
            fwrite(&cabecalho.topo_pilha, sizeof(int), 1, f);
            fwrite(lixo, sizeof(char), sizeof(lixo), f);
            // Pelo padrão C, uma leitura depois de uma escrita exige fflush (ou fseek)
            fflush(f);

            cabecalho.topo_pilha = rrn;
            cabecalho.nroRegRem++;
        }
        free(criterios);
    }

    // Regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    salvar_cabecalho(f, &cabecalho);
    fclose(f);
    BinarioNaTela((char *)binario);
}
