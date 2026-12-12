// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funções de memória usadas por vários módulos: crescimento de vetores e cópia de textos
#ifndef TRABALHOED3_MEMORIA_H
#define TRABALHOED3_MEMORIA_H

#include <stddef.h>

// Capacidade do primeiro bloco de um vetor que cresce por demanda
#define CAPACIDADE_INICIAL 16

// Garante espaço para 'necessario' elementos de 'tamanho' bytes, dobrando a capacidade
// Retorna o vetor (talvez em outro endereço) ou NULL se faltar memória. Com NULL, o vetor antigo
// continua válido e *capacidade não muda
void *reservar_vetor(void *vetor, size_t *capacidade, size_t necessario, size_t tamanho);

// Retorna uma cópia alocada do texto (liberar com free) ou NULL se faltar memória
char *copiar_texto(const char *texto);

#endif // TRABALHOED3_MEMORIA_H
