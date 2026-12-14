// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Lê o número da funcionalidade e seus argumentos e chama a funcionalidade correspondente

#include <stdint.h>
#include <stdio.h>

#include "arquivo.h"
#include "entrada.h"
#include "funcionalidades.h"

// Funcionalidade 15: entrada, tipo do arquivo, saída e quantidade de campos de ordenação
// Os campos em si são lidos pela própria funcionalidade. Retorna 0 se faltar um argumento
static int despachar_ordenacao(void) {
    char entrada[100], saida[100];
    int tipo, quantidade;
    // ler_argumento lê um argumento da entrada, está em entrada.c
    // ler_quantidade lê um inteiro não negativo, está em entrada.c
    if (!ler_argumento(entrada) || !ler_quantidade(&tipo) || !ler_argumento(saida) ||
        !ler_quantidade(&quantidade))
        return 0;
    funcionalidade15(entrada, tipo, saida, quantidade);
    return 1;
}

// Funcionalidades 16 a 20: arquivo de PoPs, campo, arquivo de conexões, campo e, nas 19 e 20,
// a quantidade de consultas. Retorna 0 se faltar um argumento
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

// Funcionalidades 1 a 14: um ou dois argumentos e, nas 11 a 14, a quantidade de solicitações
// Nas 3 a 7, o segundo argumento é um número (n ou RRN). Retorna 0 se um argumento faltar ou
// for inválido
static int despachar_arquivos(int opcao) {
    char arg1[100], arg2[100];
    int32_t numero = 0;
    int quantidade = 0;
    // As opções 2 e 10 recebem só o nome do arquivo
    if (!ler_argumento(arg1) || (opcao != 2 && opcao != 10 && !ler_argumento(arg2)))
        return 0;
    // O RRN da 4 pode ser qualquer inteiro; o n das 3, 5, 6 e 7 não pode ser negativo
    // converter_inteiro converte o texto em inteiro de 32 bits, está em entrada.c
    if (opcao >= 3 && opcao <= 7 &&
        (!converter_inteiro(arg2, &numero) || (opcao != 4 && numero < 0)))
        return 0;
    if (opcao >= 11 && !ler_quantidade(&quantidade))
        return 0;

    switch (opcao) {
        case 1: funcionalidade1(arg1, arg2); break;
        case 2: funcionalidade2(arg1); break;
        case 3: funcionalidade3(arg1, numero); break;
        case 4: funcionalidade4(arg1, numero); break;
        case 5: funcionalidade5(arg1, numero); break;
        case 6: funcionalidade6(arg1, numero); break;
        case 7: funcionalidade7(arg1, numero); break;
        case 8: funcionalidade8(arg1, arg2); break;
        case 9: funcionalidade9(arg1, arg2); break;
        case 10: funcionalidade10(arg1); break;
        case 11: funcionalidade11(arg1, arg2, quantidade); break;
        case 12: funcionalidade12(arg1, arg2, quantidade); break;
        case 13: funcionalidade13(arg1, arg2, quantidade); break;
        case 14: funcionalidade14(arg1, arg2, quantidade); break;
    }
    return 1;
}

// Ponto de entrada: a primeira entrada é o número da funcionalidade. Sempre retorna 0
int main(void) {
    // O número da funcionalidade precisa ser um inteiro de 1 a 20
    char opcao_texto[100];
    int32_t opcao;
    if (!ler_argumento(opcao_texto) || !converter_inteiro(opcao_texto, &opcao) || opcao < 1 ||
        opcao > 20) {
        puts(MSG_FALHA_ARQUIVO);
        return 0;
    }

    // Trabalho 3: cada funcionalidade tem seu próprio formato de argumentos. As 17 a 20 usam a
    // mensagem de falha da execução
    if (opcao >= 15) {
        if (!(opcao == 15 ? despachar_ordenacao() : despachar_rede(opcao)))
            puts(opcao <= 16 ? MSG_FALHA_ARQUIVO : MSG_FALHA_FUNCIONALIDADE);
        return 0;
    }

    // Trabalhos 1 e 2
    if (!despachar_arquivos(opcao))
        puts(MSG_FALHA_ARQUIVO);
    return 0;
}
