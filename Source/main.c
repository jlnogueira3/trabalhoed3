/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#include "../Headers/arquivos_ordenados.h"
#include "../Headers/criacao.h"
#include "../Headers/consulta.h"
#include "../Headers/consultas_grafo.h"
#include "../Headers/grafo.h"
#include "../Headers/manipulacao.h"
#include "../Headers/pops_criacao.h"
#include "../Headers/pops_consulta.h"
#include "../Headers/pops_manipulacao.h"
#include "../Headers/pops_entrada.h"

// Lê um argumento de até 99 caracteres. Retorna 0 se o token estiver incompleto.
static int ler_argumento_tp3(char argumento[100]) {
    if (scanf("%99s", argumento) != 1)
        return 0;

    int separador = getchar();
    return separador == EOF ? !ferror(stdin) : isspace((unsigned char)separador) != 0;
}

// Lê os argumentos da 15 e deixa as linhas de critérios para a ordenação.
// Retorna 1 se despachou o comando e 0 se faltou um argumento válido.
static int despachar_ordenacao(void) {
    char entrada[100];
    char saida[100];
    int tipo, quantidade;
    if (!ler_argumento_tp3(entrada) || !ler_quantidade_pops(&tipo) ||
        !ler_argumento_tp3(saida) || !ler_quantidade_pops(&quantidade))
        return 0;

    funcionalidade15(entrada, tipo, saida, quantidade);
    return 1;
}

// Lê os argumentos comuns de 16 a 20. Retorna 0 se a leitura falhar e 1 após o despacho.
static int despachar_rede(long int opcao) {
    char arquivo_pops[100];
    char campo_pops[100];
    char arquivo_conexoes[100];
    char campo_conexoes[100];
    if (!ler_argumento_tp3(arquivo_pops) || !ler_argumento_tp3(campo_pops) ||
        !ler_argumento_tp3(arquivo_conexoes) || !ler_argumento_tp3(campo_conexoes))
        return 0;

    entrada_rede entrada = {
        .arquivo_pops = arquivo_pops,
        .campo_pops = campo_pops,
        .arquivo_conexoes = arquivo_conexoes,
        .campo_conexoes = campo_conexoes,
    };
    int quantidade = 0;
    if (opcao >= 19 && !ler_quantidade_pops(&quantidade))
        return 0;

    switch (opcao) {
        case 16:
            funcionalidade16(&entrada);
            break;
        case 17:
            funcionalidade17(&entrada);
            break;
        case 18:
            funcionalidade18(&entrada);
            break;
        case 19:
            funcionalidade19(&entrada, quantidade);
            break;
        case 20:
            funcionalidade20(&entrada, quantidade);
            break;
    }
    return 1;
}

// Lê a opção e despacha o comando de acordo com o formato de sua entrada.
int main(void) {
    char opcao[100];
    if (scanf("%99s", opcao) != 1) {
        printf("Falha no processamento do arquivo.\n");
        return 0;
    }

    // A opção determina o formato dos argumentos que ainda estão na entrada.
    char *fim_opcao;
    long int opcao_int = strtol(opcao, &fim_opcao, 10);
    if (opcao_int >= 15 && opcao_int <= 20) {
        int ok = *fim_opcao == '\0' &&
                 (opcao_int == 15 ? despachar_ordenacao() : despachar_rede(opcao_int));
        if (!ok)
            puts(opcao_int <= 16 ? "Falha no processamento do arquivo."
                                 : "Falha na execução da funcionalidade.");
        return 0;
    }

    char arg1[100];
    char arg2[100];
    if (scanf("%99s", arg1) != 1) {
        printf("Falha no processamento do arquivo.\n");
        return 0;
    }

    // As opções 2 e 10 recebem só o arquivo; as demais recebem um segundo argumento
    if (opcao_int != 2 && opcao_int != 10 && scanf("%99s", arg2) != 1) {
        printf("Falha no processamento do arquivo.\n");
        return 0;
    }

    // As funcionalidades 11 a 14 recebem a quantidade de solicitações pela entrada padrão
    int quantidade_pops = 0;
    if (opcao_int >= 11 && opcao_int <= 14 && !ler_quantidade_pops(&quantidade_pops)) {
        printf("Falha no processamento do arquivo.\n");
        return 0;
    }

    switch (opcao_int) {
        case 1:
            funcionalidade1(arg1, arg2);
            break;
        case 2:
            funcionalidade2(arg1);
            break;
        case 3:
            funcionalidade3(arg1, arg2);
            break;
        case 4: {
            int rrn = (int)strtol(arg2, NULL, 10);
            funcionalidade4(arg1, rrn);
            break;
        }
        case 5: {
            int n = (int)strtol(arg2, NULL, 10);
            funcionalidade5(arg1, n);
            break;
        }
        case 6: {
            int n = (int)strtol(arg2, NULL, 10);
            funcionalidade6(arg1, n);
            break;
        }
        case 7: {
            int n = (int)strtol(arg2, NULL, 10);
            funcionalidade7(arg1, n);
            break;
        }
        case 8:
            funcionalidade8(arg1, arg2);
            break;
        case 9:
            // arg1 é o arquivo de dados PoPs e arg2 é o arquivo de índice a ser criado
            funcionalidade9(arg1, arg2);
            break;
        case 10:
            funcionalidade10(arg1);
            break;
        case 11:
            funcionalidade11(arg1, arg2, quantidade_pops);
            break;
        case 12:
            funcionalidade12(arg1, arg2, quantidade_pops);
            break;
        case 13:
            funcionalidade13(arg1, arg2, quantidade_pops);
            break;
        case 14:
            funcionalidade14(arg1, arg2, quantidade_pops);
            break;
    }
    return 0;
}
