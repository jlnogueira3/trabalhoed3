/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */

#include "../Headers/consultas_grafo.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "../Headers/grafo.h"

#define CONSULTA_ERRO 0
#define CONSULTA_AUSENTE 1
#define CONSULTA_OK 2

typedef struct {
    size_t grau;
    int no_caminho;
    int na_fila;
} marca_ciclo;

typedef struct {
    size_t vertice;
    const adjacencia_grafo *seguinte;
} passo_ciclo;

// Verifica se ainda dá para fechar o caminho pela origem sem repetir um vértice.
// O último vizinho precisa ser maior que o primeiro para escolher um único sentido.
static int existe_fecho(const grafo *rede, size_t origem, size_t primeiro, size_t candidato,
                        marca_ciclo *marcas, size_t *fila) {
    size_t inicio = 0, fim = 0;
    int encontrou = 0;
    fila[fim++] = candidato;
    marcas[candidato].na_fila = 1;

    // A fila visita a parte restante do grafo sem reutilizar o prefixo da DFS.
    while (inicio < fim && !encontrou) {
        size_t atual = fila[inicio++];
        const adjacencia_grafo *aresta = primeira_adjacencia(rede, atual);
        // Só um retorno à origem pelo sentido escolhido fecha um novo ciclo.
        while (aresta != NULL) {
            size_t vizinho;
            aresta = ler_adjacencia(aresta, &vizinho, NULL);
            if (vizinho == origem && atual > primeiro) {
                encontrou = 1;
                break;
            }
            if (vizinho > origem && marcas[vizinho].grau >= 2 &&
                !marcas[vizinho].no_caminho && !marcas[vizinho].na_fila) {
                marcas[vizinho].na_fila = 1;
                fila[fim++] = vizinho;
            }
        }
    }

    // Só os vértices visitados nesta busca precisam ter sua marca restaurada.
    for (size_t i = 0; i < fim; i++)
        marcas[fila[i]].na_fila = 0;
    return encontrou;
}

// Conta laços uma vez e descarta as folhas sucessivas: nenhum ciclo passa por elas.
static int preparar_ciclos(const grafo *rede, marca_ciclo *marcas, size_t *fila,
                           uint64_t *total) {
    size_t fim = 0;

    // O grau usado na poda considera somente arestas entre vértices distintos.
    for (size_t i = 0; i < quantidade_vertices(rede); i++) {
        const adjacencia_grafo *aresta = primeira_adjacencia(rede, i);
        // O laço já é um ciclo completo e fica fora do grau usado na poda.
        while (aresta != NULL) {
            size_t vizinho;
            aresta = ler_adjacencia(aresta, &vizinho, NULL);
            if (vizinho == i) {
                if (*total == UINT64_MAX)
                    return 0;
                (*total)++;
            } else {
                marcas[i].grau++;
            }
        }
        if (marcas[i].grau == 1)
            fila[fim++] = i;
    }

    // Retirar uma folha pode tornar seu vizinho outra folha.
    for (size_t inicio = 0; inicio < fim; inicio++) {
        const adjacencia_grafo *aresta = primeira_adjacencia(rede, fila[inicio]);
        // O vizinho entra na fila assim que perde o penúltimo enlace.
        while (aresta != NULL) {
            size_t vizinho;
            aresta = ler_adjacencia(aresta, &vizinho, NULL);
            if (marcas[vizinho].grau >= 2 && --marcas[vizinho].grau == 1)
                fila[fim++] = vizinho;
        }
    }
    return 1;
}

