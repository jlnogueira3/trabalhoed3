// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

#include "pops/pops.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arquivo.h"
#include "entrada.h"
#include "memoria.h"

// Tamanho do buffer de lixo usado na escrita em blocos
#define BLOCO_LIXO 64

// Valores da especificação para um arquivo novo. Só é usada quando o arquivo é criado
// (funcionalidades 8 e 15)
void inicializar_cabecalho_pops(cabecalho_pops *cabecalho) {
    cabecalho->status = STATUS_INCONSISTENTE; // arquivo em construção
    cabecalho->topoLista = -1;
    cabecalho->proxByteOffset = CABECALHO_POPS;
    cabecalho->nroRegRem = 0;
    cabecalho->nroPoPs = 0;
}

// Lê o cabeçalho a partir da posição corrente (byte 0, logo após o fopen)
int leitura_cabecalho_pops(FILE *f, cabecalho_pops *cabecalho) {
    // Primeiro só o status: se o arquivo estiver inconsistente, os demais campos não são lidos
    if (!ler_status(f))
        return 0;
    cabecalho->status = STATUS_CONSISTENTE;

    // Arquivo consistente: lê o restante do cabeçalho, na ordem do disco
    return fread(&cabecalho->topoLista, sizeof(int64_t), 1, f) == 1 &&
           fread(&cabecalho->proxByteOffset, sizeof(int64_t), 1, f) == 1 &&
           fread(&cabecalho->nroRegRem, sizeof(int32_t), 1, f) == 1 &&
           fread(&cabecalho->nroPoPs, sizeof(int32_t), 1, f) == 1;
}

// Os campos são gravados um a um, para não levar o preenchimento da struct para o arquivo
int escrever_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho) {
    return fwrite(&cabecalho->status, sizeof(char), 1, f) == 1 &&
           fwrite(&cabecalho->topoLista, sizeof(int64_t), 1, f) == 1 &&
           fwrite(&cabecalho->proxByteOffset, sizeof(int64_t), 1, f) == 1 &&
           fwrite(&cabecalho->nroRegRem, sizeof(int32_t), 1, f) == 1 &&
           fwrite(&cabecalho->nroPoPs, sizeof(int32_t), 1, f) == 1;
}

// O cabeçalho fica no byte 0: volta ao início, regrava e força a gravação no disco
int salvar_cabecalho_pops(FILE *f, const cabecalho_pops *cabecalho) {
    return fseek(f, 0, SEEK_SET) == 0 && escrever_cabecalho_pops(f, cabecalho) && fflush(f) == 0;
}

// Acesso direto a um byte offset (índice, lista de removidos ou regravação de um registro)
int posicionar_pops(FILE *f, int64_t pos) {
    return pos >= 0 && fseek(f, (long)pos, SEEK_SET) == 0;
}

// Lê uma string terminada por '|'. 'restante' limita a leitura ao espaço do registro, para que
// uma string sem delimitador não avance sobre o registro seguinte
// Retorna a string alocada ou NULL em erro
static char *ler_nome_pops(FILE *f, int32_t *restante) {
    size_t tamanho = 0, capacidade = 0;
    char *nome = NULL;

    // Lê um caractere por vez até o delimitador; o vetor cresce quando enche
    while (*restante > 0) {
        int c = fgetc(f);
        (*restante)--;
        if (c == EOF)
            break;
        char *novo = reservar_vetor(nome, &capacidade, tamanho + 1, sizeof(char));
        if (novo == NULL)
            break;
        nome = novo;
        if (c == '|') {
            nome[tamanho] = '\0';
            return nome;
        }
        nome[tamanho++] = (char)c;
    }
    free(nome);
    return NULL;
}

// Libera os nomes e zera os ponteiros, evitando liberação dupla
void destroi_dados_pops(dados_pops *dado) {
    free(dado->nomePoPs);
    free(dado->nomePais);
    dado->nomePoPs = NULL;
    dado->nomePais = NULL;
}

