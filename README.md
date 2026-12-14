# Trabalho Prático — Arquivos Binários em C

- [Trabalho Prático 3](docs/TRABALHO3.md) — guia das funcionalidades 15 a 20,
  com formatos, casos de validação e pontos que dependem dos testes oficiais.
  As [referências do TP3](docs/REFERENCIAS_TRABALHO3.md) indicam o que
  aproveitar de cada anexo.
- [Trabalho 2](docs/TRABALHO2.md) — funcionalidades 8 a 14, contrato
  binário de PoPs e do índice primário, e testes.
Projeto desenvolvido em **C** para manipulação de registros em arquivos binários.
Ele cobre dois trabalhos da disciplina:

- **Trabalho 1** (funcionalidades 1 a 7): arquivo de dados **conectaPoPs**, com
  conversão de CSV, listagem, buscas, acesso por RRN, remoção lógica, inserção e
  atualização.
- **Trabalho 2** (funcionalidades 8 a 14): arquivo de dados **PoPs** e seu índice
  primário por `idPoPs`, com criação, listagem, busca indexada, remoção,
  inserção com Worst Fit e atualização.

---

## Funcionalidades

Cada funcionalidade `N` está em `Source/funcionalidades/funcionalidadeN.c`.

### Trabalho 1 (arquivo conectaPoPs)

| Código | Funcionalidade | Descrição |
|:---:|---|---|
| `1` | CSV → binário | Lê um CSV e gera o arquivo binário correspondente. |
| `2` | Listagem | Exibe todos os registros válidos. |
| `3` | Busca por critérios | Busca sequencial com um ou mais pares `campo valor`. |
| `4` | Busca por RRN | Acessa diretamente um registro pelo RRN. |
| `5` | Remoção lógica | Remove registros que atendem aos critérios e atualiza a pilha de removidos. |
| `6` | Inserção | Insere registros, reutilizando o topo da pilha de removidos quando possível. |
| `7` | Atualização | Atualiza os campos dos registros que atendem aos critérios. |

### Trabalho 2 (arquivo PoPs e índice primário)

| Código | Funcionalidade | Descrição |
|:---:|---|---|
| `8` | CSV → dados PoPs | Lê o CSV de PoPs e gera o arquivo de dados. |
| `9` | Criação do índice | Gera o índice primário `indexaPoPs` a partir do arquivo de dados. |
| `10` | Listagem de PoPs | Lista os PoPs válidos do arquivo de dados. |
| `11` | Busca de PoPs | Com `idPoPs`, busca binária no índice; sem `idPoPs`, busca sequencial. |
| `12` | Remoção de PoPs | Remove logicamente, coloca o espaço na lista de removidos e tira a chave do índice. |
| `13` | Inserção de PoPs | Insere com Worst Fit; quando nenhum espaço serve, grava no final. |
| `14` | Atualização de PoPs | Atualiza no próprio espaço ou remove e reinsere quando o registro cresce. |

### Trabalho 3 (ordenação, junção e grafo)

| Código | Funcionalidade | Descrição |
|:---:|---|---|
| `15` | Ordenação | Ordena em RAM os registros ativos e grava um novo binário sem removidos. |
| `16` | Junção | Junta PoPs e conexões ordenados por `idPoPs`. |
| `17` | Grafo | Exibe a lista de adjacência da rede. |
| `18` | Ciclos | Conta os ciclos simples do grafo. |
| `19` | Fluxo máximo | Fluxo máximo entre pares de PoPs (Edmonds-Karp). |
| `20` | Caminho com parada | Menor caminho entre dois PoPs passando por um terceiro (Dijkstra). |

Campos nulos são exibidos como `NULO`.

---

## Estrutura do projeto

