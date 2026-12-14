// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "grafos/juncao.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "conexoes/conexoes.h"
#include "memoria.h"
#include "pops/pops.h"

// Lê os cabeçalhos logo após o fopen e deixa uma conexão lida antecipadamente em 'corrente'
int iniciar_juncao(juncao *estado, const entrada_rede *entrada, FILE *arquivo_pops,
                   FILE *arquivo_conexoes) {
    estado->grupo = NULL;
    estado->capacidade = 0;
    estado->estado_conexao = LEITOR_ERRO;
    // O único campo de junção previsto pela especificação é idPoPs, nos dois arquivos
    if (strcmp(entrada->campo_pops, "idPoPs") != 0 ||
        strcmp(entrada->campo_conexoes, "idPoPs") != 0)
        return 0;

    // Cada cabeçalho é lido com o status primeiro e deixa o cursor no primeiro registro
    cabecalho_pops cab_pops;
    registro_cabecalho cab_conexoes;
    if (arquivo_pops == NULL || arquivo_conexoes == NULL ||
        !leitura_cabecalho_pops(arquivo_pops, &cab_pops) ||
        !leitura_cabecalho(arquivo_conexoes, &cab_conexoes))
        return 0;
    iniciar_leitor_pops(&estado->pops, arquivo_pops, &cab_pops);
    iniciar_leitor_conexoes(&estado->conexoes, arquivo_conexoes, &cab_conexoes);
    estado->estado_conexao = proxima_conexao(&estado->conexoes, &estado->corrente);
    return estado->estado_conexao != LEITOR_ERRO;
}

// Avança como um merge: o PoP corrente recebe todas as conexões consecutivas de mesmo idPoPs
int proximo_grupo(juncao *estado, dados_pops *pop, const registro_dados **conexoes,
                  size_t *quantidade) {
    int estado_pop = proximo_pop(&estado->pops, pop, NULL);
    if (estado_pop != LEITOR_DADO)
        return estado_pop;

    // Conexões com id menor que o do PoP atual não têm PoP correspondente: são descartadas
    while (estado->estado_conexao == LEITOR_DADO && estado->corrente.idPoPs < pop->idPoPs)
        estado->estado_conexao = proxima_conexao(&estado->conexoes, &estado->corrente);

    // Junta no vetor todas as conexões com o mesmo id do PoP
    size_t usados = 0;
    while (estado->estado_conexao == LEITOR_DADO && estado->corrente.idPoPs == pop->idPoPs) {
        registro_dados *novo = reservar_vetor(estado->grupo, &estado->capacidade, usados + 1,
                                              sizeof(*novo));
        if (novo == NULL) {
            estado->estado_conexao = LEITOR_ERRO;
            break;
        }
        estado->grupo = novo;
        estado->grupo[usados++] = estado->corrente;
        estado->estado_conexao = proxima_conexao(&estado->conexoes, &estado->corrente);
    }

    // Um erro no conectaPoPs invalida o grupo
    if (estado->estado_conexao == LEITOR_ERRO) {
        destroi_dados_pops(pop);
        return LEITOR_ERRO;
    }
    *conexoes = estado->grupo;
    *quantidade = usados;
    return LEITOR_DADO;
}

// A conexão lida antecipadamente só é válida enquanto o leitor não chegou ao fim
int restam_conexoes(const juncao *estado) {
    return estado->estado_conexao == LEITOR_DADO;
}

// Libera o vetor do grupo e zera o estado, evitando liberação dupla
void liberar_juncao(juncao *estado) {
    free(estado->grupo);
    estado->grupo = NULL;
    estado->capacidade = 0;
}

// Os arquivos são fechados pela funcionalidade que os abriu, por meio desta função
void fechar_arquivos_juncao(FILE *arquivo_pops, FILE *arquivo_conexoes) {
    if (arquivo_pops != NULL)
        fclose(arquivo_pops);
    if (arquivo_conexoes != NULL)
        fclose(arquivo_conexoes);
}

// Exibe uma linha da junção: os campos do PoP e, para cada conexão, idPoPsConectado, velocidade
// e unidadeMedida, tudo separado por espaço
void imprimir_linha_juncao(const dados_pops *pop, const registro_dados *conexoes,
                           size_t quantidade) {
    imprimir_campos_pops(pop);
    // As conexões já vêm na ordem do arquivo ordenado (idPoPsConectado crescente)
    for (size_t i = 0; i < quantidade; i++) {
        putchar(' ');
        imprimir_conexao(&conexoes[i]);
    }
    putchar('\n');
}
