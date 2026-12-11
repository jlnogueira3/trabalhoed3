/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

// Funcionalidade 11: n buscas no arquivo de PoPs. Com idPoPs entre os critérios, a busca usa o
// índice primário (busca binária); sem idPoPs, a busca é sequencial no arquivo de dados.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "indice.h"
#include "pops.h"

// Retorna a posição do critério idPoPs no vetor, ou -1 se ele não estiver entre os critérios.
static int procurar_campo_id(const criterio_pops *criterios, int quantidade) {
    for (int i = 0; i < quantidade; i++) {
        if (strcmp(criterios[i].chave, "idPoPs") == 0)
            return i;
    }
    return -1;
}

// Busca pelo índice: o id é chave primária, então no máximo um registro é lido.
// Retorna 0 em erro e soma em *encontrados o registro exibido.
static int buscar_pelo_indice(FILE *f, const indice_pops *indice, const criterio_pops *criterios,
                              int quantidade, int campo_id, int *encontrados) {
    size_t entrada;
    int32_t id = (int32_t)strtol(criterios[campo_id].valor, NULL, 10);
    // Busca binária no índice em memória; se o id não existe, o arquivo de dados nem é acessado
    if (!buscar_indice_pops(indice, id, &entrada))
        return 1;

    // Acesso direto ao byte offset do índice; os demais critérios são conferidos nesse registro
    dados_pops dado;
    if (!ler_registro_pops(f, indice->entradas[entrada].byteoffset, &dado))
        return 0;
    if (atende_criterios_pops(&dado, criterios, quantidade)) {
        print_dados_pops(&dado);
        (*encontrados)++;
    }
    destroi_dados_pops(&dado);
    return 1;
}

// Busca sequencial do primeiro registro até proxByteOffset.
// Retorna 0 em erro e soma em *encontrados os registros exibidos.
static int buscar_sequencial(FILE *f, const cabecalho_pops *cabecalho,
                             const criterio_pops *criterios, int quantidade, int *encontrados) {
    // Cada busca recomeça do primeiro registro: a busca anterior deixou o cursor em outro lugar
    int64_t pos = CABECALHO_POPS;
    if (!posicionar_pops(f, pos))
        return 0;
    // Daqui em diante a leitura é sequencial; removidos são pulados em ler_proximo_pops
    while (pos < cabecalho->proxByteOffset) {
        dados_pops dado;
        if (!ler_proximo_pops(f, &dado))
            return 0;
        if (dado.removido == REGISTRO_ATIVO) {
            if (atende_criterios_pops(&dado, criterios, quantidade)) {
                print_dados_pops(&dado);
                (*encontrados)++;
            }
            destroi_dados_pops(&dado);
        }
        pos += dado.tamanhoRegistro;
    }
    return 1;
}

void funcionalidade11(const char *binario, const char *nome_indice, int n) {
    // Somente leitura. O índice é carregado em memória e fechado logo em seguida.
    FILE *f = fopen(binario, "rb");
    FILE *fi = fopen(nome_indice, "rb");
    cabecalho_pops cabecalho;
    indice_pops indice = {NULL, 0, 0};
    int ok = f != NULL && fi != NULL && leitura_cabecalho_pops(f, &cabecalho) &&
             carregar_indice_pops(fi, &indice);
    if (fi != NULL)
        fclose(fi);

    // Cada iteração é uma busca, com seus próprios critérios
    for (int i = 0; ok && i < n; i++) {
        criterio_pops *criterios;
        int quantidade;
        if (!ler_criterios_pops(&criterios, &quantidade)) {
            ok = 0;
            break;
        }
        // Uma linha em branco separa o resultado de cada busca do anterior
        if (i > 0)
            putchar('\n');

        // O idPoPs é procurado entre todos os critérios antes de decidir como buscar
        int encontrados = 0;
        int campo_id = procurar_campo_id(criterios, quantidade);
        if (campo_id != -1)
            ok = buscar_pelo_indice(f, &indice, criterios, quantidade, campo_id, &encontrados);
        else
            ok = buscar_sequencial(f, &cabecalho, criterios, quantidade, &encontrados);
        destroi_criterios_pops(criterios, quantidade);
        if (ok && encontrados == 0)
            puts(MSG_INEXISTENTE);
    }

    // Uma linha em branco encerra a saída
    if (ok)
        putchar('\n');
    liberar_indice_pops(&indice);
    if (!ok) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
}