// Enumera ciclos que partem de seu menor vértice. A pilha guarda somente o caminho atual.
static int contar_ciclos(const grafo *rede, uint64_t *total) {
    size_t quantidade = quantidade_vertices(rede);
    *total = 0;
    if (quantidade == 0)
        return 1;
    marca_ciclo *marcas = calloc(quantidade, sizeof(*marcas));
    passo_ciclo *pilha = calloc(quantidade, sizeof(*pilha));
    size_t *fila = calloc(quantidade, sizeof(*fila));
    int ok = marcas != NULL && pilha != NULL && fila != NULL &&
             preparar_ciclos(rede, marcas, fila, total);

    // Cada origem só inicia ciclos nos quais ela é o vértice de menor ID.
    for (size_t origem = 0; ok && origem < quantidade; origem++) {
        if (marcas[origem].grau < 2)
            continue;
        size_t profundidade = 1;
        pilha[0].vertice = origem;
        pilha[0].seguinte = primeira_adjacencia(rede, origem);
        marcas[origem].no_caminho = 1;
        // Ao esgotar os vizinhos do topo, a DFS retoma a próxima adjacência do quadro anterior.
        while (profundidade > 0) {
            passo_ciclo *passo = &pilha[profundidade - 1];
            if (passo->seguinte == NULL) {
                marcas[passo->vertice].no_caminho = 0;
                profundidade--;
                continue;
            }
            size_t vizinho;
            passo->seguinte = ler_adjacencia(passo->seguinte, &vizinho, NULL);
            if (vizinho == origem && profundidade >= 3 && passo->vertice > pilha[1].vertice) {
                if (*total == UINT64_MAX) {
                    ok = 0;
                    break;
                }
                (*total)++;
            }
            if (vizinho <= origem || marcas[vizinho].grau < 2 || marcas[vizinho].no_caminho)
                continue;
            size_t primeiro = profundidade == 1 ? vizinho : pilha[1].vertice;
            if (!existe_fecho(rede, origem, primeiro, vizinho, marcas, fila))
                continue;
            pilha[profundidade].vertice = vizinho;
            pilha[profundidade].seguinte = primeira_adjacencia(rede, vizinho);
            marcas[vizinho].no_caminho = 1;
            profundidade++;
        }
    }

    free(fila);
    free(pilha);
    free(marcas);
    return ok;
}

// Carrega a mesma topologia das outras consultas e imprime zero quando ela é acíclica.
void funcionalidade18(const entrada_rede *entrada) {
    grafo *rede = carregar_grafo(entrada);
    uint64_t total;
    if (rede != NULL && contar_ciclos(rede, &total))
        printf("Quantidade de ciclos: %" PRIu64 "\n", total);
    else
        puts("Falha na execução da funcionalidade.");
    destruir_grafo(rede);
}

// Os dados de origem têm velocidades inteiras em M ou G. O fator 1024 torna
// a conversão exata e permite somar capacidades na menor unidade do arquivo.
static uint64_t peso_em_mbps(double peso_gbps) {
    return (uint64_t)(peso_gbps * GRAFO_MBPS_POR_GBPS);
}

typedef struct {
    size_t destino;
    size_t seguinte;
    uint64_t capacidade;
} arco_residual;

typedef struct {
    size_t quantidade;
    size_t *cabecas;
    arco_residual *arcos;
    size_t *pais;
    size_t *fila;
} rede_residual;

// Libera também uma rede que só teve parte de sua memória alocada.
static void liberar_residual(rede_residual *residual) {
    free(residual->fila);
    free(residual->pais);
    free(residual->arcos);
    free(residual->cabecas);
}

