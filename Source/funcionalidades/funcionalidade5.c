// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 5: n remoções lógicas no conectaPoPs, com pilha de removidos

#include <stdio.h>

#include "conexoes/conexoes.h"
#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "conexoes/pilha_removidos.h"

// Faz n remoções: cada uma lê m pares campo/valor e remove todos os registros ativos que
// atendem a eles, empilhando-os. nroPares não muda (comportamento do run.codes, caso 9)
// Exibe BinarioNaTela do arquivo em sucesso
void funcionalidade5(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    // O arquivo fica inconsistente enquanto é alterado
    // leitura_cabecalho lê e confere o cabeçalho do conectaPoPs, está em conexoes.c
    // marcar_status grava o status no byte 0 do arquivo, está em arquivo.c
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
        // ler_campos lê os pares campo/valor de uma solicitação, está em entrada.c
        if (!ler_campos(&criterios, &quantidade) || fseek(f, TAM_CABECALHO, SEEK_SET) != 0) {
            destroi_campos(criterios, quantidade);
            falha_processamento_arquivo(f);
            return;
        }

        // Leitura sequencial: cada leitura ou regravação deixa o cursor no registro seguinte
        int ok = 1;
        for (int rrn = 0; ok && rrn < cabecalho.proxRRN; rrn++) {
            registro_dados dado;
            // leitura_dados lê o registro do conectaPoPs na posição corrente, está em conexoes.c
            // atende_criterios confere se a conexão atende a todos os critérios, está em conexoes.c
            int resultado = leitura_dados(&dado, f);
            if (resultado == LEITURA_ERRO) {
                ok = 0;
            } else if (resultado == LEITURA_OK &&
                       atende_criterios(&dado, criterios, quantidade)) {
                // O registro removido passa a ser o topo da pilha
                // marcar_conexao_removida marca a conexão como removida e a empilha, está em
                // pilha_removidos.c
                ok = marcar_conexao_removida(f, cabecalho.topoPilha);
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
    // salvar_cabecalho regrava o cabeçalho do conectaPoPs no byte 0, está em conexoes.c
    if (!salvar_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
    BinarioNaTela((char *)binario);
}
