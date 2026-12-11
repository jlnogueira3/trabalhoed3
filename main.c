/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Lê o número da funcionalidade e seus argumentos e chama a funcionalidade correspondente.

#include <stdio.h>
#include <stdlib.h>

#include "arquivo.h"
#include "entrada.h"
#include "funcionalidades.h"

// Funcionalidade 15: entrada, tipo do arquivo, saída e quantidade de campos de ordenação.
// Os campos em si são lidos pela própria funcionalidade. Retorna 0 se faltar um argumento.
static int despachar_ordenacao(void) {
    char entrada[100], saida[100];
    int tipo, quantidade;
    if (!ler_argumento(entrada) || !ler_quantidade(&tipo) || !ler_argumento(saida) ||
        !ler_quantidade(&quantidade))
        return 0;
    funcionalidade15(entrada, tipo, saida, quantidade);
    return 1;
}

// Funcionalidades 16 a 20: arquivo de PoPs, campo, arquivo de conexões, campo e, nas 19 e 20,
// a quantidade de consultas. Retorna 0 se faltar um argumento.
static int despachar_rede(int opcao) {
    char arquivo_pops[100], campo_pops[100], arquivo_conexoes[100], campo_conexoes[100];
    if (!ler_argumento(arquivo_pops) || !ler_argumento(campo_pops) ||
        !ler_argumento(arquivo_conexoes) || !ler_argumento(campo_conexoes))
        return 0;
    entrada_rede entrada = {arquivo_pops, campo_pops, arquivo_conexoes, campo_conexoes};
    int quantidade = 0;
    if (opcao >= 19 && !ler_quantidade(&quantidade))
        return 0;

    switch (opcao) {
        case 16: funcionalidade16(&entrada); break;
        case 17: funcionalidade17(&entrada); break;
        case 18: funcionalidade18(&entrada); break;
        case 19: funcionalidade19(&entrada, quantidade); break;
        case 20: funcionalidade20(&entrada, quantidade); break;
    }
    return 1;
}

int main(void) {
    char opcao_texto[100];
    if (scanf("%99s", opcao_texto) != 1) {
        puts(MSG_FALHA_ARQUIVO);
        return 0;
    }
    char *fim;
    int opcao = (int)strtol(opcao_texto, &fim, 10);

    // Trabalho 3: cada funcionalidade tem seu próprio formato de argumentos
    if (opcao >= 15 && opcao <= 20) {
        int ok = *fim == '\0' && (opcao == 15 ? despachar_ordenacao() : despachar_rede(opcao));
        if (!ok)
            puts(opcao <= 16 ? MSG_FALHA_ARQUIVO : MSG_FALHA_FUNCIONALIDADE);
        return 0;
    }

    // Trabalhos 1 e 2: um ou dois argumentos. As opções 2 e 10 recebem só o arquivo.
    char arg1[100], arg2[100];
    if (scanf("%99s", arg1) != 1 || (opcao != 2 && opcao != 10 && scanf("%99s", arg2) != 1)) {
        puts(MSG_FALHA_ARQUIVO);
        return 0;
    }
    // As funcionalidades 11 a 14 recebem também a quantidade de solicitações
    int quantidade = 0;
    if (opcao >= 11 && opcao <= 14 && !ler_quantidade(&quantidade)) {
        puts(MSG_FALHA_ARQUIVO);
        return 0;
    }

    switch (opcao) {
        case 1: funcionalidade1(arg1, arg2); break;
        case 2: funcionalidade2(arg1); break;
        case 3: funcionalidade3(arg1, atoi(arg2)); break;
        case 4: funcionalidade4(arg1, atoi(arg2)); break;
        case 5: funcionalidade5(arg1, atoi(arg2)); break;
        case 6: funcionalidade6(arg1, atoi(arg2)); break;
        case 7: funcionalidade7(arg1, atoi(arg2)); break;
        case 8: funcionalidade8(arg1, arg2); break;
        case 9: funcionalidade9(arg1, arg2); break;
        case 10: funcionalidade10(arg1); break;
        case 11: funcionalidade11(arg1, arg2, quantidade); break;
        case 12: funcionalidade12(arg1, arg2, quantidade); break;
        case 13: funcionalidade13(arg1, arg2, quantidade); break;
        case 14: funcionalidade14(arg1, arg2, quantidade); break;
    }
    return 0;
}
