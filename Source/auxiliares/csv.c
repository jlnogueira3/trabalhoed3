// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "csv.h"

#include <string.h>

#include "entrada.h"

// Não se usa strtok porque ele juntaria vírgulas seguidas e perderia os campos vazios
int separar_campos_csv(char *linha, char *campos[], int max) {
    linha[strcspn(linha, "\r\n")] = '\0';
    if (linha[strspn(linha, " \t")] == '\0')
        return 0;
    int n = 0;
    campos[n++] = linha;
    // Cada vírgula encerra um campo e o próximo começa logo depois dela
    for (char *p = linha; *p != '\0' && n < max; p++) {
        if (*p == ',') {
            *p = '\0';
            campos[n++] = p + 1;
        }
    }
    // Campo só com espaços representa um valor nulo
    for (int i = 0; i < n; i++) {
        if (campos[i][strspn(campos[i], " \t")] == '\0')
            campos[i][0] = '\0';
    }
    return n;
}

// Monta o registro de uma linha de dados já separada em campos. Retorna 0 se a linha não tiver
// as quatro colunas ou se um número for inválido
int montar_conexao_csv(char *campos[], int colunas, registro_dados *dados) {
    if (colunas != COLUNAS_CONEXOES)
        return 0;
    // Registro novo: os campos de controle precisam de valor inicial
    dados->removido = REGISTRO_ATIVO;
    dados->encadeamentoPilha = -1;
    dados->unidadeMedida = campos[3][0] == '\0' ? VALOR_NULO_CHAR : campos[3][0];
    return converter_inteiro_ou_nulo(campos[0], &dados->idPoPs) &&
           converter_inteiro_ou_nulo(campos[1], &dados->idPoPsConectado) &&
           converter_inteiro_ou_nulo(campos[2], &dados->velocidade);
}

// Localiza as quatro colunas pelos nomes da primeira linha. Retorna 0 se faltar alguma
int localizar_colunas_pops_csv(char *linha, colunas_pops *colunas) {
    char *campos[MAX_COLUNAS_CSV];
    int quantidade = separar_campos_csv(linha, campos, MAX_COLUNAS_CSV);
    *colunas = (colunas_pops){-1, -1, -1, -1, -1};
    // Compara o nome de cada coluna com os nomes de campo da especificação
    for (int i = 0; i < quantidade; i++) {
        if (strcmp(campos[i], "idPoPs") == 0)
            colunas->id = i;
        else if (strcmp(campos[i], "nomePoPs") == 0)
            colunas->nome = i;
        else if (strcmp(campos[i], "nomePais") == 0)
            colunas->pais = i;
        else if (strcmp(campos[i], "siglaPais") == 0)
            colunas->sigla = i;
    }
    if (colunas->id < 0 || colunas->nome < 0 || colunas->pais < 0 || colunas->sigla < 0)
        return 0;
    colunas->maior = colunas->id;
    int outras[] = {colunas->nome, colunas->pais, colunas->sigla};
    for (int i = 0; i < 3; i++) {
        if (outras[i] > colunas->maior)
            colunas->maior = outras[i];
    }
    return 1;
}

// Monta o registro de uma linha de dados já separada em campos. Os nomes apontam para a
// própria linha. Retorna 0 se faltar coluna, se o id não for inteiro ou se um nome tiver '|',
// que é reservado como delimitador
int montar_pop_csv(char *campos[], int quantidade, const colunas_pops *colunas,
                           dados_pops *dado) {
    if (quantidade <= colunas->maior || !converter_inteiro(campos[colunas->id], &dado->idPoPs) ||
        !nome_pops_valido(campos[colunas->nome]) || !nome_pops_valido(campos[colunas->pais]))
        return 0;
    // Registro novo: os campos de controle precisam de valor inicial
    dado->removido = REGISTRO_ATIVO;
    dado->encadeamentoLista = -1;
    preencher_sigla_pops(dado->siglaPais, campos[colunas->sigla]);
    dado->nomePoPs = campos[colunas->nome];
    dado->nomePais = campos[colunas->pais];
    dado->tamanhoRegistro = tamanho_dados_pops(dado);
    return 1;
}