// Reserva os dois arcos de cada enlace juntos. A capacidade reversa inicial é
// igual à direta porque o enlace original é não direcionado.
static int montar_residual(const grafo *rede, rede_residual *residual) {
    size_t quantidade = quantidade_vertices(rede), total = 0;
    residual->quantidade = quantidade;

    // Conta os enlaces uma única vez pela menor ponta; laços não transportam fluxo.
    for (size_t i = 0; i < quantidade; i++) {
        const adjacencia_grafo *aresta = primeira_adjacencia(rede, i);
        // A adjacência da ponta menor reserva os dois arcos do enlace.
        while (aresta != NULL) {
            size_t vizinho;
            aresta = ler_adjacencia(aresta, &vizinho, NULL);
            if (i < vizinho) {
                if (total > SIZE_MAX - 2)
                    return 0;
                total += 2;
            }
        }
    }
    residual->cabecas = calloc(quantidade, sizeof(*residual->cabecas));
    residual->pais = calloc(quantidade, sizeof(*residual->pais));
    residual->fila = calloc(quantidade, sizeof(*residual->fila));
    residual->arcos = total == 0 ? NULL : calloc(total, sizeof(*residual->arcos));
    if (residual->cabecas == NULL || residual->pais == NULL || residual->fila == NULL ||
        (total > 0 && residual->arcos == NULL))
        return 0;

    // SIZE_MAX encerra a lista de arcos residuais de cada vértice.
    for (size_t i = 0; i < quantidade; i++)
        residual->cabecas[i] = SIZE_MAX;
    size_t proximo = 0;
    // O par consecutivo permite encontrar o arco inverso alternando o bit menos significativo.
    for (size_t i = 0; i < quantidade; i++) {
        const adjacencia_grafo *aresta = primeira_adjacencia(rede, i);
        // A ponta menor instala o par de arcos com a capacidade original em ambos os sentidos.
        while (aresta != NULL) {
            size_t vizinho;
            double peso;
            aresta = ler_adjacencia(aresta, &vizinho, &peso);
            if (i >= vizinho)
                continue;
            uint64_t capacidade = peso_em_mbps(peso);
            residual->arcos[proximo] = (arco_residual){vizinho, residual->cabecas[i], capacidade};
            residual->cabecas[i] = proximo++;
            residual->arcos[proximo] = (arco_residual){i, residual->cabecas[vizinho], capacidade};
            residual->cabecas[vizinho] = proximo++;
        }
    }
    return 1;
}

// A BFS registra o arco de chegada de cada vértice. Com capacidade positiva,
// a cadeia de pais descreve um caminho aumentante de Ford–Fulkerson.
static int buscar_caminho(rede_residual *residual, size_t origem, size_t destino,
                          int exigir_capacidade) {
    // O marcador distingue os vértices ainda fora da fila.
    for (size_t i = 0; i < residual->quantidade; i++)
        residual->pais[i] = SIZE_MAX;
    size_t inicio = 0, fim = 0;
    residual->fila[fim++] = origem;
    // A fila expande os vértices em camadas até alcançar o destino ou esgotar os alcançáveis.
    while (inicio < fim) {
        size_t atual = residual->fila[inicio++];
        // Apenas um arco por vizinho pode torná-lo filho nesta busca.
        for (size_t i = residual->cabecas[atual]; i != SIZE_MAX; i = residual->arcos[i].seguinte) {
            const arco_residual *arco = &residual->arcos[i];
            if ((exigir_capacidade && arco->capacidade == 0) || arco->destino == origem ||
                residual->pais[arco->destino] != SIZE_MAX)
                continue;
            residual->pais[arco->destino] = i;
            if (arco->destino == destino)
                return 1;
            residual->fila[fim++] = arco->destino;
        }
    }
    return 0;
}

// Calcula o fluxo máximo entre pontas distintas. As capacidades temporárias
// pertencem apenas a esta consulta, inclusive se for repetida logo depois.
static int fluxo_maximo(const grafo *rede, size_t origem, size_t destino, uint64_t *total) {
    if (origem == destino)
        return CONSULTA_AUSENTE;
    rede_residual residual = {0};
    if (!montar_residual(rede, &residual)) {
        liberar_residual(&residual);
        return CONSULTA_ERRO;
    }
    int resultado = CONSULTA_OK;
    *total = 0;
    // Cada aumento satura pelo menos um arco do caminho encontrado na BFS.
    while (buscar_caminho(&residual, origem, destino, 1)) {
        size_t atual = destino;
        uint64_t aumento = UINT64_MAX;
        // Percorre os pais do destino até a origem para obter o gargalo.
        while (atual != origem) {
            size_t indice = residual.pais[atual];
            if (residual.arcos[indice].capacidade < aumento)
                aumento = residual.arcos[indice].capacidade;
            atual = residual.arcos[indice ^ 1].destino;
        }
        if (aumento > UINT64_MAX - *total) {
            resultado = CONSULTA_ERRO;
            break;
        }
        *total += aumento;
        atual = destino;
        // Atualiza a capacidade de ida e a de cancelamento no mesmo par de arcos.
        while (atual != origem) {
            size_t indice = residual.pais[atual];
            residual.arcos[indice].capacidade -= aumento;
            residual.arcos[indice ^ 1].capacidade += aumento;
            atual = residual.arcos[indice ^ 1].destino;
        }
    }
    if (*total == 0 && !buscar_caminho(&residual, origem, destino, 0))
        resultado = CONSULTA_AUSENTE;
    liberar_residual(&residual);
    return resultado;
}