```text
.
├── main.c                       lê a opção e os argumentos e chama a funcionalidade
├── Headers/
│   ├── funcionalidades.h        protótipos das funcionalidades 1 a 20
│   ├── arquivo.h                status do cabeçalho e mensagens de falha (comum)
│   ├── entrada.h                entrada padrão e conversão de valores
│   ├── csv.h                    separação das linhas e montagem dos registros CSV
│   ├── ordenacao.h              critérios, carga, comparação e gravação ordenada
│   ├── memoria.h                crescimento de vetores e cópia de textos
│   ├── fornecidas.h             funções fornecidas pela disciplina
│   ├── conexoes/
│   │   ├── conexoes.h           arquivo conectaPoPs (trabalho 1)
│   │   └── pilha_removidos.h    espaços fixos do conectaPoPs (trabalho 1)
│   ├── pops/
│   │   ├── pops.h               arquivo de PoPs (trabalho 2)
│   │   └── lista_removidos.h    remoção, inserção e atualização com Worst Fit (trabalho 2)
│   ├── indice/
│   │   └── indice.h             índice primário de PoPs (trabalho 2)
│   └── grafos/
│       ├── juncao.h             leitura conjunta dos arquivos ordenados (trabalho 3)
│       ├── grafo.h              grafo da rede (trabalho 3)
│       ├── ciclos.h             contagem de ciclos simples
│       ├── fluxo.h              fluxo máximo e rede residual
│       └── caminhos.h           menores caminhos com parada
├── Source/
│   ├── funcionalidades/
│   │   └── funcionalidade1.c ... funcionalidade20.c
│   ├── auxiliares/
│   │   ├── arquivo.c, conexoes.c, pops.c, indice.c, lista_removidos.c
│   │   ├── entrada.c, juncao.c, grafo.c, memoria.c
│   │   ├── csv.c, pilha_removidos.c, ordenacao.c
│   │   ├── ciclos.c, fluxo.c, caminhos.c
│   │   └── fornecidas.c         funções fornecidas (não alteradas)
│   ├── conectaPoPs.csv
│   └── PoPs.csv
├── tests/test_pops.py           testes de integração do trabalho 2
├── tests/test_modularizacao.py  regressões das funcionalidades 1 a 20
├── CMakeLists.txt
├── makefile
└── README.md
```

### Organização dos arquivos

- **`funcionalidades/`**: cada `funcionalidadeN.c` contém apenas a definição de
  `funcionalidadeN`, que coordena a operação e a sua saída.
- **`auxiliares/`**: funções de apoio agrupadas por responsabilidade, inclusive quando usadas
  por uma única funcionalidade. Os detalhes internos continuam `static` dentro desses módulos;
  apenas as operações necessárias aos outros arquivos aparecem nos headers.
  - **`arquivo`**: leitura e gravação do byte de status, mensagens e tipos comuns.
  - **`conexoes`**: cabeçalho, registro, impressão e critérios do conectaPoPs.
  - **`pops`**: cabeçalho, leitura sequencial e direta, escrita, impressão e critérios de PoPs.
  - **`indice`**: índice em memória (busca binária, inserção e remoção ordenadas), leitura e
    gravação do arquivo de índice e busca de registros por critérios.
  - **`lista_removidos`**: remoção lógica, inserção e atualização com Worst Fit, com a lista em
    ordem decrescente de tamanho.
  - **`pilha_removidos`**: marcação e reutilização de registros fixos do conectaPoPs.
  - **`entrada`**: argumentos, quantidades, critérios, registros novos e conversões de inteiros.
    A conversão de inteiros nulos da funcionalidade 1 é compartilhada por CSV, busca,
    inserção, remoção e atualização de conexões.
  - **`csv`**: separação de campos e montagem dos registros dos dois CSVs. Reaproveita a
    conversão numérica de `entrada` e a validação de nomes de `pops`.
  - **`ordenacao`**: critérios, comparadores, carga dos registros ativos e gravação compactada;
    o contexto do `qsort_r` continua local, sem variável global.
  - **`juncao`**: leitor que percorre os dois arquivos ordenados ao mesmo tempo e entrega
    cada PoP com as suas conexões (16 a 20), além da impressão da linha da funcionalidade 16.
    Os arquivos são abertos e fechados pela funcionalidade.
  - **`grafo`**: monta a lista de adjacência a partir da junção (17 a 20).
  - **`ciclos`**, **`fluxo`** e **`caminhos`**: algoritmos das funcionalidades 18, 19 e 20,
    respectivamente. Suas estruturas e rotinas internas ficam privadas nos módulos.
  - **`memoria`**: crescimento de vetores e cópia de textos, usados por vários módulos.

---

## Compilação

Na raiz do projeto:

```bash
make
```

O comando usado pelo makefile é:

```bash
gcc -Wall -Wextra -IHeaders -o programaTrab main.c \
    Source/funcionalidades/*.c Source/auxiliares/*.c
```

As flags `-Wall` e `-Wextra` ativam avisos adicionais, e `-IHeaders` adiciona a pasta de
cabeçalhos ao caminho de busca. O executável gerado é `programaTrab`.

Para executar:

```bash
./programaTrab
```

O projeto também pode ser compilado com o `CMakeLists.txt`.

---

## Como usar

O programa lê tudo da entrada padrão. A primeira linha começa com o número da
funcionalidade, seguido dos argumentos dela. Os exemplos abaixo mostram a entrada
e a saída esperadas.

### Trabalho 1