// Lê o registro da posição corrente. O cursor só é movido com fseek para pular bytes que não
// são lidos: o conteúdo de um removido e, se pular_sobra = 1, a sobra de lixo de um ativo
static int ler_registro_corrente(FILE *f, dados_pops *dado, int pular_sobra) {
    // Os ponteiros começam nulos para que a liberação seja segura em qualquer caso de erro
    dado->nomePoPs = NULL;
    dado->nomePais = NULL;

    // removido e tamanhoRegistro são lidos em qualquer registro: o tamanho diz onde está o próximo
    if (fread(&dado->removido, sizeof(char), 1, f) != 1 ||
        fread(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) != 1)
        return 0;
    if ((dado->removido != REGISTRO_ATIVO && dado->removido != REGISTRO_REMOVIDO) ||
        dado->tamanhoRegistro < REGISTRO_POPS_MINIMO)
        return 0;

    // Registro removido: o conteúdo não é lido, os bytes restantes são pulados
    if (dado->removido == REGISTRO_REMOVIDO)
        return fseek(f, dado->tamanhoRegistro - OFFSET_ENCADEAMENTO_POPS, SEEK_CUR) == 0;

    // Registro ativo: campos fixos e depois os dois nomes, na ordem do disco
    if (fread(&dado->encadeamentoLista, sizeof(int64_t), 1, f) != 1 ||
        fread(&dado->idPoPs, sizeof(int32_t), 1, f) != 1 ||
        fread(dado->siglaPais, sizeof(char), 2, f) != 2)
        return 0;
    dado->siglaPais[2] = '\0';
    int32_t restante = dado->tamanhoRegistro - TAM_FIXO_ATE_NOMES_POPS;
    dado->nomePoPs = ler_nome_pops(f, &restante);
    if (dado->nomePoPs != NULL)
        dado->nomePais = ler_nome_pops(f, &restante);
    if (dado->nomePais == NULL) {
        destroi_dados_pops(dado);
        return 0;
    }

    // Se o registro ocupa um espaço reaproveitado maior que ele (Worst Fit), o fim do espaço é
    // lixo '$'. Na leitura sequencial, esse é o único caso em que um registro ativo precisa de
    // fseek para chegar ao próximo
    if (pular_sobra && restante > 0 && fseek(f, restante, SEEK_CUR) != 0) {
        destroi_dados_pops(dado);
        return 0;
    }
    return 1;
}

// Leitura sequencial: pula a sobra para deixar o cursor no próximo registro
int ler_proximo_pops(FILE *f, dados_pops *dado) {
    return ler_registro_corrente(f, dado, 1);
}

// Acesso direto: posiciona no byte offset e lê o registro
int ler_registro_pops(FILE *f, int64_t pos, dados_pops *dado) {
    if (!posicionar_pops(f, pos)) {
        dado->nomePoPs = NULL;
        dado->nomePais = NULL;
        return 0;
    }
    return ler_registro_corrente(f, dado, 0);
}

// Lê só os campos de controle do registro em pos (usada na lista de removidos)
int ler_controle_pops(FILE *f, int64_t pos, dados_pops *dado) {
    return posicionar_pops(f, pos) && fread(&dado->removido, sizeof(char), 1, f) == 1 &&
           fread(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) == 1 &&
           fread(&dado->encadeamentoLista, sizeof(int64_t), 1, f) == 1;
}

// O leitor vai do primeiro registro até o proxByteOffset do cabeçalho
void iniciar_leitor_pops(leitor_pops *leitor, FILE *f, const cabecalho_pops *cabecalho) {
    leitor->arquivo = f;
    leitor->posicao = CABECALHO_POPS;
    leitor->fim = cabecalho->proxByteOffset;
}

// Leitura sequencial: o tamanhoRegistro de cada registro diz onde começa o próximo
int proximo_pop(leitor_pops *leitor, dados_pops *dado, int64_t *pos) {
    // Avança registro a registro; os removidos são pulados por ler_proximo_pops
    while (leitor->posicao < leitor->fim) {
        int64_t inicio = leitor->posicao;
        if (!ler_proximo_pops(leitor->arquivo, dado))
            return LEITOR_ERRO;
        leitor->posicao += dado->tamanhoRegistro;
        if (dado->removido == REGISTRO_ATIVO) {
            if (pos != NULL)
                *pos = inicio;
            return LEITOR_DADO;
        }
    }
    // O último registro precisa terminar exatamente no fim da área de dados
    return leitor->posicao == leitor->fim ? LEITOR_FIM : LEITOR_ERRO;
}

// A sigla nula ocupa dois '$' no disco
void preencher_sigla_pops(char sigla[3], const char *valor) {
    sigla[0] = valor[0] == '\0' ? LIXO_POPS : valor[0];
    sigla[1] = valor[0] == '\0' || valor[1] == '\0' ? LIXO_POPS : valor[1];
    sigla[2] = '\0';
}

