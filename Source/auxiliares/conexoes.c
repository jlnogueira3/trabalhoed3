// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "conexoes.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "arquivo.h"
#include "entrada.h"

// Valores da especificação para um arquivo novo. Só é usada quando o arquivo é criado
// (funcionalidades 1 e 15)
void inicializar_cabecalho(registro_cabecalho *cabecalho) {
    cabecalho->status = STATUS_INCONSISTENTE; // arquivo em construção
    cabecalho->topoPilha = -1;
    cabecalho->proxRRN = 0;
    cabecalho->nroRegRem = 0;
    cabecalho->nroPares = 0;
}

// Lê o cabeçalho a partir da posição corrente (byte 0, logo após o fopen)
int leitura_cabecalho(FILE *f, registro_cabecalho *cabecalho) {
    // Primeiro só o status: se o arquivo estiver inconsistente, os demais campos não são lidos
    if (!ler_status(f))
        return 0;
    cabecalho->status = STATUS_CONSISTENTE;

    // Arquivo consistente: lê o restante do cabeçalho, na ordem do disco
    return fread(&cabecalho->topoPilha, sizeof(int), 1, f) == 1 &&
           fread(&cabecalho->proxRRN, sizeof(int), 1, f) == 1 &&
           fread(&cabecalho->nroRegRem, sizeof(int), 1, f) == 1 &&
           fread(&cabecalho->nroPares, sizeof(int), 1, f) == 1;
}

// Grava os campos do cabeçalho na posição corrente, na ordem do disco
int escrever_cabecalho(const registro_cabecalho *cabecalho, FILE *f) {
    return fwrite(&cabecalho->status, sizeof(char), 1, f) == 1 &&
           fwrite(&cabecalho->topoPilha, sizeof(int), 1, f) == 1 &&
           fwrite(&cabecalho->proxRRN, sizeof(int), 1, f) == 1 &&
           fwrite(&cabecalho->nroRegRem, sizeof(int), 1, f) == 1 &&
           fwrite(&cabecalho->nroPares, sizeof(int), 1, f) == 1;
}

// O cabeçalho fica no byte 0: volta ao início, regrava e força a gravação no disco
int salvar_cabecalho(FILE *f, const registro_cabecalho *cabecalho) {
    return fseek(f, 0, SEEK_SET) == 0 && escrever_cabecalho(cabecalho, f) && fflush(f) == 0;
}

// Os registros têm tamanho fixo e começam logo após o cabeçalho
long posicao_registro(int rrn) {
    return (long)TAM_CABECALHO + (long)rrn * TAM_REGISTRO;
}

// Lê o registro na posição corrente. Ao terminar, o cursor está no início do próximo registro
int leitura_dados(registro_dados *dados, FILE *f) {
    // O primeiro byte indica se o registro foi removido
    if (fread(&dados->removido, sizeof(char), 1, f) != 1)
        return LEITURA_ERRO;

    // Registro removido: o conteúdo não é lido, os bytes restantes são pulados
    if (dados->removido == REGISTRO_REMOVIDO) {
        if (fseek(f, TAM_REGISTRO - 1, SEEK_CUR) != 0)
            return LEITURA_ERRO;
        return LEITURA_REMOVIDO;
    }

    // Registro ativo: lê os demais campos na ordem do disco
    if (fread(&dados->encadeamentoPilha, sizeof(int), 1, f) != 1 ||
        fread(&dados->idPoPs, sizeof(int), 1, f) != 1 ||
        fread(&dados->idPoPsConectado, sizeof(int), 1, f) != 1 ||
        fread(&dados->velocidade, sizeof(int), 1, f) != 1 ||
        fread(&dados->unidadeMedida, sizeof(char), 1, f) != 1)
        return LEITURA_ERRO;
    return LEITURA_OK;
}

// Grava os campos do registro na posição corrente, na ordem do disco
int escrever_dados(const registro_dados *dados, FILE *f) {
    return fwrite(&dados->removido, sizeof(char), 1, f) == 1 &&
           fwrite(&dados->encadeamentoPilha, sizeof(int), 1, f) == 1 &&
           fwrite(&dados->idPoPs, sizeof(int), 1, f) == 1 &&
           fwrite(&dados->idPoPsConectado, sizeof(int), 1, f) == 1 &&
           fwrite(&dados->velocidade, sizeof(int), 1, f) == 1 &&
           fwrite(&dados->unidadeMedida, sizeof(char), 1, f) == 1;
}

// O leitor conta os RRNs a partir do proxRRN do cabeçalho
void iniciar_leitor_conexoes(leitor_conexoes *leitor, FILE *f,
                             const registro_cabecalho *cabecalho) {
    leitor->arquivo = f;
    leitor->restantes = cabecalho->proxRRN;
}

