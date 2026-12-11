/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "lista_removidos.h"

#include <stdint.h>
#include <stdio.h>

#include "arquivo.h"
#include "indice.h"
#include "pops.h"

// O registro removido entra no início da lista, sem ordenação por tamanho: a escolha do maior
// espaço é feita percorrendo a lista na inserção (Worst Fit).
int remover_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice, int64_t pos,
                          const dados_pops *dado) {
    char marca = REGISTRO_REMOVIDO;
    int64_t proximo = cabecalho->topoLista;

    // Acesso direto ao registro: grava removido, mantém o tamanho, encadeia com o antigo topo
    // e preenche o restante do espaço com lixo
    if (!posicionar_pops(f, pos) || fwrite(&marca, sizeof(char), 1, f) != 1 ||
        fwrite(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) != 1 ||
        fwrite(&proximo, sizeof(int64_t), 1, f) != 1 ||
        !escrever_lixo_pops(f, dado->tamanhoRegistro - TAM_CONTROLE_REMOCAO_POPS))
        return 0;

    cabecalho->topoLista = pos;
    cabecalho->nroRegRem++;
    cabecalho->nroPoPs--;
    return remover_indice_pops(indice, dado->idPoPs);
}

// Worst Fit: percorre a lista inteira e guarda o maior espaço que comporta o registro.
// Em empate, fica o primeiro encontrado na lista.
int inserir_registro_pops(FILE *f, cabecalho_pops *cabecalho, indice_pops *indice,
                          dados_pops *dado) {
    int32_t necessario = tamanho_dados_pops(dado);
    dado->removido = REGISTRO_ATIVO;
    dado->encadeamentoLista = -1;
    dado->tamanhoRegistro = necessario;

    int64_t atual = cabecalho->topoLista, anterior = -1;
    int64_t maior = -1, anterior_maior = -1, proximo_maior = -1;
    int32_t tamanho_maior = 0, visitados = 0;
    dados_pops removido;
    // Cada iteração lê só o controle de um removido (acesso direto pelo encadeamento).
    // O contador impede um laço infinito se o encadeamento do arquivo estiver corrompido.
    while (atual != -1) {
        if (visitados++ >= cabecalho->nroRegRem || !ler_controle_pops(f, atual, &removido) ||
            removido.removido != REGISTRO_REMOVIDO)
            return 0;
        if (removido.tamanhoRegistro >= necessario && removido.tamanhoRegistro > tamanho_maior) {
            maior = atual;
            anterior_maior = anterior;
            proximo_maior = removido.encadeamentoLista;
            tamanho_maior = removido.tamanhoRegistro;
        }
        anterior = atual;
        atual = removido.encadeamentoLista;
    }

    int64_t pos;
    if (maior != -1) {
        // Reaproveita o espaço escolhido: ele sai da lista e o registro herda o seu tamanho físico
        pos = maior;
        dado->tamanhoRegistro = tamanho_maior;
        if (anterior_maior == -1) {
            cabecalho->topoLista = proximo_maior;
        } else {
            // O anterior na lista passa a apontar para o sucessor do escolhido
            if (!posicionar_pops(f, anterior_maior + OFFSET_ENCADEAMENTO_POPS) ||
                fwrite(&proximo_maior, sizeof(int64_t), 1, f) != 1)
                return 0;
        }
        cabecalho->nroRegRem--;
    } else {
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
