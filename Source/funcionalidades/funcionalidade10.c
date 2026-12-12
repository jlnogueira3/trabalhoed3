// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 10: exibe todos os registros ativos do arquivo de PoPs

#include <stdio.h>

#include "funcionalidades.h"
#include "pops.h"

// Exibe um registro ativo por linha, ou "Registro inexistente." se não houver nenhum
// Não altera o arquivo nem o status
void funcionalidade10(const char *binario) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    cabecalho_pops cabecalho;
    if (f == NULL || !leitura_cabecalho_pops(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Varredura sequencial do primeiro registro até proxByteOffset. O cursor só é movido com
    // fseek para pular um registro removido (ou a sobra de lixo de um ativo)
    leitor_pops leitor;
    iniciar_leitor_pops(&leitor, f, &cabecalho);
    dados_pops dado;
    int encontrados = 0, estado;
    while ((estado = proximo_pop(&leitor, &dado, NULL)) == LEITOR_DADO) {
        print_dados_pops(&dado);
        encontrados++;
        destroi_dados_pops(&dado);
    }
    if (estado == LEITOR_ERRO) {
        falha_processamento_arquivo(f);
        return;
    }

    if (encontrados == 0)
        puts(MSG_INEXISTENTE);
    fclose(f);
}
