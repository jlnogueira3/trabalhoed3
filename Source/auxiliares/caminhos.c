// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "caminhos.h"

#include <stdlib.h>

// Soma duas distâncias e mantém a fração no intervalo [0, 1)
static distancia_gbps somar_gbps(distancia_gbps a, distancia_gbps b) {
    distancia_gbps soma = {a.inteira + b.inteira, a.fracao + b.fracao};
    if (soma.fracao >= 1) {
        soma.fracao -= 1;
        soma.inteira++;
    }
    return soma;
}

// Compara primeiro a parte inteira e usa a fração para desempatar
static int distancia_menor(distancia_gbps a, distancia_gbps b) {
    if (a.inteira != b.inteira)
        return a.inteira < b.inteira;
    return a.fracao < b.fracao;
}

// Estado de cada vértice no Dijkstra
typedef struct {
    distancia_gbps distancia;
    int alcancado;   // já tem uma distância provisória
    int definitivo;  // a menor distância já foi fixada
} marca_distancia;

// Dijkstra da origem até o destino, com pesos não negativos. Guarda em *distancia o menor
// comprimento. Retorna CONSULTA_OK, CONSULTA_AUSENTE (destino inalcançável) ou CONSULTA_ERRO
static int dijkstra(const grafo *rede, size_t origem, size_t destino, distancia_gbps *distancia) {
    size_t quantidade = rede->quantidade;
    marca_distancia *marcas = calloc(quantidade, sizeof(*marcas));
    if (marcas == NULL)
        return CONSULTA_ERRO;
    marcas[origem].alcancado = 1;
    int resultado = CONSULTA_AUSENTE;

    // Cada iteração fixa o vértice alcançado de menor distância e relaxa os seus vizinhos
    for (;;) {
        // Escolhe, entre os alcançados ainda não fixados, o de menor distância
        size_t atual = quantidade;
        for (size_t i = 0; i < quantidade; i++) {
            if (!marcas[i].alcancado || marcas[i].definitivo)
                continue;
            if (atual == quantidade ||
                distancia_menor(marcas[i].distancia, marcas[atual].distancia))
                atual = i;
        }
        if (atual == quantidade)
            break; // o destino não é alcançável
        if (atual == destino) {
            *distancia = marcas[atual].distancia;
            resultado = CONSULTA_OK;
            break;
        }
        marcas[atual].definitivo = 1;

        // Relaxa cada vizinho ainda não fixado
        for (const adjacencia_grafo *no = rede->vertices[atual].primeira; no; no = no->proxima) {
            size_t vizinho = no->destino;
            if (marcas[vizinho].definitivo)
                continue;
            distancia_gbps enlace = {(uint64_t)no->peso_gbps,
                                     no->peso_gbps - (uint64_t)no->peso_gbps};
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

// Soma em *total os menores caminhos origem -> parada e parada -> destino. O caminho completo
// pode repetir PoPs (caso 9 do run.codes). Retorna o primeiro resultado diferente de CONSULTA_OK
// ou CONSULTA_OK
int caminho_com_parada(const grafo *rede, size_t origem, size_t destino, size_t parada,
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