// A fração em Gbps é sempre múltipla de 1/1024. Mantê-la separada evita perder 1 Mbps
// quando a parte inteira do caminho ocupa todos os algarismos significativos de um double.
typedef struct {
    uint64_t inteira;
    double fracao;
} distancia_gbps;

// Soma dois trechos em Gbps e mantém a fração no intervalo [0, 1).
// Mesmo dois caminhos simples cabem na parte inteira: os IDs e as velocidades são int32_t.
static distancia_gbps somar_gbps(distancia_gbps a, distancia_gbps b) {
    distancia_gbps soma = {
        .inteira = a.inteira + b.inteira,
        .fracao = a.fracao + b.fracao,
    };
    if (soma.fracao >= 1) {
        soma.fracao -= 1;
        soma.inteira++;
    }
    return soma;
}

// Compara a parte inteira primeiro e usa a fração para desempatar as distâncias.
static int distancia_menor(distancia_gbps a, distancia_gbps b) {
    if (a.inteira != b.inteira)
        return a.inteira < b.inteira;
    return a.fracao < b.fracao;
}

// Converte a soma final para a saída. Retorna zero se o total em Mbps não cabe em uint64_t.
static int distancia_em_mbps(distancia_gbps soma, uint64_t *mbps) {
    if (soma.inteira > UINT64_MAX / GRAFO_MBPS_POR_GBPS)
        return 0;
    *mbps = soma.inteira * GRAFO_MBPS_POR_GBPS + peso_em_mbps(soma.fracao);
    return 1;
}

typedef struct {
    distancia_gbps distancia;
    int alcancado;
    int definitivo;
} marca_distancia;

// Calcula o menor trecho em Gbps. Retorna CONSULTA_OK, CONSULTA_AUSENTE ou CONSULTA_ERRO.
static int dijkstra(const grafo *rede, size_t origem, size_t destino, distancia_gbps *distancia) {
    size_t quantidade = quantidade_vertices(rede);
    marca_distancia *marcas = calloc(quantidade, sizeof(*marcas));
    if (marcas == NULL)
        return CONSULTA_ERRO;
    marcas[origem].alcancado = 1;
    int resultado = CONSULTA_AUSENTE;
    // Fixa a menor distância provisória antes de relaxar os vizinhos desse vértice.
    for (;;) {
        size_t atual = quantidade;
        // Entre os vértices já alcançados, escolhe o de menor distância ainda provisória.
        for (size_t i = 0; i < quantidade; i++) {
            if (!marcas[i].alcancado || marcas[i].definitivo)
                continue;
            if (atual == quantidade ||
                distancia_menor(marcas[i].distancia, marcas[atual].distancia))
                atual = i;
        }
        if (atual == quantidade)
            break;
        if (atual == destino) {
            *distancia = marcas[atual].distancia;
            resultado = CONSULTA_OK;
            break;
        }
        marcas[atual].definitivo = 1;
        const adjacencia_grafo *aresta = primeira_adjacencia(rede, atual);
        // Os pesos são não negativos, portanto os vértices definitivos já estão resolvidos.
        while (aresta != NULL) {
            size_t vizinho;
            double peso;
            aresta = ler_adjacencia(aresta, &vizinho, &peso);
            if (marcas[vizinho].definitivo)
                continue;
            distancia_gbps enlace = {
                .inteira = (uint64_t)peso,
                .fracao = peso - (uint64_t)peso,
            };
            distancia_gbps nova = somar_gbps(marcas[atual].distancia, enlace);
            if (!marcas[vizinho].alcancado || distancia_menor(nova, marcas[vizinho].distancia)) {
                marcas[vizinho].alcancado = 1;
                marcas[vizinho].distancia = nova;
            }
        }
    }
    free(marcas);
    return resultado;
}