#### 1. Criar o arquivo binário a partir do CSV

```text
1 Source/conectaPoPs.csv conecta.bin
```

Cria `conecta.bin` e exibe o checksum do arquivo gerado (`BinarioNaTela`).

#### 2. Listar os registros

```text
2 conecta.bin
```

```text
47 63 1 "G"
23 31 10 "G"
50 55 155 "M"
```

Registros removidos não são exibidos.

#### 3. Buscar por critérios

A entrada tem `n` buscas. Cada busca começa com a quantidade de pares, seguida dos
pares `campo valor`:

```text
3 conecta.bin 1
2 idPoPs 73 idPoPsConectado 75
```

```text
73 75 10 "G"
```

Campos aceitos: `idPoPs`, `idPoPsConectado`, `velocidade` e `unidadeMedida`.

Quando nenhum registro atende aos critérios:

```text
Registro inexistente.
```

#### 4. Buscar por RRN

```text
4 conecta.bin 10
```

A posição do registro é calculada diretamente: `posição = 17 + RRN × 18`.
Se o RRN não existir ou o registro estiver removido, o programa exibe `Registro inexistente.`.

#### 5. Remover registros

A entrada tem `n` remoções. Cada uma segue o formato da busca:

```text
5 conecta.bin 1
1 idPoPs 73
```

Os registros encontrados são marcados como removidos, encadeados na pilha
(`topoPilha` e `encadeamentoPilha`), e o restante do registro é preenchido com `$`.
`nroRegRem` é atualizado.

#### 6. Inserir registros

A entrada tem `n` inserções, cada uma com `idPoPs idPoPsConectado velocidade unidadeMedida`:

```text
6 conecta.bin 1
80 81 100 "M"
```

Se a pilha de removidos não estiver vazia, o programa reutiliza primeiro o RRN de
`topoPilha`. Caso contrário, insere no final do arquivo.

#### 7. Atualizar registros

A entrada tem `n` atualizações. Cada uma tem os critérios e, em seguida, os campos novos:

```text
7 conecta.bin 1
1 idPoPs 80
2 velocidade 200 unidadeMedida "G"
```

Todos os registros com `idPoPs` igual a `80` têm `velocidade` e `unidadeMedida` atualizados.

### Trabalho 2

Os comandos 9 a 14 recebem os arquivos já criados. O índice é o arquivo `indexaPoPs`,
gerado pela funcionalidade 9.

#### 8. Criar o arquivo de dados PoPs

```text
8 Source/PoPs.csv PoPs.bin
```

Lê o CSV de PoPs, localiza as colunas pelo nome e grava o arquivo de dados.

#### 9. Criar o índice primário

```text
9 PoPs.bin indexaPoPs.bin
```

Grava o índice, ordenado por `idPoPs`, com uma entrada por registro válido. Se houver
dois registros válidos com o mesmo `idPoPs`, o índice não é criado.

#### 10. Listar os PoPs

```text
10 PoPs.bin
```

```text
23 NATAL BRAZIL BR
16 FLORIANOPOLIS BRAZIL NULO
31 FORTALEZA BRAZIL BR
```

Registros removidos não são exibidos. Se não houver nenhum registro válido, o programa
exibe `Registro inexistente.`.

#### 11. Buscar PoPs

```text
11 PoPs.bin indexaPoPs.bin
2
1 idPoPs 23
1 nomePais BRAZIL
```

A primeira linha depois dos argumentos é o número `n` de buscas. Cada busca começa
com a quantidade de pares. Se houver `idPoPs` entre os critérios, a busca usa o
índice. Campos aceitos: `idPoPs`, `nomePoPs`, `nomePais` e `siglaPais`.

#### 12. Remover PoPs

Mesmo formato de busca de `11`, com `n` remoções:

```text
12 PoPs.bin indexaPoPs.bin
1
1 idPoPs 50
```

Cada registro encontrado vai para a lista de removidos, e sua chave sai do índice.
Ao final, são exibidos os resultados de `BinarioNaTela` para o arquivo de dados e para o índice.

#### 13. Inserir PoPs

A entrada tem `n` inserções, cada uma com `idPoPs`, `nomePoPs`, `nomePais` e `siglaPais`.
Textos com espaços vão entre aspas:

```text
13 PoPs.bin indexaPoPs.bin
2
999 "NOVA CIDADE" "NOVO PAIS" BR
998 "CID X" "PAIS Y" ""
```

A inserção usa o maior espaço removido, que é o primeiro da lista ordenada por tamanho
(Worst Fit), se ele comportar o registro. Se não comportar, grava no final. Uma sigla vazia é gravada como `NULO`.

