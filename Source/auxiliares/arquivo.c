/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "arquivo.h"

#include <stdio.h>

// Lê o byte de status na posição corrente e confere se o arquivo está consistente.
int ler_status(FILE *f) {
    char status;
    if (fread(&status, sizeof(char), 1, f) != 1)
        return 0;
    return status == STATUS_CONSISTENTE;
}

// O status é sempre o byte 0 do arquivo, então o único fseek necessário é para o início.
int marcar_status(FILE *f, char status) {
    return fseek(f, 0, SEEK_SET) == 0 && fwrite(&status, sizeof(char), 1, f) == 1 &&
           fflush(f) == 0;
}

// Exibe a mensagem padrão de falha e fecha o arquivo, se estiver aberto.
void falha_processamento_arquivo(FILE *f) {
    puts(MSG_FALHA_ARQUIVO);
    if (f != NULL)
        fclose(f);
}
