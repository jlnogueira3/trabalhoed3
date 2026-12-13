// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "grafo.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "arquivo.h"
#include "juncao.h"
#include "memoria.h"
#include "pops.h"

// Enlace lido do conectaPoPs, guardado pelas duas pontas em ordem (menor id, maior id)
// O registro A->B e o registro B->A descrevem o mesmo enlace
typedef struct enlace {
    int32_t menor_id;
    int32_t maior_id;
    double peso_gbps;
} enlace;

// Estado usado só durante a montagem do grafo
typedef struct construcao_grafo {
    grafo *rede;
    size_t capacidade_vertices;   // vértices que cabem em rede->vertices
    enlace *enlaces;              // todos os enlaces válidos lidos do conectaPoPs
    size_t quantidade_enlaces;
    size_t capacidade_enlaces;
} construcao_grafo;

// Guarda o PoP como vértice (o vértice passa a ser dono dos nomes) e as suas conexões como
// enlaces. Retorna 0 em erro; nesse caso os nomes do PoP já foram liberados ou ficaram no
// vértice e são liberados por destruir_grafo
static int guardar_grupo(construcao_grafo *construcao, dados_pops *pop,
                         const registro_dados *conexoes, size_t quantidade) {
    grafo *rede = construcao->rede;
    // A junção entrega os PoPs em ordem crescente de id; um id repetido é erro
    vertice_grafo *vertices = NULL;
    if (rede->quantidade == 0 || pop->idPoPs > rede->vertices[rede->quantidade - 1].pop.idPoPs)
        vertices = reservar_vetor(rede->vertices, &construcao->capacidade_vertices,
                                  rede->quantidade + 1, sizeof(*vertices));
    if (vertices == NULL) {
        destroi_dados_pops(pop);
        return 0;
    }
    rede->vertices = vertices;
    vertice_grafo *vertice = &vertices[rede->quantidade++];
    vertice->pop = *pop;
    vertice->primeira = NULL;
    if (quantidade == 0)
        return 1;

    enlace *enlaces = reservar_vetor(construcao->enlaces, &construcao->capacidade_enlaces,
                                     construcao->quantidade_enlaces + quantidade, sizeof(*enlaces));
    if (enlaces == NULL)
        return 0;
    construcao->enlaces = enlaces;

    // Cada conexão com velocidade e unidade válidas vira um enlace, com o peso em Gbps. Uma
    // conexão sem velocidade ou sem unidade não tem peso e não entra no grafo
    for (size_t i = 0; i < quantidade; i++) {
        const registro_dados *conexao = &conexoes[i];
        if (conexao->velocidade < 0 ||
            (conexao->unidadeMedida != 'M' && conexao->unidadeMedida != 'G'))
            continue;
        int32_t destino = conexao->idPoPsConectado;
        enlace *atual = &enlaces[construcao->quantidade_enlaces++];
        atual->menor_id = pop->idPoPs < destino ? pop->idPoPs : destino;
        atual->maior_id = pop->idPoPs < destino ? destino : pop->idPoPs;
        atual->peso_gbps = conexao->velocidade;
        if (conexao->unidadeMedida == 'M')
            atual->peso_gbps /= MBPS_POR_GBPS;
    }
    return 1;
}

// Retorna 1 se os dois enlaces ligam o mesmo par de PoPs
static int mesmo_par(const enlace *primeiro, const enlace *segundo) {
    return primeiro->menor_id == segundo->menor_id && primeiro->maior_id == segundo->maior_id;
}

// Ordena os enlaces pelo menor id, depois pelo maior id e, no mesmo par, pelo peso
static int comparar_enlaces(const void *a, const void *b) {
    const enlace *primeiro = a, *segundo = b;
    if (primeiro->menor_id != segundo->menor_id)
        return primeiro->menor_id < segundo->menor_id ? -1 : 1;
    if (primeiro->maior_id != segundo->maior_id)
        return primeiro->maior_id < segundo->maior_id ? -1 : 1;
    return (primeiro->peso_gbps > segundo->peso_gbps) - (primeiro->peso_gbps < segundo->peso_gbps);
}

// Busca binária no vetor de vértices, que está em ordem crescente de idPoPs
int localizar_vertice(const grafo *rede, int32_t id, size_t *posicao) {
    size_t inicio = 0, fim = rede->quantidade;
    // O intervalo [inicio, fim) é o que ainda pode conter o id
    while (inicio < fim) {
        size_t meio = inicio + (fim - inicio) / 2;
        int32_t id_meio = rede->vertices[meio].pop.idPoPs;
        if (id_meio == id) {
            *posicao = meio;
            return 1;
        }
        if (id_meio < id)
            inicio = meio + 1;
        else
            fim = meio;
    }
    return 0;
}

// Coloca o nó no início da lista de adjacência do vértice de origem
static void ligar_vizinho(grafo *rede, size_t origem, size_t destino, double peso_gbps,
                          adjacencia_grafo *no) {
    no->idPoPsConectado = rede->vertices[destino].pop.idPoPs;
    no->peso_gbps = peso_gbps;
    no->destino = destino;
    no->proxima = rede->vertices[origem].primeira;
    rede->vertices[origem].primeira = no;
}

