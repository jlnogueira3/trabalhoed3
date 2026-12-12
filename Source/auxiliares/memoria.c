// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "memoria.h"

#include <stdlib.h>
#include <string.h>

// Dobra a capacidade até comportar 'necessario'. Só realoca quando falta espaço
void *reservar_vetor(void *vetor, size_t *capacidade, size_t necessario, size_t tamanho) {
    if (necessario <= *capacidade)
        return vetor;
    size_t nova = *capacidade == 0 ? CAPACIDADE_INICIAL : *capacidade * 2;
    if (nova < necessario)
        nova = necessario;
    void *novo = realloc(vetor, nova * tamanho);
    if (novo != NULL)
        *capacidade = nova;
    return novo;
}

// Aloca o tamanho exato do texto, incluindo o '\0'
char *copiar_texto(const char *texto) {
    char *copia = malloc(strlen(texto) + 1);
    if (copia != NULL)
        strcpy(copia, texto);
    return copia;
}
