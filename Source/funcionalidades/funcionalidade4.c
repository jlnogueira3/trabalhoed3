// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 4: acesso direto a um registro do conectaPoPs pelo RRN

#include <stdio.h>

#include "conexoes/conexoes.h"
#include "funcionalidades.h"

// Exibe o registro do RRN informado, ou "Registro inexistente." se o RRN estiver fora do
// arquivo ou o registro estiver removido. Não altera o arquivo nem o status
void funcionalidade4(const char *binario, int rrn) {
    // Somente leitura
    FILE *f = fopen(binario, "rb");
    registro_cabecalho cabecalho;
    // leitura_cabecalho lê e confere o cabeçalho do conectaPoPs, está em conexoes.c
    if (f == NULL || !leitura_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }

    // RRN válido: 0 <= rrn < proxRRN
    if (rrn < 0 || rrn >= cabecalho.proxRRN) {
        puts(MSG_INEXISTENTE);
        fclose(f);
        return;
    }

    // Acesso direto: o byte offset é calculado a partir do RRN
    registro_dados dados;
    int resultado = LEITURA_ERRO;
    // posicao_registro calcula o byte offset de um RRN, está em conexoes.c
    // leitura_dados lê o registro do conectaPoPs na posição corrente, está em conexoes.c
    if (fseek(f, posicao_registro(rrn), SEEK_SET) == 0)
        resultado = leitura_dados(&dados, f);
    if (resultado == LEITURA_ERRO) {
        falha_processamento_arquivo(f);
        return;
    }
    if (resultado == LEITURA_REMOVIDO)
        puts(MSG_INEXISTENTE);
    else
        print_dados(&dados);
    fclose(f);
}