// Espaço usado: parte fixa mínima (com os dois '|') mais o tamanho dos nomes
int32_t tamanho_dados_pops(const dados_pops *dado) {
    return (int32_t)(REGISTRO_POPS_MINIMO + strlen(dado->nomePoPs) + strlen(dado->nomePais));
}

// Grava o lixo em blocos de um buffer cheio de '$', em vez de um byte por vez
int escrever_lixo_pops(FILE *f, int32_t quantidade) {
    char lixo[BLOCO_LIXO];
    memset(lixo, LIXO_POPS, sizeof(lixo));
    // Cada iteração grava no máximo um bloco do buffer
    while (quantidade > 0) {
        size_t parte = quantidade < BLOCO_LIXO ? (size_t)quantidade : sizeof(lixo);
        if (fwrite(lixo, sizeof(char), parte, f) != parte)
            return 0;
        quantidade -= (int32_t)parte;
    }
    return 1;
}

// Grava o registro na posição corrente. Se ele ocupa um espaço maior (reaproveitado), a sobra
// recebe '$' e o tamanhoRegistro continua sendo o do espaço
int escrever_registro_pops(FILE *f, const dados_pops *dado) {
    char delimitador = '|';
    size_t nome = strlen(dado->nomePoPs), pais = strlen(dado->nomePais);
    int32_t usado = tamanho_dados_pops(dado);
    if (usado > dado->tamanhoRegistro)
        return 0;
    return fwrite(&dado->removido, sizeof(char), 1, f) == 1 &&
           fwrite(&dado->tamanhoRegistro, sizeof(int32_t), 1, f) == 1 &&
           fwrite(&dado->encadeamentoLista, sizeof(int64_t), 1, f) == 1 &&
           fwrite(&dado->idPoPs, sizeof(int32_t), 1, f) == 1 &&
           fwrite(dado->siglaPais, sizeof(char), 2, f) == 2 &&
           fwrite(dado->nomePoPs, sizeof(char), nome, f) == nome &&
           fwrite(&delimitador, sizeof(char), 1, f) == 1 &&
           fwrite(dado->nomePais, sizeof(char), pais, f) == pais &&
           fwrite(&delimitador, sizeof(char), 1, f) == 1 &&
           escrever_lixo_pops(f, dado->tamanhoRegistro - usado);
}

// Nomes vazios e sigla "$$" são valores nulos. Uma sigla de um caractere é exibida sem o '$'
// que a completa no disco
void imprimir_campos_pops(const dados_pops *dado) {
    printf("%d %s %s ", (int)dado->idPoPs, dado->nomePoPs[0] == '\0' ? "NULO" : dado->nomePoPs,
           dado->nomePais[0] == '\0' ? "NULO" : dado->nomePais);
    if (dado->siglaPais[0] == LIXO_POPS)
        printf("NULO");
    else
        printf("%.*s", dado->siglaPais[1] == LIXO_POPS ? 1 : 2, dado->siglaPais);
}

// Uma linha por registro
void print_dados_pops(const dados_pops *dado) {
    imprimir_campos_pops(dado);
    putchar('\n');
}

// Compara cada critério com o campo correspondente
int atende_criterios_pops(const dados_pops *dado, const campo_valor *criterios, int quantidade) {
    // Basta um critério falhar para o registro não atender
    for (int i = 0; i < quantidade; i++) {
        const char *chave = criterios[i].chave, *valor = criterios[i].valor;
        int32_t id;
        char sigla[3];
        int atende;
        if (strcmp(chave, "idPoPs") == 0) {
            // idPoPs nunca é nulo: NULO ou um valor que não é inteiro não atende
            atende = converter_inteiro(valor, &id) && dado->idPoPs == id;
        } else if (strcmp(chave, "nomePoPs") == 0) {
            atende = strcmp(dado->nomePoPs, valor) == 0;
        } else if (strcmp(chave, "nomePais") == 0) {
            atende = strcmp(dado->nomePais, valor) == 0;
        } else if (strcmp(chave, "siglaPais") == 0) {
            preencher_sigla_pops(sigla, valor);
            atende = strlen(valor) <= 2 && strcmp(dado->siglaPais, sigla) == 0;
        } else {
            atende = 0;
        }
        if (!atende)
            return 0;
    }
    return 1;
}

// '|' é o delimitador dos nomes no arquivo, então não pode aparecer dentro de um nome
int nome_pops_valido(const char *nome) {
    return strchr(nome, '|') == NULL;
}
