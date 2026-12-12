// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 5: n remoções lógicas no conectaPoPs, com pilha de removidos

#include <stdio.h>
#include <string.h>

#include "conexoes.h"
#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"

// Regrava como removido o registro que acabou de ser lido (o cursor está no fim dele): byte
// 'removido', encadeamento com o antigo topo da pilha e lixo. Retorna 0 em erro
static int marcar_removido(FILE *f, int topo_anterior) {
    // Lixo que completa o registro depois de removido(1) e encadeamentoPilha(4)
    char lixo[TAM_REGISTRO - TAM_CONTROLE_REMOCAO];
    memset(lixo, VALOR_NULO_CHAR, sizeof(lixo));
    char removido = REGISTRO_REMOVIDO;
    // Volta ao início do registro lido. Depois da escrita, o cursor fica no próximo registro, e
    // o fflush é exigido pelo padrão C antes da próxima leitura
    return fseek(f, -TAM_REGISTRO, SEEK_CUR) == 0 &&
           fwrite(&removido, sizeof(char), 1, f) == 1 &&
           fwrite(&topo_anterior, sizeof(int), 1, f) == 1 &&
           fwrite(lixo, sizeof(char), sizeof(lixo), f) == sizeof(lixo) && fflush(f) == 0;
}

// Faz n remoções: cada uma lê m pares campo/valor e remove todos os registros ativos que
// atendem a eles, empilhando-os. nroPares não muda (comportamento do run.codes, caso 9)
// Exibe BinarioNaTela do arquivo em sucesso
void funcionalidade5(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    // O arquivo fica inconsistente enquanto é alterado
    if (f == NULL || !leitura_cabecalho(f, &cabecalho) ||
        !marcar_status(f, STATUS_INCONSISTENTE)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Cada iteração é uma remoção, com seus próprios critérios
    for (int i = 0; i < n; i++) {
        campo_valor *criterios;
        int quantidade;
        // Cada remoção percorre o arquivo desde o RRN 0. marcar_status deixou o cursor no byte 1
        // e a remoção anterior o deixou no fim, então o fseek é necessário em todas
        if (!ler_campos(&criterios, &quantidade) || fseek(f, TAM_CABECALHO, SEEK_SET) != 0) {
            destroi_campos(criterios, quantidade);
            falha_processamento_arquivo(f);
            return;
        }

        // Leitura sequencial: cada leitura ou regravação deixa o cursor no registro seguinte
        int ok = 1;
        for (int rrn = 0; ok && rrn < cabecalho.proxRRN; rrn++) {
            registro_dados dado;
            int resultado = leitura_dados(&dado, f);
            if (resultado == LEITURA_ERRO) {
                ok = 0;
            } else if (resultado == LEITURA_OK &&
                       atende_criterios(&dado, criterios, quantidade)) {
                // O registro removido passa a ser o topo da pilha
                ok = marcar_removido(f, cabecalho.topoPilha);
                cabecalho.topoPilha = rrn;
                cabecalho.nroRegRem++;
            }
        }
        destroi_campos(criterios, quantidade);
        if (!ok) {
            falha_processamento_arquivo(f);
            return;
        }
    }

    // Regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    if (!salvar_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
    BinarioNaTela((char *)binario);
}
