// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 14: n atualizações no arquivo de PoPs. Se o registro não couber mais no seu
// espaço, ele é removido e reinserido com Worst Fit

#include <stdint.h>
#include <stdio.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "indice.h"
#include "lista_removidos.h"
#include "pops.h"

// Faz n atualizações: cada uma lê os critérios e depois os novos valores (pares campo/valor)
// Um valor que não pode ser gravado é ignorado. Ao final, exibe BinarioNaTela dos dados e do
// índice
void funcionalidade14(const char *binario, const char *nome_indice, int n) {
    // Abre dados e índice com rb+, confere os status, carrega o índice e marca os status '0'
    FILE *f, *fi;
    cabecalho_pops cabecalho;
    indice_pops indice;
    int ok = iniciar_alteracao_pops(binario, nome_indice, &f, &fi, &cabecalho, &indice);

    // Cada iteração é uma atualização, com seus critérios e seus novos valores
    for (int i = 0; ok && i < n; i++) {
        campo_valor *criterios = NULL, *atualizacoes = NULL;
        int quantidade_criterios = 0, quantidade_atualizacoes = 0;
        busca_pops busca;
        ok = ler_campos(&criterios, &quantidade_criterios) &&
             ler_campos(&atualizacoes, &quantidade_atualizacoes) &&
             iniciar_busca_pops(&busca, f, &cabecalho, &indice, criterios, quantidade_criterios,
                                0);

        // Cada registro encontrado chega já lido e é atualizado. A busca sequencial vai só até
        // o proxByteOffset do início da solicitação, então um registro realocado para o fim não
        // é visto de novo. Se ele for para um espaço mais adiante, é visto de novo, mas
        // reaplicar os mesmos valores não muda nada
        dados_pops dado;
        int64_t pos;
        int estado = LEITOR_FIM, realocado;
        while (ok && (estado = proximo_encontrado_pops(&busca, &dado, &pos)) == LEITOR_DADO) {
            ok = atualizar_registro_pops(f, &cabecalho, &indice, pos, &dado, atualizacoes,
                                    quantidade_atualizacoes, &realocado);
            destroi_dados_pops(&dado);
            // Antes da próxima leitura: se o registro foi regravado no lugar, o cursor já está
            // onde a busca continua e basta o fflush; se foi realocado, é preciso voltar
            if (ok)
                ok = realocado ? retomar_busca_pops(&busca) : fflush(f) == 0;
        }
        ok = ok && estado == LEITOR_FIM;
        destroi_campos(criterios, quantidade_criterios);
        destroi_campos(atualizacoes, quantidade_atualizacoes);
    }

    // Regrava o índice e o cabeçalho de dados com status '1', fecha os arquivos e exibe a saída
    finalizar_alteracao_pops(ok, f, fi, binario, nome_indice, &cabecalho, &indice);
}
