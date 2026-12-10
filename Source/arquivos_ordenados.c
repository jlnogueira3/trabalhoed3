/*
 * Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
 *             José Eduardo Constantino Nordemann (NUSP 16877738)
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "../Headers/arquivos_ordenados.h"

#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "../Headers/cabecalho.h"
#include "../Headers/erros.h"
#include "../Headers/fornecidas.h"
#include "../Headers/pops_arquivo.h"
#include "../Headers/pops_entrada.h"
#include "../Headers/pops_registro.h"
#include "../Headers/registro.h"

enum { TIPO_CONEXOES = 1, TIPO_POPS = 2 };
#define ERRO_LEITOR (-1)
#define FIM_LEITOR 0
#define DADO_LEITOR 1
#define TAM_INTEIRO_DECIMAL sizeof("-2147483648")

typedef struct {
    FILE *arquivo;
    int restantes;
} leitor_conexoes;

typedef struct {
    FILE *arquivo;
    int64_t posicao;
    int64_t fim;
} leitor_pops;

// Confere o limite físico antes da varredura. Um seek sobre o lixo de um removido pode
// ultrapassar o fim do arquivo sem produzir erro.
static int arquivo_contem(FILE *arquivo, int64_t bytes) {
#ifdef _WIN32
    struct _stati64 estado;
    return _fstati64(_fileno(arquivo), &estado) == 0 && estado.st_size >= bytes;
#else
    struct stat estado;
    return fstat(fileno(arquivo), &estado) == 0 && estado.st_size >= bytes;
#endif
}

// Lê o cabeçalho fixo e deixa o cursor logo após ele. O leitor não fecha o arquivo.
static int iniciar_leitor_conexoes(leitor_conexoes *leitor, FILE *arquivo) {
    registro_cabecalho cabecalho;
    if (!leitura_cabecalho(arquivo, &cabecalho) || cabecalho.proxRRN < 0)
        return 0;
    leitor->arquivo = arquivo;
    leitor->restantes = cabecalho.proxRRN;
    return arquivo_contem(arquivo, TAM_CABECALHO + (int64_t)cabecalho.proxRRN * TAM_REGISTRO);
}

// Lê o cabeçalho variável e conserva o limite absoluto que o leitor de PoPs exige.
static int iniciar_leitor_pops(leitor_pops *leitor, FILE *arquivo) {
    cabecalho_pops cabecalho;
    if (!leitura_cabecalho_pops(arquivo, &cabecalho))
        return 0;
    leitor->arquivo = arquivo;
    leitor->posicao = CABECALHO_POPS;
    leitor->fim = cabecalho.proxByteOffset;
    return arquivo_contem(arquivo, leitor->fim);
}

// Retorna ativo, fim ou erro. O leitor de registro já avança um RRN, inclusive para removidos.
static int proxima_conexao(leitor_conexoes *leitor, registro_dados *dado) {
    // Restantes inclui posições físicas, mesmo quando o registro está removido.
    while (leitor->restantes > 0) {
        int leitura = leitura_dados(dado, leitor->arquivo);
        leitor->restantes--;
        if (leitura == LEITURA_ERRO)
            return ERRO_LEITOR;
        if (leitura == LEITURA_OK)
            return dado->removido == REGISTRO_ATIVO ? DADO_LEITOR : ERRO_LEITOR;
    }
    return FIM_LEITOR;
}

// Retorna ativo, fim ou erro. Os nomes do registro ativo passam a pertencer ao chamador.
static int proximo_pop(leitor_pops *leitor, dados_pops *dado) {
    // O tamanho físico inclui a eventual sobra de um espaço reaproveitado.
    while (leitor->posicao < leitor->fim) {
        if (!leitura_dados_pops(leitor->arquivo, leitor->posicao, leitor->fim, dado))
            return ERRO_LEITOR;
        leitor->posicao += dado->tamanhoRegistro;
        if (dado->removido == REGISTRO_ATIVO)
            return DADO_LEITOR;
    }
    return FIM_LEITOR;
}

// Reserva lugar para mais um elemento. Em erro, o vetor anterior continua com o chamador.
static void *reservar_elemento(void *vetor, size_t usados, size_t *capacidade, size_t tamanho) {
    if (usados < *capacidade)
        return vetor;
    if (*capacidade > SIZE_MAX / tamanho / 2)
        return NULL;
    size_t nova_capacidade = *capacidade == 0 ? 16 : *capacidade * 2;
    void *novo = realloc(vetor, nova_capacidade * tamanho);
    if (novo != NULL)
        *capacidade = nova_capacidade;
    return novo;
}

// Abre o destino sem truncar. Compara a identidade dos arquivos abertos, inclusive para links
// e caminhos equivalentes. Só depois zera o destino e devolve o stream de escrita.
static FILE *abrir_saida_distinta(FILE *entrada, const char *saida) {
    FILE *arquivo = NULL;
#ifdef _WIN32
    int descritor = _open(saida, _O_WRONLY | _O_CREAT | _O_BINARY, _S_IREAD | _S_IWRITE);
    if (descritor < 0)
        return NULL;
    BY_HANDLE_FILE_INFORMATION origem, destino;
    HANDLE identificador_origem = (HANDLE)(intptr_t)_get_osfhandle(_fileno(entrada));
    HANDLE identificador_destino = (HANDLE)(intptr_t)_get_osfhandle(descritor);
    if (GetFileInformationByHandle(identificador_origem, &origem) &&
        GetFileInformationByHandle(identificador_destino, &destino) &&
        (origem.dwVolumeSerialNumber != destino.dwVolumeSerialNumber ||
         origem.nFileIndexHigh != destino.nFileIndexHigh ||
         origem.nFileIndexLow != destino.nFileIndexLow) && _chsize(descritor, 0) == 0)
        arquivo = _fdopen(descritor, "wb");
    if (arquivo == NULL)
        _close(descritor);
#else
    int descritor = open(saida, O_WRONLY | O_CREAT, 0666);
    if (descritor < 0)
        return NULL;
    struct stat origem, destino;
    if (fstat(fileno(entrada), &origem) == 0 && fstat(descritor, &destino) == 0 &&
        (origem.st_dev != destino.st_dev || origem.st_ino != destino.st_ino) &&
        ftruncate(descritor, 0) == 0)
        arquivo = fdopen(descritor, "wb");
    if (arquivo == NULL)
        close(descritor);
#endif
    return arquivo;
}

typedef enum {
    CAMPO_INVALIDO, ID_POPS, ID_CONECTADO, VELOCIDADE, UNIDADE, NOME_POPS, NOME_PAIS, SIGLA
} campo_ordenacao;

typedef struct {
    campo_ordenacao *campos;
    int quantidade;
    int tipo;
} criterios_ordenacao;

// Converte o nome uma vez na entrada; o comparador trabalha apenas com os identificadores.
static campo_ordenacao identificar_campo(const char *nome, int tipo) {
    if (strcmp(nome, "idPoPs") == 0)
        return ID_POPS;
    if (tipo == TIPO_CONEXOES) {
        if (strcmp(nome, "idPoPsConectado") == 0)
            return ID_CONECTADO;
        if (strcmp(nome, "velocidade") == 0)
            return VELOCIDADE;
        if (strcmp(nome, "unidadeMedida") == 0)
            return UNIDADE;
    } else {
        if (strcmp(nome, "nomePoPs") == 0)
            return NOME_POPS;
        if (strcmp(nome, "nomePais") == 0)
            return NOME_PAIS;
        if (strcmp(nome, "siglaPais") == 0)
            return SIGLA;
    }
    return CAMPO_INVALIDO;
}

// Distribui os campos nas posições indicadas por m, independentemente da ordem das linhas.
static int ler_chaves(criterios_ordenacao *criterios) {
    // A posição zero do enum indica uma prioridade que ainda não foi preenchida.
    for (int i = 0; i < criterios->quantidade; i++) {
        char nome[40];
        int prioridade;
        if (!ler_quantidade_pops(&prioridade) || prioridade < 1 ||
            prioridade > criterios->quantidade || scanf("%39s", nome) != 1)
            return 0;
        campo_ordenacao campo = identificar_campo(nome, criterios->tipo);
        if (campo == CAMPO_INVALIDO || criterios->campos[prioridade - 1] != CAMPO_INVALIDO)
            return 0;
        criterios->campos[prioridade - 1] = campo;
    }
    return 1;
}

// Compara o valor sem subtrair inteiros que podem estar nos extremos do intervalo.
static int comparar_numero(int32_t primeiro, int32_t segundo) {
    return (primeiro > segundo) - (primeiro < segundo);
}

// Nulos vêm por último; dois nulos empatam e liberam a comparação da próxima chave.
static int comparar_texto(const char *primeiro, const char *segundo, const char *nulo) {
    int primeiro_nulo = strcmp(primeiro, nulo) == 0;
    int segundo_nulo = strcmp(segundo, nulo) == 0;
    if (primeiro_nulo || segundo_nulo)
        return primeiro_nulo - segundo_nulo;
    return strcmp(primeiro, segundo);
}

// Seleciona o campo do formato fixo, incluindo o valor ausente da velocidade e da unidade.
static int comparar_campo_conexao(const registro_dados *a, const registro_dados *b,
                                 campo_ordenacao campo) {
    switch (campo) {
        case ID_POPS:
            return comparar_numero(a->idPoPs, b->idPoPs);
        case ID_CONECTADO:
            return comparar_numero(a->idPoPsConectado, b->idPoPsConectado);
        case VELOCIDADE:
            if (a->velocidade == VALOR_NULO_INTEIRO || b->velocidade == VALOR_NULO_INTEIRO)
                return (a->velocidade == VALOR_NULO_INTEIRO) -
                       (b->velocidade == VALOR_NULO_INTEIRO);
            return comparar_numero(a->velocidade, b->velocidade);
        case UNIDADE: {
            char primeira[] = {a->unidadeMedida, '\0'};
            char segunda[] = {b->unidadeMedida, '\0'};
            return comparar_texto(primeira, segunda, "$");
        }
        default:
            return 0;
    }
}

// Compara o ID numericamente ou os textos pela ordem dos bytes, preservando os nulos de PoPs.
static int comparar_campo_pop(const dados_pops *a, const dados_pops *b, campo_ordenacao campo) {
    switch (campo) {
        case ID_POPS:
            return comparar_numero(a->idPoPs, b->idPoPs);
        case NOME_POPS:
            return comparar_texto(a->nomePoPs, b->nomePoPs, "");
        case NOME_PAIS:
            return comparar_texto(a->nomePais, b->nomePais, "");
        case SIGLA:
            return comparar_texto(a->siglaPais, b->siglaPais, "$$");
        default:
            return 0;
    }
}

// Comparador GNU: os critérios pertencem a esta execução e chegam no terceiro argumento.
static int comparar_registros(const void *a, const void *b, void *contexto) {
    const criterios_ordenacao *criterios = contexto;
    // A primeira chave diferente decide. Empates em todas as prioridades retornam zero.
    for (int i = 0; i < criterios->quantidade; i++) {
        campo_ordenacao campo = criterios->campos[i];
        int ordem = criterios->tipo == TIPO_POPS ? comparar_campo_pop(a, b, campo)
                                                 : comparar_campo_conexao(a, b, campo);
        if (ordem != 0)
            return ordem;
    }
    return 0;
}

#ifdef _WIN32
#if defined(__MINGW32__) && !defined(__MINGW64_VERSION_MAJOR)
// O MinGW clássico fornece o símbolo no CRT, mas omite o protótipo no stdlib.h.
_CRTIMP void __cdecl qsort_s(void *, size_t, size_t,
                            int (__cdecl *)(void *, const void *, const void *), void *);
#endif
// No CRT do Windows o contexto vem primeiro; os critérios e a comparação são os mesmos.
static int __cdecl comparar_windows(void *contexto, const void *a, const void *b) {
    return comparar_registros(a, b, contexto);
}
#endif

// Ordena o vetor tipado sem expor os critérios fora da chamada.
static void ordenar_vetor(void *vetor, size_t quantidade, size_t tamanho,
                         criterios_ordenacao *criterios) {
    if (quantidade < 2)
        return;
#ifdef _WIN32
    qsort_s(vetor, quantidade, tamanho, comparar_windows, criterios);
#else
    qsort_r(vetor, quantidade, tamanho, comparar_registros, criterios);
#endif
}

typedef struct {
    int32_t origem;
    int32_t destino;
} chave_primaria;

// Compara IDs, ou pares de IDs, para recompor o contador sem mudar a ordem de saída.
static int comparar_chaves_primarias(const void *a, const void *b) {
    const chave_primaria *primeira = a, *segunda = b;
    int ordem = comparar_numero(primeira->origem, segunda->origem);
    return ordem != 0 ? ordem : comparar_numero(primeira->destino, segunda->destino);
}

// Conta as chaves distintas em RAM, inclusive se os critérios pedidos não contiverem o ID.
static int contar_distintos(const void *vetor, size_t quantidade, int tipo, int *distintos) {
    *distintos = 0;
    if (quantidade == 0)
        return 1;
    if (quantidade > INT_MAX || quantidade > SIZE_MAX / sizeof(chave_primaria))
        return 0;
    chave_primaria *chaves = malloc(quantidade * sizeof(*chaves));
    if (chaves == NULL)
        return 0;
    const dados_pops *pops = vetor;
    const registro_dados *conexoes = vetor;
    // Em PoPs basta o ID; em conectaPoPs a chave é o par ordenado de IDs.
    for (size_t i = 0; i < quantidade; i++) {
        if (tipo == TIPO_POPS) {
            chaves[i].origem = pops[i].idPoPs;
            chaves[i].destino = 0;
        } else {
            chaves[i].origem = conexoes[i].idPoPs;
            chaves[i].destino = conexoes[i].idPoPsConectado;
        }
    }
    qsort(chaves, quantidade, sizeof(*chaves), comparar_chaves_primarias);
    *distintos = 1;
    // No vetor ordenado, cada mudança de chave começa um grupo distinto.
    for (size_t i = 1; i < quantidade; i++) {
        if (comparar_chaves_primarias(&chaves[i - 1], &chaves[i]) != 0)
            (*distintos)++;
    }
    free(chaves);
    return 1;
}

// Confirma os dados antes de mudar o primeiro byte e propaga falhas de seek, escrita e fclose.
static int concluir_saida(FILE *saida, int ok) {
    // O cabeçalho já contém os contadores definitivos; o último byte a mudar é o status.
    if (ok)
        ok = !ferror(saida) && fflush(saida) == 0 && fseek(saida, 0, SEEK_SET) == 0 &&
             fputc(STATUS_CONSISTENTE, saida) != EOF && fflush(saida) == 0;
    if (fclose(saida) != 0)
        ok = 0;
    return ok;
}

// Grava o cabeçalho reconstruído e todos os registros fixos na sequência definida pela 15.
static int gravar_conexoes(FILE *entrada, const char *destino, const registro_dados *vetor,
                          size_t quantidade) {
    registro_cabecalho cabecalho;
    inicializar_cabecalho(&cabecalho);
    if (!contar_distintos(vetor, quantidade, TIPO_CONEXOES, &cabecalho.nroPares))
        return 0;
    cabecalho.proxRRN = (int)quantidade;
    FILE *saida = abrir_saida_distinta(entrada, destino);
    if (saida == NULL)
        return 0;
    // Primeiro persiste o cabeçalho inconsistente; a pilha de removidos já está vazia.
    escrever_cabecalho(&cabecalho, saida);
    int ok = !ferror(saida) && fflush(saida) == 0;
    // O cursor avança um registro a cada escrita. O novo arquivo contém apenas ativos.
    for (size_t i = 0; ok && i < quantidade; i++) {
        registro_dados dado = vetor[i];
        dado.encadeamentoPilha = -1;
        escrever_dados(dado, saida);
        ok = !ferror(saida);
    }
    return concluir_saida(saida, ok);
}

// Carrega todas as conexões válidas, ordena o vetor em RAM e grava a saída em outro binário.
static int ordenar_conexoes(FILE *arquivo, const char *saida, criterios_ordenacao *criterios) {
    leitor_conexoes leitor;
    if (!iniciar_leitor_conexoes(&leitor, arquivo))
        return 0;
    registro_dados *vetor = NULL, dado;
    size_t quantidade = 0, capacidade = 0;
    int leitura;
    // A quantidade real é obtida dos registros ativos, independentemente dos removidos.
    while ((leitura = proxima_conexao(&leitor, &dado)) == DADO_LEITOR) {
        registro_dados *novo = reservar_elemento(vetor, quantidade, &capacidade, sizeof(*vetor));
        if (novo == NULL) {
            free(vetor);
            return 0;
        }
        vetor = novo;
        vetor[quantidade++] = dado;
    }
    int ok = leitura == FIM_LEITOR;
    if (ok) {
        ordenar_vetor(vetor, quantidade, sizeof(*vetor), criterios);
        ok = gravar_conexoes(arquivo, saida, vetor, quantidade);
    }
    free(vetor);
    return ok;
}

// Compacta cada registro de PoPs e grava a lista vazia de removidos e o novo limite físico.
static int gravar_pops(FILE *entrada, const char *destino, dados_pops *vetor, size_t quantidade) {
    int distintos;
    if (!contar_distintos(vetor, quantidade, TIPO_POPS, &distintos))
        return 0;
    cabecalho_pops cabecalho = {
        .status = STATUS_INCONSISTENTE,
        .topoLista = -1,
        .proxByteOffset = CABECALHO_POPS,
        .nroRegRem = 0,
        .nroPoPs = distintos,
    };
    // Cada tamanho passa a descrever só o registro ativo, sem sobra de reaproveitamento.
    for (size_t i = 0; i < quantidade; i++) {
        if (!tamanho_dados_pops(&vetor[i], &vetor[i].tamanhoRegistro) ||
            cabecalho.proxByteOffset > INT64_MAX - vetor[i].tamanhoRegistro)
            return 0;
        cabecalho.proxByteOffset += vetor[i].tamanhoRegistro;
        vetor[i].encadeamentoLista = -1;
    }
    FILE *saida = abrir_saida_distinta(entrada, destino);
    if (saida == NULL)
        return 0;
    // O cabeçalho é gravado antes dos registros e fica inconsistente durante toda a escrita.
    int ok = escrever_cabecalho_pops(saida, &cabecalho) && fflush(saida) == 0;
    int64_t posicao = CABECALHO_POPS;
    // O escritor de PoPs recebe o deslocamento absoluto no arquivo novo.
    for (size_t i = 0; ok && i < quantidade; i++) {
        ok = escrever_dados_pops(saida, posicao, &vetor[i]);
        posicao += vetor[i].tamanhoRegistro;
    }
    return concluir_saida(saida, ok);
}

// Ordena os PoPs ativos e libera todos os nomes, inclusive quando a leitura ou a saída falha.
static int ordenar_pops(FILE *arquivo, const char *saida, criterios_ordenacao *criterios) {
    leitor_pops leitor;
    if (!iniciar_leitor_pops(&leitor, arquivo))
        return 0;
    dados_pops *vetor = NULL, dado;
    size_t quantidade = 0, capacidade = 0;
    int leitura;
    // A cópia no vetor recebe a propriedade dos dois nomes alocados pela leitura.
    while ((leitura = proximo_pop(&leitor, &dado)) == DADO_LEITOR) {
        dados_pops *novo = reservar_elemento(vetor, quantidade, &capacidade, sizeof(*vetor));
        if (novo == NULL) {
            destroi_dados_pops(&dado);
            leitura = ERRO_LEITOR;
            break;
        }
        vetor = novo;
        vetor[quantidade++] = dado;
    }
    int ok = leitura == FIM_LEITOR;
    if (ok) {
        ordenar_vetor(vetor, quantidade, sizeof(*vetor), criterios);
        ok = gravar_pops(arquivo, saida, vetor, quantidade);
    }
    // Cada entrada ativa recebeu seus próprios nomes; a ordenação só os moveu no vetor.
    for (size_t i = 0; i < quantidade; i++)
        destroi_dados_pops(&vetor[i]);
    free(vetor);
    return ok;
}

// Lê m e campo para cada prioridade, escolhe o formato e só exibe a saída já fechada.
void funcionalidade15(const char *entrada, int tipo_arquivo, const char *saida,
                      int quantidade_chaves) {
    if ((tipo_arquivo != TIPO_CONEXOES && tipo_arquivo != TIPO_POPS) || quantidade_chaves < 1 ||
        entrada == NULL || saida == NULL) {
        falha_processamento_arquivo(NULL);
        return;
    }
    criterios_ordenacao criterios = {
        .campos = calloc((size_t)quantidade_chaves, sizeof(campo_ordenacao)),
        .quantidade = quantidade_chaves,
        .tipo = tipo_arquivo,
    };
    int ok = criterios.campos != NULL && ler_chaves(&criterios);
    if (ok) {
        // A origem só é aberta para leitura e conserva seu conteúdo mesmo em caso de falha.
        FILE *arquivo = fopen(entrada, "rb");
        ok = arquivo != NULL;
        if (arquivo != NULL) {
            if (tipo_arquivo == TIPO_POPS)
                ok = ordenar_pops(arquivo, saida, &criterios);
            else
                ok = ordenar_conexoes(arquivo, saida, &criterios);
            if (fclose(arquivo) != 0)
                ok = 0;
        }
    }
    free(criterios.campos);
    if (ok)
        BinarioNaTela((char *)saida);
    else
        falha_processamento_arquivo(NULL);
}

// Percorre os dois fluxos com uma conexão antecipada. O vetor emprestado ao consumidor
// é reutilizado entre grupos e ocupa espaço proporcional ao maior grupo visitado.
static int visitar_grupos(leitor_pops *pops, leitor_conexoes *conexoes,
                          int incluir_isolados, visitar_grupo_pops visitar, void *contexto) {
    registro_dados corrente;
    int estado_conexao = proxima_conexao(conexoes, &corrente);
    if (estado_conexao == ERRO_LEITOR)
        return 0;
    registro_dados *grupo = NULL;
    size_t capacidade = 0;
    int estado_pop = FIM_LEITOR;
    int ok = 1;

    // A 16 para antes de ler outro PoP quando acabam as conexões. O grafo ainda visita a cauda.
    while (estado_conexao == DADO_LEITOR || incluir_isolados) {
        dados_pops pop;
        estado_pop = proximo_pop(pops, &pop);
        if (estado_pop != DADO_LEITOR)
            break;

        // Uma chave de conexão menor já não pode casar com o PoP atual nem com os próximos.
        while (estado_conexao == DADO_LEITOR && corrente.idPoPs < pop.idPoPs)
            estado_conexao = proxima_conexao(conexoes, &corrente);

        size_t quantidade = 0;
        // Consome toda a igualdade e guarda a primeira conexão do grupo seguinte em corrente.
        while (estado_conexao == DADO_LEITOR && corrente.idPoPs == pop.idPoPs) {
            registro_dados *novo = reservar_elemento(grupo, quantidade, &capacidade,
                                                     sizeof(*grupo));
            if (novo == NULL) {
                ok = 0;
                break;
            }
            grupo = novo;
            grupo[quantidade++] = corrente;
            estado_conexao = proxima_conexao(conexoes, &corrente);
        }
        // O grupo completo ainda é entregue se a última conexão encerrou o arquivo.
        if (ok && estado_conexao != ERRO_LEITOR && (quantidade > 0 || incluir_isolados))
            ok = visitar(&pop, grupo, quantidade, contexto);
        destroi_dados_pops(&pop);
        if (!ok || estado_conexao == ERRO_LEITOR)
            break;
    }
    free(grupo);
    return ok && estado_pop != ERRO_LEITOR && estado_conexao != ERRO_LEITOR;
}

// Abre os binários de dados, confere a chave e devolve erro sem imprimir para o consumidor.
static int percorrer_arquivos(const entrada_rede *entrada, int incluir_isolados,
                              visitar_grupo_pops visitar, void *contexto) {
    if (entrada == NULL || visitar == NULL || entrada->arquivo_pops == NULL ||
        entrada->arquivo_conexoes == NULL || entrada->campo_pops == NULL ||
        entrada->campo_conexoes == NULL || strcmp(entrada->campo_pops, "idPoPs") != 0 ||
        strcmp(entrada->campo_conexoes, "idPoPs") != 0)
        return 0;
    // Os dois cabeçalhos são validados antes da primeira visita; cada cursor tem seu fim.
    FILE *arquivo_pops = fopen(entrada->arquivo_pops, "rb");
    if (arquivo_pops == NULL)
        return 0;
    FILE *arquivo_conexoes = fopen(entrada->arquivo_conexoes, "rb");
    leitor_pops pops;
    leitor_conexoes conexoes;
    int ok = arquivo_conexoes != NULL && iniciar_leitor_pops(&pops, arquivo_pops) &&
             iniciar_leitor_conexoes(&conexoes, arquivo_conexoes) &&
             visitar_grupos(&pops, &conexoes, incluir_isolados, visitar, contexto);
    if (arquivo_conexoes != NULL && fclose(arquivo_conexoes) != 0)
        ok = 0;
    if (fclose(arquivo_pops) != 0)
        ok = 0;
    return ok;
}

// Visita inclusive os grupos vazios para que o grafo conserve todos os PoPs ativos.
int percorrer_juncao(const entrada_rede *entrada, visitar_grupo_pops visitar, void *contexto) {
    return percorrer_arquivos(entrada, 1, visitar, contexto);
}

typedef struct {
    char *texto;
    size_t tamanho;
    size_t capacidade;
} texto_juncao;

// Acrescenta texto à resposta da 16 ou, sem acumulador, imprime na saída padrão da 17.
// Retorna zero em erro. A resposta conserva apenas os bytes que serão publicados.
static int escrever_texto(texto_juncao *saida, const char *texto) {
    if (saida == NULL)
        return fputs(texto, stdout) != EOF;
    size_t tamanho = strlen(texto);
    if (tamanho == 0)
        return 1;
    if (tamanho > SIZE_MAX - saida->tamanho)
        return 0;
    size_t necessario = saida->tamanho + tamanho;
    if (necessario > saida->capacidade) {
        size_t capacidade = necessario;
        if (saida->capacidade <= SIZE_MAX / 2 && saida->capacidade * 2 > necessario)
            capacidade = saida->capacidade * 2;
        char *novo = realloc(saida->texto, capacidade);
        if (novo == NULL)
            return 0;
        saida->texto = novo;
        saida->capacidade = capacidade;
    }
    memcpy(saida->texto + saida->tamanho, texto, tamanho);
    saida->tamanho = necessario;
    return 1;
}

// Escreve os campos com um espaço entre eles e preserva os espaços internos dos nomes.
static int escrever_campos(texto_juncao *saida, const char *const campos[], size_t quantidade) {
    // O primeiro campo não recebe separador; o chamador decide como terminar a linha.
    for (size_t i = 0; i < quantidade; i++) {
        if ((i > 0 && !escrever_texto(saida, " ")) || !escrever_texto(saida, campos[i]))
            return 0;
    }
    return 1;
}

// Formata o prefixo comum às duas saídas. Cada consumidor acrescenta os seus separadores.
static int escrever_campos_pop(texto_juncao *saida, const dados_pops *pop) {
    char id[TAM_INTEIRO_DECIMAL];
    snprintf(id, sizeof(id), "%" PRId32, pop->idPoPs);
    const char *campos[] = {
        id,
        pop->nomePoPs[0] ? pop->nomePoPs : "NULO",
        pop->nomePais[0] ? pop->nomePais : "NULO",
        strcmp(pop->siglaPais, "$$") == 0 ? "NULO" : pop->siglaPais,
    };
    return escrever_campos(saida, campos, sizeof(campos) / sizeof(campos[0]));
}

// Imprime o prefixo de um PoP ativo em stdout, sem espaço final nem quebra de linha.
void imprimir_campos_pop(const dados_pops *pop) {
    escrever_campos_pop(NULL, pop);
}

// Acrescenta a tripla da conexão à resposta pendente. Retorna zero em erro.
static int escrever_campos_conexao(texto_juncao *saida, const registro_dados *dado) {
    char id[TAM_INTEIRO_DECIMAL], velocidade[TAM_INTEIRO_DECIMAL];
    char unidade[] = {dado->unidadeMedida, '\0'};
    snprintf(id, sizeof(id), "%d", dado->idPoPsConectado);
    snprintf(velocidade, sizeof(velocidade), "%d", dado->velocidade);
    const char *campos[] = {
        id,
        dado->velocidade == VALOR_NULO_INTEIRO ? "NULO" : velocidade,
        dado->unidadeMedida == VALOR_NULO_CHAR ? "NULO" : unidade,
    };
    return escrever_texto(saida, " ") &&
           escrever_campos(saida, campos, sizeof(campos) / sizeof(campos[0]));
}

// Guarda apenas a linha formatada. Os registros continuam pertencendo ao percurso.
static int guardar_linha(const dados_pops *pop, const registro_dados *conexoes,
                         size_t quantidade, void *contexto) {
    texto_juncao *saida = contexto;
    if (!escrever_campos_pop(saida, pop))
        return 0;
    // O grupo da 16 tem pelo menos uma conexão e já respeita a ordem dos destinos.
    for (size_t i = 0; i < quantidade; i++) {
        if (!escrever_campos_conexao(saida, &conexoes[i]))
            return 0;
    }
    return escrever_texto(saida, "\n");
}

// Publica as linhas somente depois de percorrer a junção e fechar ambos os arquivos.
void funcionalidade16(const entrada_rede *entrada) {
    texto_juncao saida = {0};
    if (!percorrer_arquivos(entrada, 0, guardar_linha, &saida))
        falha_processamento_arquivo(NULL);
    else if (saida.tamanho == 0)
        puts("Registro inexistente.");
    else if (fwrite(saida.texto, 1, saida.tamanho, stdout) != saida.tamanho)
        falha_processamento_arquivo(NULL);
    free(saida.texto);
}
