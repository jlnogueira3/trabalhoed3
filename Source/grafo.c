/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "../Headers/grafo.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../Headers/pops_registro.h"

struct adjacencia_grafo {
    size_t destino;
    double peso_gbps;
    struct adjacencia_grafo *proxima;
};

typedef struct vertice_grafo {
    dados_pops pop;
    adjacencia_grafo *primeira;
} vertice_grafo;

struct grafo {
    vertice_grafo *vertices;
    size_t quantidade;
    // Um bloco contém os nós de todas as listas. Seus endereços ficam fixos após a montagem.
    adjacencia_grafo *nos;
};

typedef struct enlace {
    int32_t menor_id;
    int32_t maior_id;
    double peso_gbps;
} enlace;

typedef struct construcao_grafo {
    grafo *rede;
    size_t capacidade_vertices;
    // A ponta de destino pode aparecer em um grupo posterior da junção.
    enlace *enlaces;
    size_t quantidade_enlaces;
    size_t capacidade_enlaces;
} construcao_grafo;

// Reserva espaço sem perder o vetor atual se o novo tamanho ou a alocação falhar.
static void *reservar_vetor(void *vetor, size_t *capacidade, size_t necessario, size_t tamanho) {
    if (necessario <= *capacidade)
        return vetor;

    size_t limite = SIZE_MAX / tamanho;
    if (necessario > limite)
        return NULL;
    size_t nova_capacidade = *capacidade <= limite / 2 ? *capacidade * 2 : limite;
    if (*capacidade == 0 && limite >= 16)
        nova_capacidade = 16;
    if (nova_capacidade < necessario)
        nova_capacidade = necessario;

    void *novo = realloc(vetor, nova_capacidade * tamanho);
    if (novo != NULL)
        *capacidade = nova_capacidade;
    return novo;
}

// Copia o nome emprestado pelo leitor, incluindo a terminação de nomes vazios.
static char *copiar_nome(const char *nome) {
    size_t tamanho = strlen(nome) + 1;
    char *copia = malloc(tamanho);
    if (copia != NULL)
        memcpy(copia, nome, tamanho);
    return copia;
}

// Registra o PoP e seus enlaces em RAM enquanto o grupo da junção está disponível.
static int guardar_grupo(const dados_pops *pop, const registro_dados *conexoes,
                         size_t quantidade, void *contexto) {
    construcao_grafo *construcao = contexto;
    grafo *rede = construcao->rede;
    // O ID é chave primária. A ordem da junção já fornece o vetor em ordem crescente.
    if (rede->quantidade > 0 && pop->idPoPs <= rede->vertices[rede->quantidade - 1].pop.idPoPs)
        return 0;

    vertice_grafo *vertices = reservar_vetor(rede->vertices, &construcao->capacidade_vertices,
                                             rede->quantidade + 1, sizeof(*vertices));
    if (vertices == NULL)
        return 0;
    rede->vertices = vertices;
    vertice_grafo *vertice = &vertices[rede->quantidade++];
    vertice->primeira = NULL;
    vertice->pop = *pop;
    vertice->pop.nomePoPs = copiar_nome(pop->nomePoPs);
    vertice->pop.nomePais = copiar_nome(pop->nomePais);
    if (vertice->pop.nomePoPs == NULL || vertice->pop.nomePais == NULL)
        return 0;

    if (quantidade == 0)
        return 1;
    if (quantidade > SIZE_MAX - construcao->quantidade_enlaces)
        return 0;
    size_t necessario = construcao->quantidade_enlaces + quantidade;
    enlace *enlaces = reservar_vetor(construcao->enlaces, &construcao->capacidade_enlaces,
                                     necessario, sizeof(*enlaces));
    if (enlaces == NULL)
        return 0;
    construcao->enlaces = enlaces;

    // Agrupa cada par pelo menor e maior ID, independentemente do sentido de entrada.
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
            atual->peso_gbps /= GRAFO_MBPS_POR_GBPS;
    }
    return 1;
}

// Ordena os pares pelos dois IDs sem subtrair inteiros que possam ter sinais opostos.
static int comparar_enlaces(const void *a, const void *b) {
    const enlace *primeiro = a;
    const enlace *segundo = b;
    if (primeiro->menor_id != segundo->menor_id)
        return primeiro->menor_id < segundo->menor_id ? -1 : 1;
    return (primeiro->maior_id > segundo->maior_id) - (primeiro->maior_id < segundo->maior_id);
}