// Leitura sequencial: cada leitura deixa o cursor no registro seguinte, sem fseek entre eles
int proxima_conexao(leitor_conexoes *leitor, registro_dados *dado) {
    // Avança RRN a RRN até achar um registro ativo; os removidos são pulados por leitura_dados
    while (leitor->restantes > 0) {
        int leitura = leitura_dados(dado, leitor->arquivo);
        leitor->restantes--;
        if (leitura == LEITURA_ERRO)
            return LEITOR_ERRO;
        // Um byte 'removido' diferente de '0' e '1' indica arquivo corrompido
        if (leitura == LEITURA_OK)
            return dado->removido == REGISTRO_ATIVO ? LEITOR_DADO : LEITOR_ERRO;
    }
    return LEITOR_FIM;
}

// Os inteiros nulos são guardados como -1
void imprimir_inteiro(int valor) {
    if (valor == VALOR_NULO_INTEIRO)
        printf("NULO");
    else
        printf("%d", valor);
}

// Imprime os quatro campos de dados em uma linha
void print_dados(const registro_dados *dados) {
    imprimir_inteiro(dados->idPoPs);
    putchar(' ');
    imprimir_inteiro(dados->idPoPsConectado);
    putchar(' ');
    imprimir_inteiro(dados->velocidade);
    if (dados->unidadeMedida == VALOR_NULO_CHAR)
        printf(" NULO\n");
    else
        printf(" \"%c\"\n", dados->unidadeMedida);
}

// Formato da junção (funcionalidade 16): unidadeMedida sem aspas
void imprimir_conexao(const registro_dados *dados) {
    imprimir_inteiro(dados->idPoPsConectado);
    putchar(' ');
    imprimir_inteiro(dados->velocidade);
    if (dados->unidadeMedida == VALOR_NULO_CHAR)
        printf(" NULO");
    else
        printf(" %c", dados->unidadeMedida);
}

// Converte o valor de um campo inteiro: string vazia (NULO) vira -1
// Retorna 0 se o valor não for um inteiro válido
static int valor_inteiro(const char *valor, int *numero) {
    if (valor[0] == '\0') {
        *numero = VALOR_NULO_INTEIRO;
        return 1;
    }
    int32_t convertido;
    if (!converter_inteiro(valor, &convertido))
        return 0;
    *numero = (int)convertido;
    return 1;
}

// Converte o valor de unidadeMedida: string vazia (NULO) vira '$'
// Retorna 0 se o valor tiver mais de um caractere
static int valor_unidade(const char *valor, char *unidade) {
    if (valor[0] == '\0') {
        *unidade = VALOR_NULO_CHAR;
        return 1;
    }
    if (valor[1] != '\0')
        return 0;
    *unidade = valor[0];
    return 1;
}

// Compara cada critério com o campo correspondente
int atende_criterios(const registro_dados *dado, const campo_valor *criterios, int quantidade) {
    // Basta um critério falhar para o registro não atender
    for (int j = 0; j < quantidade; j++) {
        const char *chave = criterios[j].chave;
        const char *valor = criterios[j].valor;
        int numero;
        char unidade;
        int atende;
        if (strcmp(chave, "idPoPs") == 0)
            atende = valor_inteiro(valor, &numero) && dado->idPoPs == numero;
        else if (strcmp(chave, "idPoPsConectado") == 0)
            atende = valor_inteiro(valor, &numero) && dado->idPoPsConectado == numero;
        else if (strcmp(chave, "velocidade") == 0)
            atende = valor_inteiro(valor, &numero) && dado->velocidade == numero;
        else if (strcmp(chave, "unidadeMedida") == 0)
            atende = valor_unidade(valor, &unidade) && dado->unidadeMedida == unidade;
        else
            atende = 0;
        if (!atende)
            return 0;
    }
    return 1;
}

// Aplica os valores na ordem da entrada: se um campo se repetir, vale o último
void aplicar_atualizacoes(registro_dados *dado, const campo_valor *atualizacoes, int quantidade) {
    for (int j = 0; j < quantidade; j++) {
        const char *chave = atualizacoes[j].chave;
        const char *valor = atualizacoes[j].valor;
        if (strcmp(chave, "idPoPs") == 0)
            valor_inteiro(valor, &dado->idPoPs);
        else if (strcmp(chave, "idPoPsConectado") == 0)
            valor_inteiro(valor, &dado->idPoPsConectado);
        else if (strcmp(chave, "velocidade") == 0)
            valor_inteiro(valor, &dado->velocidade);
        else if (strcmp(chave, "unidadeMedida") == 0)
            valor_unidade(valor, &dado->unidadeMedida);
    }
}
