// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 2: exibe todos os registros ativos do conectaPoPs

#include <stdio.h>

#include "conexoes.h"
#include "funcionalidades.h"

// Exibe um registro ativo por linha, ou "Registro inexistente." se não houver nenhum
// Não altera o arquivo nem o status
void funcionalidade2(const char *binario) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Leitura sequencial de todos os RRNs: leitura_cabecalho deixou o cursor no RRN 0 e cada
    // leitura deixa o cursor no registro seguinte. Os removidos são pulados pelo leitor
    leitor_conexoes leitor;
    iniciar_leitor_conexoes(&leitor, f, &cabecalho);
    registro_dados dados;
    int encontrou = 0, estado;
    while ((estado = proxima_conexao(&leitor, &dados)) == LEITOR_DADO) {
        encontrou = 1;
        print_dados(&dados);
    }
    if (estado == LEITOR_ERRO) {
        falha_processamento_arquivo(f);
        return;
    }

    if (!encontrou)
        puts(MSG_INEXISTENTE);
    fclose(f);
}