// Devolve o estado da consulta e, em sucesso, a soma em Gbps. Pontas iguais admitem trecho zero.
static int caminho_com_parada(const grafo *rede, size_t origem, size_t destino, size_t parada,
                              distancia_gbps *total) {
    distancia_gbps primeira, segunda;
    int resultado = dijkstra(rede, origem, parada, &primeira);
    if (resultado != CONSULTA_OK)
        return resultado;
    resultado = dijkstra(rede, parada, destino, &segunda);
    if (resultado != CONSULTA_OK)
        return resultado;
    *total = somar_gbps(primeira, segunda);
    return CONSULTA_OK;
}

// Consome um inteiro decimal da entrada, inclusive o sinal, e verifica sua faixa.
static int ler_inteiro_consulta(int32_t *valor) {
    int c;
    // Desconsidera os separadores entre o número da consulta e seus IDs.
    do {
        c = getchar();
    } while (c != EOF && isspace(c));
    int negativo = c == '-';
    if (negativo || c == '+')
        c = getchar();
    if (c == EOF || !isdigit(c))
        return 0;
    int64_t numero = 0;
    int64_t limite = negativo ? -(int64_t)INT32_MIN : INT32_MAX;
    // A validação precede a multiplicação e aceita todo o intervalo de int32_t.
    do {
        int digito = c - '0';
        if (numero > (limite - digito) / 10)
            return 0;
        numero = numero * 10 + digito;
        c = getchar();
    } while (c != EOF && isdigit(c));
    if (c != EOF && !isspace(c))
        return 0;
    *valor = (int32_t)(negativo ? -numero : numero);
    return 1;
}

// Lê as consultas do lote e preserva as unidades e as mensagens próprias de cada comando.
static void executar_consultas(const entrada_rede *entrada, int quantidade, int com_parada) {
    grafo *rede = carregar_grafo(entrada);
    int ok = rede != NULL && quantidade >= 0;
    // O grafo é carregado uma vez; cada linha recebe estado de cálculo independente.
    for (int i = 0; ok && i < quantidade; i++) {
        int32_t numero, id_origem, id_destino, id_parada = 0;
        if (!ler_inteiro_consulta(&numero) || numero != i + 1 ||
            !ler_inteiro_consulta(&id_origem) || !ler_inteiro_consulta(&id_destino) ||
            (com_parada && !ler_inteiro_consulta(&id_parada))) {
            ok = 0;
            break;
        }
        size_t origem, destino, parada;
        uint64_t total_mbps;
        int resultado = CONSULTA_AUSENTE;
        if (localizar_vertice(rede, id_origem, &origem) &&
            localizar_vertice(rede, id_destino, &destino)) {
            if (!com_parada) {
                resultado = fluxo_maximo(rede, origem, destino, &total_mbps);
            } else if (localizar_vertice(rede, id_parada, &parada)) {
                distancia_gbps caminho;
                resultado = caminho_com_parada(rede, origem, destino, parada, &caminho);
                if (resultado == CONSULTA_OK && !distancia_em_mbps(caminho, &total_mbps))
                    resultado = CONSULTA_ERRO;
            }
        }
        if (resultado == CONSULTA_ERRO) {
            ok = 0;
            break;
        }
        if (com_parada)
            printf("Comprimento do caminho entre %" PRId32 " e %" PRId32 " parando em %" PRId32
                   ": ", id_origem, id_destino, id_parada);
        else
            printf("Fluxo máximo entre %" PRId32 " e %" PRId32 ": ", id_origem, id_destino);
        if (resultado == CONSULTA_AUSENTE)
            puts("-1");
        else
            printf("%" PRIu64 " Mbps\n", total_mbps);
    }
    if (!ok)
        puts("Falha na execução da funcionalidade.");
    destruir_grafo(rede);
}

// Compartilha a topologia entre todas as consultas de fluxo máximo deste comando.
void funcionalidade19(const entrada_rede *entrada, int quantidade_consultas) {
    executar_consultas(entrada, quantidade_consultas, 0);
}

// Compartilha a topologia entre todas as consultas com parada obrigatória deste comando.
void funcionalidade20(const entrada_rede *entrada, int quantidade_consultas) {
    executar_consultas(entrada, quantidade_consultas, 1);
}
