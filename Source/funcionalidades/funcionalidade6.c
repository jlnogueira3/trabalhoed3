// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 6: n inserções no conectaPoPs, reaproveitando o topo da pilha de removidos

#include <stdio.h>

#include "conexoes.h"
#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"

// Escolhe onde gravar o registro novo: o topo da pilha de removidos, se houver, ou o próximo
// RRN no fim do arquivo. Atualiza o cabeçalho em memória. Retorna o byte offset, ou -1 em erro
static long escolher_posicao(FILE *f, registro_cabecalho *cabecalho) {
    if (cabecalho->topoPilha == -1) {
        // Pilha vazia: o registro vai para o próximo RRN, no fim do arquivo
        return posicao_registro(cabecalho->proxRRN++);
    }
    // Um topo fora do arquivo indica cabeçalho corrompido
    if (cabecalho->topoPilha < 0 || cabecalho->topoPilha >= cabecalho->proxRRN)
        return -1;

    // Há removido: reaproveita o topo da pilha. Do registro removido só se lê o
    // encadeamentoPilha (pulando o byte 'removido'), que aponta o novo topo
    long pos = posicao_registro(cabecalho->topoPilha);
    if (fseek(f, pos + (long)sizeof(char), SEEK_SET) != 0 ||
        fread(&cabecalho->topoPilha, sizeof(int), 1, f) != 1)
        return -1;
    cabecalho->nroRegRem--;
    return pos;
}

// Faz n inserções: cada linha da entrada traz idPoPs, idPoPsConectado, velocidade e
// unidadeMedida. nroPares não muda na inserção (comportamento do run.codes, caso 10)
// Exibe BinarioNaTela do arquivo em sucesso
void funcionalidade6(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    // O arquivo fica inconsistente enquanto é alterado
    if (f == NULL || !leitura_cabecalho(f, &cabecalho) ||
        !marcar_status(f, STATUS_INCONSISTENTE)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Cada iteração lê e insere um registro
    for (int i = 0; i < n; i++) {
        registro_dados dado;
        long pos = -1;
        if (ler_insercao_conexao(&dado))
            pos = escolher_posicao(f, &cabecalho);
        // Acesso direto à posição escolhida para gravar o registro
        if (pos == -1 || fseek(f, pos, SEEK_SET) != 0 || !escrever_dados(&dado, f)) {
            falha_processamento_arquivo(f);
            return;
        }
    }

    // Regrava o cabeçalho com os contadores finais e status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    if (!salvar_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
    BinarioNaTela((char *)binario);
}
