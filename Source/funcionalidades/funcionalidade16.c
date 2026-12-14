// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 16: junção dos arquivos ordenados de PoPs e conectaPoPs por idPoPs. Cada PoP
// com conexões gera uma linha com seus campos seguidos das conexões

#include <stdio.h>

#include "conexoes/conexoes.h"
#include "funcionalidades.h"
#include "grafos/juncao.h"
#include "pops/pops.h"

// Lê os dois arquivos ordenados por idPoPs e exibe uma linha para cada PoP com conexões
// PoPs sem conexão não aparecem. Sem nenhuma linha, exibe "Registro inexistente."
// Em erro, exibe "Falha no processamento do arquivo." depois das linhas já exibidas
void funcionalidade16(const entrada_rede *entrada) {
    // Somente leitura: os dois arquivos ordenados são abertos aqui e só lidos
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    // Confere os campos de junção e lê os dois cabeçalhos, com o status primeiro
    juncao estado;
    // iniciar_juncao confere os campos de junção e lê os dois cabeçalhos, está em juncao.c
    int ok = iniciar_juncao(&estado, entrada, arquivo_pops, arquivo_conexoes);

    // Percorre a junção até acabarem as conexões: os PoPs restantes não teriam linha
    int linhas = 0, leitura = LEITOR_FIM;
    // restam_conexoes diz se ainda há conexões a juntar, está em juncao.c
    while (ok && restam_conexoes(&estado)) {
        dados_pops pop;
        const registro_dados *conexoes;
        size_t quantidade;
        // proximo_grupo entrega o próximo PoP com as suas conexões, está em juncao.c
        leitura = proximo_grupo(&estado, &pop, &conexoes, &quantidade);
        if (leitura != LEITOR_DADO)
            break;
        if (quantidade > 0) {
            // imprimir_linha_juncao exibe o PoP e as suas conexões em uma linha, está em juncao.c
            imprimir_linha_juncao(&pop, conexoes, quantidade);
            linhas++;
        }
        destroi_dados_pops(&pop);
    }
    ok = ok && leitura != LEITOR_ERRO;
    liberar_juncao(&estado);
    // fechar_arquivos_juncao fecha os arquivos de PoPs e de conexões, está em juncao.c
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);

    if (!ok)
        falha_processamento_arquivo(NULL);
    else if (linhas == 0)
        puts(MSG_INEXISTENTE);
}