// Localiza o ID na metade ainda não descartada do vetor ordenado.
int localizar_vertice(const grafo *rede, int32_t id, size_t *posicao) {
    size_t inicio = 0;
    size_t fim = rede->quantidade;
    // O intervalo de busca inclui inicio e exclui fim.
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

// Encadeia no início da lista um nó do bloco de memória que pertence ao grafo.
static void ligar_vizinho(grafo *rede, size_t origem, size_t destino, double peso_gbps,
                          adjacencia_grafo *no) {
    no->destino = destino;
    no->peso_gbps = peso_gbps;
    no->proxima = rede->vertices[origem].primeira;
    rede->vertices[origem].primeira = no;
}

// Resolve as duas pontas com todos os PoPs já presentes e deixa as listas ordenadas.
static int montar_adjacencias(construcao_grafo *construcao) {
    grafo *rede = construcao->rede;
    size_t quantidade = construcao->quantidade_enlaces;
    if (quantidade == 0)
        return 1;
    if (quantidade > SIZE_MAX / sizeof(*rede->nos) / 2)
        return 0;
    rede->nos = malloc(2 * quantidade * sizeof(*rede->nos));
    if (rede->nos == NULL)
        return 0;
    qsort(construcao->enlaces, quantidade, sizeof(enlace), comparar_enlaces);

    size_t usados = 0;
    // Pares decrescentes inseridos pela cabeça deixam os vizinhos em ordem crescente.
    // Para um vértice, chegam primeiro os vizinhos maiores, depois os menores.
    for (size_t i = quantidade; i > 0; i--) {
        const enlace *atual = &construcao->enlaces[i - 1];
        size_t origem, destino;
        if (!localizar_vertice(rede, atual->menor_id, &origem) ||
            !localizar_vertice(rede, atual->maior_id, &destino))
            continue;

        // Registros recíprocos descrevem o mesmo enlace e precisam concordar no peso.
        if (i < quantidade && comparar_enlaces(atual, &construcao->enlaces[i]) == 0) {
            if (atual->peso_gbps != construcao->enlaces[i].peso_gbps)
                return 0;
            continue;
        }
        ligar_vizinho(rede, origem, destino, atual->peso_gbps, &rede->nos[usados++]);
        if (origem != destino)
            ligar_vizinho(rede, destino, origem, atual->peso_gbps, &rede->nos[usados++]);
    }
    return 1;
}

// Consome o percurso utilizado na junção e devolve somente uma topologia concluída.
grafo *carregar_grafo(const entrada_rede *entrada) {
    grafo *rede = calloc(1, sizeof(*rede));
    if (rede == NULL)
        return NULL;
    construcao_grafo construcao = {
        .rede = rede,
    };
    int ok = percorrer_juncao(entrada, guardar_grupo, &construcao) &&
             montar_adjacencias(&construcao);
    free(construcao.enlaces);
    if (!ok) {
        destruir_grafo(rede);
        return NULL;
    }
    return rede;
}

// Libera também grafos cuja carga falhou depois de copiar apenas parte dos nomes.
void destruir_grafo(grafo *rede) {
    if (rede == NULL)
        return;
    // Cada PoP possui suas próprias cópias dos nomes recebidos da junção.
    for (size_t i = 0; i < rede->quantidade; i++)
        destroi_dados_pops(&rede->vertices[i].pop);
    free(rede->nos);
    free(rede->vertices);
    free(rede);
}

// Inclui na contagem os vértices cuja lista de adjacências está vazia.
size_t quantidade_vertices(const grafo *rede) {
    return rede->quantidade;
}

// Fornece o primeiro nó para percorrer os vizinhos sem expor a representação da lista.
const adjacencia_grafo *primeira_adjacencia(const grafo *rede, size_t vertice) {
    return vertice < rede->quantidade ? rede->vertices[vertice].primeira : NULL;
}

// Lê as saídas pedidas e avança um nó. O cursor permanece válido até destruir o grafo.
const adjacencia_grafo *ler_adjacencia(const adjacencia_grafo *atual, size_t *destino,
                                      double *peso_gbps) {
    if (atual == NULL)
        return NULL;
    if (destino != NULL)
        *destino = atual->destino;
    if (peso_gbps != NULL)
        *peso_gbps = atual->peso_gbps;
    return atual->proxima;
}

// Exibe uma linha por vizinho e converte o peso para a unidade de saída do TP3.
void funcionalidade17(const entrada_rede *entrada) {
    grafo *rede = carregar_grafo(entrada);
    if (rede == NULL) {
        puts("Falha na execução da funcionalidade.");
        return;
    }
    // O vetor já está ordenado pelos IDs, inclusive nos intervalos entre IDs esparsos.
    // Uma linha por vértice com adjacências, como nos casos oficiais; isolados não aparecem.
    for (size_t i = 0; i < rede->quantidade; i++) {
        if (rede->vertices[i].primeira == NULL)
            continue;
        imprimir_campos_pop(&rede->vertices[i].pop);
        // Cada nó representa uma adjacência do vértice atual, em ordem de idPoPsConectado.
        for (const adjacencia_grafo *no = rede->vertices[i].primeira; no; no = no->proxima)
            printf(" %" PRId32 " %.0f Mbps", rede->vertices[no->destino].pop.idPoPs,
                   no->peso_gbps * GRAFO_MBPS_POR_GBPS);
        putchar('\n');
    }
    destruir_grafo(rede);
}
