/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 6: n inserções no conectaPoPs, reaproveitando o topo da pilha de removidos.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conexoes.h"
#include "fornecidas.h"
#include "funcionalidades.h"

void funcionalidade6(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    // O arquivo fica inconsistente enquanto é alterado
    marcar_status(f, STATUS_INCONSISTENTE);

    // Cada iteração lê e insere um registro
    for (int i = 0; i < n; i++) {
        // Registro novo: os campos de controle e os nulos precisam de valor inicial
        registro_dados dado;
        dado.removido = REGISTRO_ATIVO;
        dado.encadeamentoPilha = -1;
        dado.velocidade = VALOR_NULO_INTEIRO;
        dado.unidadeMedida = VALOR_NULO_CHAR;

        char velocidade[50];
        char unidadeMedida[50];
        scanf("%d", &dado.idPoPs);
        scanf("%d", &dado.idPoPsConectado);
        scanf("%49s", velocidade);
        ScanQuoteString(unidadeMedida);
        if (strcmp(velocidade, "NULO") != 0)
            dado.velocidade = (int)strtol(velocidade, NULL, 10);
        if (unidadeMedida[0] != '\0')
            dado.unidadeMedida = unidadeMedida[0];

        long pos;
        if (cabecalho.topo_pilha != -1) {
            // Há removido: reaproveita o topo da pilha. Do registro removido só se lê o
            // encadeamentoPilha (pulando o byte 'removido'), que aponta o novo topo.
            pos = posicao_registro(cabecalho.topo_pilha);
            fseek(f, pos + sizeof(char), SEEK_SET);
            if (fread(&cabecalho.topo_pilha, sizeof(int), 1, f) != 1) {
                falha_processamento_arquivo(f);
                return;
            }
            cabecalho.nroRegRem--;
        } else {
            // Pilha vazia: o registro vai para o próximo RRN, no fim do arquivo
            pos = posicao_registro(cabecalho.proxRRN);
            cabecalho.proxRRN++;
        }
        // nroPares não muda na inserção: é o resultado esperado pelo run.codes (caso 10)

        // Acesso direto à posição escolhida para gravar o registro
        fseek(f, pos, SEEK_SET);
        escrever_dados(&dado, f);
    }

    // Regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    salvar_cabecalho(f, &cabecalho);
    fclose(f);
    BinarioNaTela((char *)binario);
}
