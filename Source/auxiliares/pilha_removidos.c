// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "conexoes/pilha_removidos.h"

#include <string.h>

// Regrava como removido o registro que acabou de ser lido (o cursor está no fim dele): byte
// 'removido', encadeamento com o antigo topo da pilha e lixo. Retorna 0 em erro
int marcar_conexao_removida(FILE *f, int topo_anterior) {
    // Lixo que completa o registro depois de removido(1) e encadeamentoPilha(4)
    char lixo[TAM_REGISTRO - TAM_CONTROLE_REMOCAO];
    memset(lixo, VALOR_NULO_CHAR, sizeof(lixo));
    char removido = REGISTRO_REMOVIDO;
    // Volta ao início do registro lido. Depois da escrita, o cursor fica no próximo registro, e
    // o fflush é exigido pelo padrão C antes da próxima leitura
    return fseek(f, -TAM_REGISTRO, SEEK_CUR) == 0 &&
           fwrite(&removido, sizeof(char), 1, f) == 1 &&
           fwrite(&topo_anterior, sizeof(int), 1, f) == 1 &&
           fwrite(lixo, sizeof(char), sizeof(lixo), f) == sizeof(lixo) && fflush(f) == 0;
}

// Escolhe onde gravar o registro novo: o topo da pilha de removidos, se houver, ou o próximo
// RRN no fim do arquivo. Atualiza o cabeçalho em memória. Retorna o byte offset, ou -1 em erro
long escolher_posicao_conexao(FILE *f, registro_cabecalho *cabecalho) {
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
