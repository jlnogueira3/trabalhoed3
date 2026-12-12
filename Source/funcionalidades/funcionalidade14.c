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

// Aplica os novos valores ao registro lido de pos e o regrava. *realocado recebe 1 se o
// registro foi para outro lugar (o cursor fica longe do fim de pos) e 0 se foi regravado no
// próprio espaço (o cursor fica no fim do espaço). Retorna 0 em erro
static int atualizar_registro(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                              int64_t pos, dados_pops *dado, const campo_valor *atualizacoes,
                              int quantidade, int *realocado) {
    int32_t id_antigo = dado->idPoPs;
    *realocado = 0;
    if (!atualizar_campos_pops(dado, atualizacoes, quantidade))
        return 0;

    if (tamanho_dados_pops(dado) <= dado->tamanhoRegistro) {
        // Cabe no mesmo espaço: regrava no lugar (acesso direto), mantendo o tamanho físico
        // A sobra é preenchida com '$'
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
    *realocado = 1;
    int32_t id_novo = dado->idPoPs;
    dado->idPoPs = id_antigo;
    if (!remover_registro_pops(f, cabecalho, indice, pos, dado))
        return 0;
    dado->idPoPs = id_novo;
    return inserir_registro_pops(f, cabecalho, indice, dado);
}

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
            ok = atualizar_registro(f, &cabecalho, &indice, pos, &dado, atualizacoes,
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
