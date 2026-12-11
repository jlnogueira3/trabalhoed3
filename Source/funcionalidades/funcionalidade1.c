/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 1: cria o arquivo binário conectaPoPs a partir do CSV.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conexoes.h"
#include "fornecidas.h"
#include "funcionalidades.h"

void funcionalidade1(const char *csv, const char *binario) {
    // O CSV é texto; o binário é criado do zero e só recebe escrita
    FILE *leitura = fopen(csv, "r");
    if (leitura == NULL) {
        falha_processamento_arquivo(NULL);
        return;
    }
    FILE *escrita = fopen(binario, "wb");
    if (escrita == NULL) {
        fclose(leitura);
        falha_processamento_arquivo(NULL);
        return;
    }

    // Cabeçalho do arquivo novo, gravado no byte 0 com status '0' enquanto o arquivo é construído
    registro_cabecalho cabecalho;
    inicializar_cabecalho(&cabecalho);
    escrever_cabecalho(&cabecalho, escrita);

    // A primeira linha do CSV só tem os nomes das colunas
    char linha[100];
    fgets(linha, sizeof(linha), leitura);

    // Cada linha do CSV vira um registro, gravado em sequência logo após o anterior
    while (fgets(linha, sizeof(linha), leitura) != NULL) {
        // velocidade e unidadeMedida podem estar vazios no CSV: o padrão é o valor nulo
        registro_dados dados;
        dados.removido = REGISTRO_ATIVO;
        dados.encadeamentoPilha = -1;
        dados.velocidade = VALOR_NULO_INTEIRO;
        dados.unidadeMedida = VALOR_NULO_CHAR;

        // Separa os quatro campos trocando cada vírgula por '\0'. Não se usa strtok porque ele
        // juntaria vírgulas seguidas e perderia os campos vazios.
        char *campo1 = linha;
        char *campo2 = strchr(campo1, ',');
        *campo2++ = '\0';
        char *campo3 = strchr(campo2, ',');
        *campo3++ = '\0';
        char *campo4 = strchr(campo3, ',');
        *campo4++ = '\0';
        campo4[strcspn(campo4, "\r\n")] = '\0'; // remove a quebra de linha

        dados.idPoPs = atoi(campo1);
        dados.idPoPsConectado = atoi(campo2);
        if (campo3[0] != '\0')
            dados.velocidade = atoi(campo3);
        if (campo4[0] != '\0')
            dados.unidadeMedida = campo4[0];

        // Escrita sequencial: o cursor já está no fim do registro anterior
        escrever_dados(&dados, escrita);
        cabecalho.proxRRN++;
        cabecalho.nroPares++; // o CSV garante que os pares não se repetem
    }

    // Arquivo completo: regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    salvar_cabecalho(escrita, &cabecalho);
    fclose(escrita);
    fclose(leitura);
    BinarioNaTela((char *)binario);
}
