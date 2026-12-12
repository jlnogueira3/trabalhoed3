// Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
//              José Eduardo Constantino Nordemann (NUSP 16877738)

// Funcionalidade 7: n atualizações no conectaPoPs, cada uma com critérios e novos valores

#include <stdio.h>

#include "conexoes.h"
#include "entrada.h"
#include "fornecidas.h"
#include "funcionalidades.h"

// Faz n atualizações: cada uma lê os critérios e depois os novos valores (pares campo/valor) e
// regrava no próprio lugar os registros ativos que atendem aos critérios
// Exibe BinarioNaTela do arquivo em sucesso
void funcionalidade7(const char *binario, int n) {
    // Leitura e escrita em arquivo existente
    FILE *f = fopen(binario, "rb+");
    registro_cabecalho cabecalho;
    // O arquivo fica inconsistente enquanto é alterado
    if (f == NULL || !leitura_cabecalho(f, &cabecalho) ||
        !marcar_status(f, STATUS_INCONSISTENTE)) {
        falha_processamento_arquivo(f);
        return;
    }

    // Cada iteração é uma atualização, com seus critérios e seus novos valores
    for (int i = 0; i < n; i++) {
        campo_valor *criterios = NULL, *atualizacoes = NULL;
        int quantidade_criterios = 0, quantidade_atualizacoes = 0;
        // Cada atualização percorre o arquivo desde o RRN 0. marcar_status deixou o cursor no
        // byte 1 e a atualização anterior o deixou no fim, então o fseek é necessário em todas
        int ok = ler_campos(&criterios, &quantidade_criterios) &&
                 ler_campos(&atualizacoes, &quantidade_atualizacoes) &&
                 fseek(f, TAM_CABECALHO, SEEK_SET) == 0;

        // Leitura sequencial: cada leitura ou regravação deixa o cursor no registro seguinte
        for (int rrn = 0; ok && rrn < cabecalho.proxRRN; rrn++) {
            registro_dados dado;
            int resultado = leitura_dados(&dado, f);
            if (resultado == LEITURA_ERRO) {
                ok = 0;
            } else if (resultado == LEITURA_OK &&
                       atende_criterios(&dado, criterios, quantidade_criterios)) {
                aplicar_atualizacoes(&dado, atualizacoes, quantidade_atualizacoes);
                // Volta ao início do registro que acabou de ser lido e o regrava inteiro. Pelo
                // padrão C, uma leitura depois de uma escrita exige fflush (ou fseek)
                ok = fseek(f, -TAM_REGISTRO, SEEK_CUR) == 0 && escrever_dados(&dado, f) &&
                     fflush(f) == 0;
            }
        }
        destroi_campos(criterios, quantidade_criterios);
        destroi_campos(atualizacoes, quantidade_atualizacoes);
        if (!ok) {
            falha_processamento_arquivo(f);
            return;
        }
    }

    // Regrava o cabeçalho com status '1'
    cabecalho.status = STATUS_CONSISTENTE;
    if (!salvar_cabecalho(f, &cabecalho)) {
        falha_processamento_arquivo(f);
        return;
    }
    fclose(f);
    BinarioNaTela((char *)binario);
}
