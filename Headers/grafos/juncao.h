// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Junção dos arquivos ordenados (trabalho 3): lê PoPs e conectaPoPs juntos, por idPoPs, e
// entrega cada PoP com as suas conexões. Os arquivos são abertos e fechados por quem chama
#ifndef TRABALHOED3_JUNCAO_H
#define TRABALHOED3_JUNCAO_H

#include <stddef.h>
#include <stdio.h>

#include "conexoes/conexoes.h"
#include "pops/pops.h"

// Argumentos comuns das funcionalidades 16 a 20, na ordem da entrada
typedef struct entrada_rede {
    const char *arquivo_pops;       // PoPs ordenado por idPoPs (funcionalidade 15)
    const char *campo_pops;         // campo de junção do arquivo de PoPs
    const char *arquivo_conexoes;   // conectaPoPs ordenado por idPoPs e idPoPsConectado
    const char *campo_conexoes;     // campo de junção do conectaPoPs
} entrada_rede;

// Estado da junção: um leitor sequencial para cada arquivo e a conexão lida antecipadamente
typedef struct juncao {
    leitor_pops pops;
    leitor_conexoes conexoes;
    registro_dados corrente;    // próxima conexão ainda não entregue
    int estado_conexao;         // LEITOR_DADO enquanto 'corrente' for válida
    registro_dados *grupo;      // conexões do PoP entregue por último
    size_t capacidade;          // conexões que cabem em 'grupo'
} juncao;

// Confere os campos de junção (idPoPs nos dois arquivos) e lê os dois cabeçalhos, com o status
// primeiro. Os arquivos devem ter acabado de ser abertos com rb (ou ser NULL, o que é erro)
// Retorna 0 em erro; mesmo assim liberar_juncao pode ser chamada
int iniciar_juncao(juncao *estado, const entrada_rede *entrada, FILE *arquivo_pops,
                   FILE *arquivo_conexoes);

// Entrega o próximo PoP ativo (nomes alocados, liberar com destroi_dados_pops) e as conexões de
// mesmo idPoPs, em *conexoes e *quantidade. O vetor só vale até a próxima chamada
// Retorna LEITOR_DADO, LEITOR_FIM ou LEITOR_ERRO
int proximo_grupo(juncao *estado, dados_pops *pop, const registro_dados **conexoes,
                  size_t *quantidade);

// Retorna 1 se ainda há conexões a juntar. A funcionalidade 16 para quando elas acabam
int restam_conexoes(const juncao *estado);

// Libera o vetor de conexões. Não fecha os arquivos
void liberar_juncao(juncao *estado);

// Fecha os dois arquivos da junção, os que estiverem abertos
void fechar_arquivos_juncao(FILE *arquivo_pops, FILE *arquivo_conexoes);

// Exibe os campos do PoP e suas conexões em uma linha, na ordem recebida
void imprimir_linha_juncao(const dados_pops *pop, const registro_dados *conexoes,
                          size_t quantidade);

#endif // TRABALHOED3_JUNCAO_H