// Monta as listas de adjacência depois que todos os vértices foram lidos
// Retorna 0 se faltar memória
static int montar_adjacencias(construcao_grafo *construcao) {
    grafo *rede = construcao->rede;
    size_t quantidade = construcao->quantidade_enlaces;
    if (quantidade == 0)
        return 1;
    // Cada enlace gera até dois nós (um em cada ponta)
    rede->nos = malloc(2 * quantidade * sizeof(*rede->nos));
    if (rede->nos == NULL)
        return 0;
    qsort(construcao->enlaces, quantidade, sizeof(enlace), comparar_enlaces);

    size_t usados = 0;
    // Percorre os enlaces do maior para o menor: como cada nó entra no início da lista,
    // as listas terminam em ordem crescente de id do vizinho
    for (size_t i = quantidade; i > 0; i--) {
        const enlace *atual = &construcao->enlaces[i - 1];
        size_t origem, destino;
        // A->B e B->A (ou um par repetido) ficam vizinhos após a ordenação e são o mesmo enlace
        // não direcionado: só o primeiro visitado entra no grafo. Como o peso é o último
        // critério da ordenação, com pesos diferentes fica o maior
        if (i < quantidade && mesmo_par(atual, &construcao->enlaces[i]))
            continue;
        // Enlace para um PoP que não está no arquivo de PoPs é ignorado
        if (!localizar_vertice(rede, atual->menor_id, &origem) ||
            !localizar_vertice(rede, atual->maior_id, &destino))
            continue;
        ligar_vizinho(rede, origem, destino, atual->peso_gbps, &rede->nos[usados++]);
        if (origem != destino)
            ligar_vizinho(rede, destino, origem, atual->peso_gbps, &rede->nos[usados++]);
    }
    return 1;
}

// Lê a junção inteira, inclusive os PoPs sem conexão, para que todos os vértices existam
grafo *carregar_grafo(const entrada_rede *entrada, FILE *arquivo_pops, FILE *arquivo_conexoes) {
    grafo *rede = calloc(1, sizeof(*rede));
    if (rede == NULL)
        return NULL;
    construcao_grafo construcao = {.rede = rede};
    juncao estado;
    int ok = iniciar_juncao(&estado, entrada, arquivo_pops, arquivo_conexoes);

    // Cada grupo da junção vira um vértice e os enlaces das suas conexões
    int leitura = LEITOR_FIM;
    while (ok) {
        dados_pops pop;
        const registro_dados *conexoes;
        size_t quantidade;
        leitura = proximo_grupo(&estado, &pop, &conexoes, &quantidade);
        if (leitura != LEITOR_DADO)
            break;
        ok = guardar_grupo(&construcao, &pop, conexoes, quantidade);
    }
    ok = ok && leitura == LEITOR_FIM && montar_adjacencias(&construcao);
    liberar_juncao(&estado);
    free(construcao.enlaces);
    if (!ok) {
        destruir_grafo(rede);
        return NULL;
    }
    return rede;
}

// Abre os arquivos ordenados em modo de leitura, monta o grafo e fecha ambos.
// Retorna NULL em erro; o chamador deve liberar o grafo retornado com destruir_grafo.
grafo *abrir_e_carregar_grafo(const entrada_rede *entrada) {
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    grafo *rede = carregar_grafo(entrada, arquivo_pops, arquivo_conexoes);
    fechar_arquivos_juncao(arquivo_pops, arquivo_conexoes);
    return rede;
}

// Exibe os vértices com adjacências e os pesos em Mbps; não altera o grafo.
void imprimir_grafo(const grafo *rede) {
    // Uma linha por vértice com adjacências, em ordem de idPoPs; vértices isolados não aparecem
    for (size_t i = 0; i < rede->quantidade; i++) {
        if (rede->vertices[i].primeira == NULL)
            continue;
        imprimir_campos_pops(&rede->vertices[i].pop);
        // Percorre a lista de adjacência, já em ordem crescente de idPoPsConectado
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima)
            printf(" %" PRId32 " %" PRIu64 " Mbps", no->idPoPsConectado,
                   peso_em_mbps(no->peso_gbps));
        putchar('\n');
    }
}

// Libera tudo o que carregar_grafo alocou
void destruir_grafo(grafo *rede) {
    if (rede == NULL)
        return;
    // Cada vértice tem as suas próprias cópias dos nomes
    for (size_t i = 0; i < rede->quantidade; i++)
        destroi_dados_pops(&rede->vertices[i].pop);
    free(rede->nos);
    free(rede->vertices);
    free(rede);
}

// O produto é exato porque o peso em Gbps veio de um valor inteiro em Mbps dividido por 1024
uint64_t peso_em_mbps(double peso_gbps) {
    return (uint64_t)(peso_gbps * MBPS_POR_GBPS);
}
