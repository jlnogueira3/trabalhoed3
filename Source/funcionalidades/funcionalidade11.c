// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 11: n buscas no arquivo de PoPs. Com idPoPs entre os critérios, a busca usa o
// índice primário (busca binária); sem idPoPs, a busca é sequencial no arquivo de dados

#include <stdint.h>
#include <stdio.h>

#include "entrada.h"
#include "funcionalidades.h"
#include "indice/indice.h"
#include "pops/pops.h"

// Faz n buscas: cada uma lê m pares campo/valor e exibe os registros ativos que atendem a
// todos, ou "Registro inexistente.". Uma linha em branco separa as buscas e outra encerra a
// saída. Não altera os arquivos nem os status
void funcionalidade11(const char *binario, const char *nome_indice, int n) {
    // Somente leitura. O índice é carregado em memória e fechado logo em seguida
    FILE *f = fopen(binario, "rb");
    FILE *fi = fopen(nome_indice, "rb");
    cabecalho_pops cabecalho;
    indice_pops indice = {NULL, 0, 0, 0};
    // leitura_cabecalho_pops lê e confere o cabeçalho do arquivo de PoPs, está em pops.c
    // carregar_indice_pops carrega o arquivo de índice em memória, está em indice.c
    int ok = f != NULL && fi != NULL && leitura_cabecalho_pops(f, &cabecalho) &&
             carregar_indice_pops(fi, &indice);
    if (fi != NULL)
        fclose(fi);

    // Cada iteração é uma busca, com seus próprios critérios
    for (int i = 0; ok && i < n; i++) {
        campo_valor *criterios;
        int quantidade;
        // Na primeira busca o cursor já está no primeiro registro (logo após o cabeçalho)
        busca_pops busca;
        // ler_campos lê os pares campo/valor de uma solicitação, está em entrada.c
        // iniciar_busca_pops prepara a busca por critérios (busca binária no índice se houver
        // idPoPs), está em indice.c
        ok = ler_campos(&criterios, &quantidade) &&
             iniciar_busca_pops(&busca, f, &cabecalho, &indice, criterios, quantidade, i == 0);
        // Uma linha em branco separa o resultado de cada busca do anterior
        if (ok && i > 0)
            putchar('\n');

        // Cada registro encontrado chega já lido e é exibido
        dados_pops dado;
        int64_t pos;
        int encontrados = 0, estado = LEITOR_FIM;
        // proximo_encontrado_pops entrega o próximo registro que atende aos critérios, está em
        // indice.c
        while (ok && (estado = proximo_encontrado_pops(&busca, &dado, &pos)) == LEITOR_DADO) {
            print_dados_pops(&dado);
            encontrados++;
            destroi_dados_pops(&dado);
        }
        ok = ok && estado == LEITOR_FIM;
        destroi_campos(criterios, quantidade);
        if (ok && encontrados == 0)
            puts(MSG_INEXISTENTE);
    }

    // Uma linha em branco encerra a saída
    liberar_indice_pops(&indice);
    if (!ok) {
        falha_processamento_arquivo(f);
        return;
    }
    putchar('\n');
    fclose(f);
}
