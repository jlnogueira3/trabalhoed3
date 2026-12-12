// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 12: n remoções lógicas no arquivo de PoPs, atualizando a lista e o índice

#include <stdint.h>
#include <stdio.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "indice.h"
#include "lista_removidos.h"
#include "pops.h"

// Faz n remoções: cada uma lê m pares campo/valor e remove os registros ativos que atendem a
// todos. Ao final, exibe BinarioNaTela dos dados e do índice
void funcionalidade12(const char *binario, const char *nome_indice, int n) {
    // Abre dados e índice com rb+, confere os status, carrega o índice e marca os status '0'
    FILE *f, *fi;
    cabecalho_pops cabecalho;
    indice_pops indice;
    int ok = iniciar_alteracao_pops(binario, nome_indice, &f, &fi, &cabecalho, &indice);

    // Cada iteração é uma remoção, com seus próprios critérios
    for (int i = 0; ok && i < n; i++) {
        campo_valor *criterios;
        int quantidade;
        busca_pops busca;
        ok = ler_campos(&criterios, &quantidade) &&
             iniciar_busca_pops(&busca, f, &cabecalho, &indice, criterios, quantidade, 0);

        // Cada registro encontrado chega já lido e entra na lista de removidos. A remoção deixa
        // o cursor no fim do registro, onde a busca continua; o fflush é exigido pelo padrão C
        // entre a escrita e a próxima leitura
        dados_pops dado;
        int64_t pos;
        int estado = LEITOR_FIM;
        while (ok && (estado = proximo_encontrado_pops(&busca, &dado, &pos)) == LEITOR_DADO) {
            ok = remover_registro_pops(f, &cabecalho, &indice, pos, &dado) && fflush(f) == 0;
            destroi_dados_pops(&dado);
        }
        ok = ok && estado == LEITOR_FIM;
        destroi_campos(criterios, quantidade);
    }

    // Regrava o índice e o cabeçalho de dados com status '1', fecha os arquivos e exibe a saída
    finalizar_alteracao_pops(ok, f, fi, binario, nome_indice, &cabecalho, &indice);
}
