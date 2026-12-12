// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 16: junção dos arquivos ordenados de PoPs e conectaPoPs por idPoPs. Cada PoP
// com conexões gera uma linha com seus campos seguidos das conexões

#include <stdio.h>

#include "conexoes.h"
#include "funcionalidades.h"
#include "juncao.h"
#include "pops.h"

// Exibe uma linha da junção: os campos do PoP e, para cada conexão, idPoPsConectado, velocidade
// e unidadeMedida, tudo separado por espaço
static void imprimir_linha(const dados_pops *pop, const registro_dados *conexoes,
                           size_t quantidade) {
    imprimir_campos_pops(pop);
    // As conexões já vêm na ordem do arquivo ordenado (idPoPsConectado crescente)
    for (size_t i = 0; i < quantidade; i++) {
        putchar(' ');
        imprimir_conexao(&conexoes[i]);
    }
    putchar('\n');
}

// Lê os dois arquivos ordenados por idPoPs e exibe uma linha para cada PoP com conexões
// PoPs sem conexão não aparecem. Sem nenhuma linha, exibe "Registro inexistente."
// Em erro, exibe "Falha no processamento do arquivo." depois das linhas já exibidas
void funcionalidade16(const entrada_rede *entrada) {
    // Somente leitura: os dois arquivos ordenados são abertos aqui e só lidos
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    // Confere os campos de junção e lê os dois cabeçalhos, com o status primeiro
    juncao estado;
    int ok = iniciar_juncao(&estado, entrada, arquivo_pops, arquivo_conexoes);

    // Percorre a junção até acabarem as conexões: os PoPs restantes não teriam linha
    int linhas = 0, leitura = LEITOR_FIM;
    while (ok && restam_conexoes(&estado)) {
        dados_pops pop;
        const registro_dados *conexoes;
        size_t quantidade;
        leitura = proximo_grupo(&estado, &pop, &conexoes, &quantidade);
        if (leitura != LEITOR_DADO)
            break;
        if (quantidade > 0) {
            imprimir_linha(&pop, conexoes, quantidade);
            linhas++;
        }
        destroi_dados_pops(&pop);
    }
    ok = ok && leitura != LEITOR_ERRO;
    liberar_juncao(&estado);
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);

    if (!ok)
        falha_processamento_arquivo(NULL);
    else if (linhas == 0)
        puts(MSG_INEXISTENTE);
}
