// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 13: n inserções no arquivo de PoPs com Worst Fit, atualizando o índice

#include <stdio.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "indice/indice.h"
#include "pops/lista_removidos.h"
#include "pops/pops.h"

// Faz n inserções: cada linha traz idPoPs, nomePoPs, nomePais e siglaPais. Uma linha com valor
// que não pode ser gravado (idPoPs nulo ou não inteiro, '|' em um nome, sigla com mais de dois
// caracteres) é ignorada. Ao final, exibe BinarioNaTela dos dados e do índice
void funcionalidade13(const char *binario, const char *nome_indice, int n) {
    // Abre dados e índice com rb+, confere os status, carrega o índice e marca os status '0'
    FILE *f, *fi;
    cabecalho_pops cabecalho;
    indice_pops indice;
    // iniciar_alteracao_pops abre os arquivos de dados e de índice e carrega o índice, está em
    // indice.c
    int ok = iniciar_alteracao_pops(binario, nome_indice, &f, &fi, &cabecalho, &indice);

    // Cada iteração lê um registro novo e o grava no maior espaço removido, se couber, ou no fim
    for (int i = 0; ok && i < n; i++) {
        dados_pops dado;
        // ler_insercao_pops lê os campos de um PoP novo, está em entrada.c
        int leitura = ler_insercao_pops(&dado);
        ok = leitura != ENTRADA_ERRO;
        if (leitura == ENTRADA_OK) {
            // inserir_registro_pops insere o registro com Worst Fit e atualiza o índice, está em
            // lista_removidos.c
            ok = inserir_registro_pops(f, &cabecalho, &indice, &dado);
            destroi_dados_pops(&dado);
        }
    }

    // Regrava o índice e o cabeçalho de dados com status '1', fecha os arquivos e exibe a saída
    // finalizar_alteracao_pops regrava índice e cabeçalho, fecha os arquivos e exibe
    // BinarioNaTela, está em indice.c
    finalizar_alteracao_pops(ok, f, fi, binario, nome_indice, &cabecalho, &indice);
}
