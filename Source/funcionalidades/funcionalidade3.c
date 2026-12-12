// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 3: n buscas sequenciais no conectaPoPs, cada uma com seus critérios

#include <stdio.h>

#include "conexoes.h"
#include "entrada.h"
#include "funcionalidades.h"

// Faz n buscas: cada uma lê da entrada padrão m pares campo/valor e exibe os registros ativos
// que atendem a todos, ou "Registro inexistente.", seguidos de uma linha em branco
// Não altera o arquivo nem o status
void funcionalidade3(const char *binario, int n) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    registro_cabecalho cabecalho;
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Cada iteração é uma busca completa no arquivo
    for (int i = 0; i < n; i++) {
        campo_valor *criterios;
        int quantidade;
        // Cada busca recomeça do RRN 0. Na primeira, leitura_cabecalho já deixou o cursor lá;
        // nas seguintes, a busca anterior deixou o cursor no fim do arquivo
        if (!ler_campos(&criterios, &quantidade) ||
            (i > 0 && fseek(f, TAM_CABECALHO, SEEK_SET) != 0)) {
            destroi_campos(criterios, quantidade);
            falha_processamento_arquivo(f);
            return;
        }

        // Leitura sequencial de todos os RRNs, sem fseek entre um registro e outro
        leitor_conexoes leitor;
        iniciar_leitor_conexoes(&leitor, f, &cabecalho);
        registro_dados dados;
        int encontrou = 0, estado;
        while ((estado = proxima_conexao(&leitor, &dados)) == LEITOR_DADO) {
            if (atende_criterios(&dados, criterios, quantidade)) {
                encontrou = 1;
                print_dados(&dados);
            }
        }
        destroi_campos(criterios, quantidade);
        if (estado == LEITOR_ERRO) {
            falha_processamento_arquivo(f);
            return;
        }

        if (!encontrou)
            puts(MSG_INEXISTENTE);
        putchar('\n');
    }
    fclose(f);
}
