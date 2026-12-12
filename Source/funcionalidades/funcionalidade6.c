// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 6: n inserções no conectaPoPs, reaproveitando o topo da pilha de removidos

#include <stdio.h>

#include "conexoes.h"
#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"
#include "pilha_removidos.h"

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
            pos = escolher_posicao_conexao(f, &cabecalho);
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
