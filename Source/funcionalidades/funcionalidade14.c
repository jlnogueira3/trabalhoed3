/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 14: n atualizações no arquivo de PoPs. Se o registro não couber mais no seu
// espaço, ele é removido e reinserido com Worst Fit.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "indice.h"
#include "lista_removidos.h"
#include "pops.h"

// Aplica os novos valores ao registro lido de pos e o regrava. Retorna 0 em erro.
static int atualizar_registro(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                              int64_t pos, dados_pops *dado, const criterio_pops *atualizacoes,
                              int quantidade) {
    int32_t id_antigo = dado->idPoPs;
    if (!atualizar_campos_pops(dado, atualizacoes, quantidade))
        return 0;

    if (tamanho_dados_pops(dado) <= dado->tamanhoRegistro) {
        // Cabe no mesmo espaço: regrava no lugar (acesso direto), mantendo o tamanho físico.
        // A sobra é preenchida com '$'.
        if (!posicionar_pops(f, pos) || !escrever_registro_pops(f, dado))
            return 0;
        // Se o id mudou, a entrada sai da posição antiga do índice e entra na nova
        if (dado->idPoPs != id_antigo)
            return remover_indice_pops(indice, id_antigo) &&
                   inserir_indice_pops(indice, dado->idPoPs, pos);
        return 1;
    }

    // Não cabe: remove o registro antigo (a chave antiga sai do índice) e insere os novos dados
    // com Worst Fit (a chave nova entra no índice com o novo byte offset)
    int32_t id_novo = dado->idPoPs;
    dado->idPoPs = id_antigo;
    if (!remover_registro_pops(f, cabecalho, indice, pos, dado))
        return 0;
    dado->idPoPs = id_novo;
    return inserir_registro_pops(f, cabecalho, indice, dado);
}

void funcionalidade14(const char *binario, const char *nome_indice, int n) {
    // Abre dados e índice com rb+, confere os status, carrega o índice e marca os status '0'
    FILE *f, *fi;
    cabecalho_pops cabecalho;
    indice_pops indice;
    int ok = iniciar_alteracao_pops(binario, nome_indice, &f, &fi, &cabecalho, &indice);

    // Cada iteração é uma atualização, com seus critérios e seus novos valores
    for (int i = 0; ok && i < n; i++) {
        criterio_pops *criterios, *atualizacoes;
        int quantidade_criterios, quantidade_atualizacoes;
        if (!ler_criterios_pops(&criterios, &quantidade_criterios)) {
            ok = 0;
            break;
        }
        if (!ler_criterios_pops(&atualizacoes, &quantidade_atualizacoes)) {
            destroi_criterios_pops(criterios, quantidade_criterios);
            ok = 0;
            break;
        }

        // Primeiro encontra todos os registros, depois altera: assim um registro realocado mais
        // adiante no arquivo não é encontrado de novo na mesma solicitação
        int64_t *posicoes;
        size_t encontrados;
        ok = buscar_registros_pops(f, &cabecalho, &indice, criterios, quantidade_criterios,
                                   &posicoes, &encontrados);
        destroi_criterios_pops(criterios, quantidade_criterios);

        // Cada registro encontrado é lido pelo byte offset e atualizado
        for (size_t j = 0; ok && j < encontrados; j++) {
            dados_pops dado;
            ok = ler_registro_pops(f, posicoes[j], &dado);
            if (ok) {
                ok = atualizar_registro(f, &cabecalho, &indice, posicoes[j], &dado, atualizacoes,
                                        quantidade_atualizacoes);
                destroi_dados_pops(&dado);
            }
        }
        free(posicoes);
        destroi_criterios_pops(atualizacoes, quantidade_atualizacoes);
    }

    // Regrava o índice e o cabeçalho de dados, os dois com status '1'
    if (ok)
        ok = concluir_alteracao_pops(f, &fi, nome_indice, &cabecalho, &indice);
    liberar_indice_pops(&indice);
    if (fi != NULL)
        fclose(fi);
    if (!ok) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
    BinarioNaTela((char *)binario);
    BinarioNaTela((char *)nome_indice);
}