#### 14. Atualizar PoPs

A entrada tem `n` atualizações. Cada uma tem os critérios e, em seguida, os campos novos:

```text
14 PoPs.bin indexaPoPs.bin
1
1
idPoPs
23
1
nomePoPs
"NOVO NOME"
```

Se o registro couber no espaço que já ocupa, ele é atualizado no lugar. Se crescer,
é removido e reinserido por Worst Fit, e o índice é corrigido.

---

## Formato dos arquivos

### Trabalho 1

**Cabeçalho (17 bytes)**

```text
status        1 byte
topoPilha    4 bytes
proxRRN       4 bytes
nroRegRem     4 bytes
nroPares      4 bytes
```

`status` vale `'1'` quando o arquivo está consistente e `'0'` durante uma alteração.
`topoPilha` guarda o RRN do primeiro registro removido, ou `-1` se a pilha estiver vazia.

**Registro de dados (18 bytes)**

```text
removido              1 byte
encadeamentoPilha     4 bytes
idPoPs                4 bytes
idPoPsConectado       4 bytes
velocidade            4 bytes
unidadeMedida         1 byte
```

A remoção é lógica: o registro continua no arquivo, marcado como removido e encadeado na pilha.

### Trabalho 2

**Cabeçalho do arquivo de dados (25 bytes)**

```text
status           1 byte
topoLista        8 bytes
proxByteOffset   8 bytes
nroRegRem        4 bytes
nroPoPs          4 bytes
```

Os offsets são absolutos. `proxByteOffset` começa em 25, o tamanho do cabeçalho.

**Registro de dados (tamanho variável)**

```text
removido            1 byte
tamanhoRegistro     4 bytes   tamanho total, incluindo estes campos de controle
encadeamentoLista   8 bytes
idPoPs              4 bytes
siglaPais           2 bytes
nomePoPs            variável, terminado por '|'
nomePais            variável, terminado por '|'
```

Os bytes que sobram quando um registro ocupa um espaço maior que o necessário são
preenchidos com `$`. A sigla nula é gravada como `$$`.

**Índice `indexaPoPs`**

```text
status          1 byte
entradas        12 bytes cada: idPoPs (4) + byteoffset (8), ordenadas por idPoPs
```

O índice só é gravado depois que o arquivo de dados foi lido por completo, com
`status = '0'` durante a escrita e `'1'` ao final.

### Valores nulos

| Campo | Representação |
|---|---|
| `velocidade` (trabalho 1) | `-1` |
| `unidadeMedida` (trabalho 1) | `$` |
| `siglaPais` (trabalho 2) | `$$` |
| `nomePoPs` e `nomePais` (trabalho 2) | string vazia |

Na saída, esses valores aparecem como `NULO`.

---

## Controle de consistência

Antes de qualquer alteração, o `status` do cabeçalho passa a `'0'` e só volta a `'1'`
no final da operação. Arquivos com `status` diferente de `'1'` não são consultados nem alterados.
Quando um arquivo está inconsistente ou truncado, o programa exibe
`Falha no processamento do arquivo.`.

---

## Testes

Os testes de integração do trabalho 2 estão em `tests/test_pops.py`. Eles usam pastas
temporárias e conferem a saída e o conteúdo dos arquivos binários:

```bash
make
python3 tests/test_pops.py --program ./programaTrab
python3 tests/test_modularizacao.py --program ./programaTrab
```

O segundo conjunto verifica os vinte arquivos de funcionalidades, resultados conhecidos de
ordenação e algoritmos de grafo, entradas inválidas, valores nulos e limites numéricos. Também
aceita um executável anterior para comparar stdout, stderr, código de saída e todos os bytes
dos arquivos de cada execução:

```bash
python3 tests/test_modularizacao.py --program ./programaTrab --reference /caminho/programa-anterior
```

---

## Conceitos trabalhados

- arquivos binários com `fread`, `fwrite` e `fseek`;
- registros de tamanho fixo (trabalho 1) e de tamanho variável (trabalho 2);
- acesso direto por RRN;
- remoção lógica, pilha de removidos e Worst Fit;
- índice primário ordenado, com busca por `idPoPs`;
- inserção e atualização de registros, com realocação quando o registro cresce;
- alocação dinâmica com `malloc`, `calloc`, `realloc` e `free`;
- modularização com arquivos `.c` e `.h`;
- filtragem por múltiplos critérios;
- controle de consistência por meio do cabeçalho.

---

> Este repositório possui finalidade acadêmica e foi desenvolvido seguindo as especificações fornecidas para os trabalhos.
