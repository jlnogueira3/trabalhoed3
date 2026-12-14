// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "pops/lista_removidos.h"

#include <stdint.h>
#include <stdio.h>

#include "arquivo.h"
#include "entrada.h"
#include "indice/indice.h"
#include "pops/pops.h"

// Worst Fit da aula: a lista fica em ordem decrescente de tamanho. O registro removido entra
// antes do primeiro espaço de tamanho menor ou igual ao seu, então, entre espaços de mesmo
// tamanho, o removido mais recente fica na frente
int remover_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice, int64_t pos,
                          const dados_pops *dado) {
    int64_t anterior = -1, atual = cabecalho->topoLista;
    int32_t visitados = 0;
    dados_pops removido;

    // Percorre a lista pelo encadeamento, lendo só o controle de cada removido (acesso direto)
    // O contador impede um laço infinito se o encadeamento do arquivo estiver corrompido
    while (atual != -1) {
        if (visitados++ >= cabecalho->nroRegRem || !ler_controle_pops(f, atual, &removido) ||
            removido.removido != REGISTRO_REMOVIDO)
            return 0;
        if (removido.tamanhoRegistro <= dado->tamanhoRegistro)
            break;
        anterior = atual;
        atual = removido.encadeamentoLista;
    }

    // Liga o novo removido na lista: pelo topo ou pelo encadeamento do anterior (acesso direto)
    if (anterior == -1) {
        cabecalho->topoLista = pos;
    } else if (!posicionar_pops(f, anterior + OFFSET_ENCADEAMENTO_POPS) ||
               fwrite(&pos, sizeof(int64_t), 1, f) != 1) {
        return 0;
    }

    // Acesso direto ao registro: grava removido, mantém o tamanho, aponta para o próximo da
    // lista e preenche o restante do espaço com lixo. O cursor termina no fim do registro
    char marca = REGISTRO_REMOVIDO;
    if (!posicionar_pops(f, pos) || fwrite(&marca, sizeof(char), 1, f) != 1 ||
        fwrite(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) != 1 ||
        fwrite(&atual, sizeof(int64_t), 1, f) != 1 ||
        !escrever_lixo_pops(f, dado->tamanhoRegistro - TAM_CONTROLE_REMOCAO_POPS))
        return 0;

    cabecalho->nroRegRem++;
    cabecalho->nroPoPs--;
    return remover_indice_pops(indice, dado->idPoPs);
}

// Com a lista ordenada, só o primeiro espaço precisa ser examinado: se o maior não comporta o
// registro, nenhum outro comporta
int inserir_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                          dados_pops *dado) {
    // Os campos de controle do registro novo são definidos aqui, uma única vez
    int32_t necessario = tamanho_dados_pops(dado);
    dado->removido = REGISTRO_ATIVO;
    dado->encadeamentoLista = -1;
    dado->tamanhoRegistro = necessario;

    int64_t pos = -1;
    if (cabecalho->topoLista != -1) {
        // Lê só o controle do primeiro removido (acesso direto pelo topoLista)
        dados_pops maior;
        if (!ler_controle_pops(f, cabecalho->topoLista, &maior) ||
            maior.removido != REGISTRO_REMOVIDO)
            return 0;
        if (maior.tamanhoRegistro >= necessario) {
            // Reaproveita o espaço: ele sai da lista e o registro herda o seu tamanho físico. A
            // sobra fica no próprio registro, preenchida com '$'
            pos = cabecalho->topoLista;
            dado->tamanhoRegistro = maior.tamanhoRegistro;
            cabecalho->topoLista = maior.encadeamentoLista;
            cabecalho->nroRegRem--;
        }
    }
    if (pos == -1) {
        // Nenhum espaço serve: o registro vai para o fim do arquivo
        pos = cabecalho->proxByteOffset;
        cabecalho->proxByteOffset += necessario;
    }

    // Acesso direto à posição escolhida para gravar o registro
    if (!inserir_indice_pops(indice, dado->idPoPs, pos) || !posicionar_pops(f, pos) ||
        !escrever_registro_pops(f, dado))
        return 0;
    cabecalho->nroPoPs++;
    return 1;
}

// Aplica os novos valores ao registro lido de pos e o regrava. *realocado recebe 1 se o
// registro foi para outro lugar (o cursor fica longe do fim de pos) e 0 se foi regravado no
// próprio espaço (o cursor fica no fim do espaço). Retorna 0 em erro
int atualizar_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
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
