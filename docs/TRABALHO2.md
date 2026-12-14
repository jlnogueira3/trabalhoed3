# Trabalho 2 — arquivo PoPs e índice primário

Esta parte manipula o arquivo de dados **PoPs** e o índice primário por `idPoPs`.
As funcionalidades 1 a 7 continuam destinadas ao arquivo **conectaPoPs** do
trabalho 1. Os dois formatos de dados são diferentes.
O [Trabalho Prático 3](TRABALHO3.md) usa os dois arquivos de dados para
ordenação, junção e construção do grafo.

## Funcionalidades implementadas

| Código | Operação |
|---|---|
| 8 | Converte o CSV de PoPs em arquivo binário de dados. |
| 9 | Cria o índice primário ordenado por `idPoPs` a partir do binário PoPs. |
| 10 | Lista os registros ativos do arquivo de dados. |
| 11 | Busca com todos os critérios informados; usa o índice quando há `idPoPs`. |
| 12 | Remoção lógica, inclusão na lista de espaços livres e remoção da chave do índice. |
| 13 | Inserção com Worst Fit; quando não há espaço suficiente, grava no final. |
| 14 | Atualização no próprio espaço ou remoção e reinserção quando o registro cresce. |

As funcionalidades 11 a 14 recebem `codigo arquivoDados.bin arquivoIndice.bin n`, seguido das
`n` solicitações. As funcionalidades 12 a 14 mostram, ao final, os resultados
de `BinarioNaTela` para dados e índice, nessa ordem, depois de fechar os arquivos.

## Organização

- `Source/funcionalidades/funcionalidade8.c` a `funcionalidade14.c`: o fluxo de cada operação.
- `Headers/pops/pops.h` e `Source/auxiliares/pops.c`: formato do arquivo de dados, leitura
  sequencial e direta, escrita, impressão e critérios.
- `Headers/indice/indice.h` e `Source/auxiliares/indice.c`: índice em memória, busca por critérios
  e início e fim comuns das alterações (12, 13 e 14).
- `Headers/pops/lista_removidos.h` e `Source/auxiliares/lista_removidos.c`: remoção lógica e
  inserção com Worst Fit.
- `Headers/entrada.h` e `Source/auxiliares/entrada.c`: leitura da entrada padrão (pares
  campo/valor, registros novos) e separação das linhas do CSV.
- `Source/PoPs.csv`: CSV fornecido. A primeira coluna sem nome é ignorada.
- `tests/test_pops.py`: testes de integração independentes, com arquivos temporários.

## Contrato binário de PoPs e do índice

A funcionalidade 8 gera o arquivo de dados e a 9 gera seu índice.
As operações 10 a 14 recebem esses binários já criados.

### Cabeçalho de dados: 25 bytes

| Offset | Campo | Bytes |
|---|---|---:|
| 0 | `status` | 1 |
| 1 | `topoLista` | 8 |
| 9 | `proxByteOffset` | 8 |
| 17 | `nroRegRem` | 4 |
| 21 | `nroPoPs` | 4 |

Os offsets são absolutos. Depois de escrever o cabeçalho, o próximo offset de
um arquivo vazio é **25**. O enunciado menciona inicialização em zero; aqui,
25 representa a posição efetiva após a gravação dos 25 bytes do cabeçalho.
Não se deve entregar para 11 a 14 um cabeçalho finalizado com `proxByteOffset = 0`.

`nroPoPs` é interpretado como quantidade de registros ativos, com IDs únicos.
O cabeçalho vazio tem `topoLista = -1`, `nroRegRem = 0` e `nroPoPs = 0`.

### Registro de dados: tamanho variável

| Offset relativo | Campo | Bytes |
|---|---|---:|
| 0 | `removido` | 1 |
| 1 | `tamanhoRegistro` | 4 |
| 5 | `encadeamentoLista` | 8 |
| 13 | `idPoPs` | 4 |
| 17 | `siglaPais` | 2 |
| 19 | `nomePoPs`, seguido de `\|` | variável |
| após o nome | `nomePais`, seguido de `\|` | variável |
| após os campos | sobra preenchida com `$`, se houver | variável |

Na convenção adotada, `tamanhoRegistro` contém o tamanho físico total,
incluindo os campos de controle. A [seção 18 das diretrizes](diretrizes_codigo.md#18-arquivo-de-dados-pops-trabalho-2-valores-confirmados-pelo-checksum-do-runcodes)
registra a confirmação pelo checksum do caso conhecido da funcionalidade 8.

- Registro novo: `21 + bytes(nomePoPs) + bytes(nomePais)`.
- Próximo registro: `offsetAtual + tamanhoRegistro`.
- Exemplo: nomes `NATAL` e `BRAZIL` ocupam um registro novo de 32 bytes.
  Começando no offset 25, o próximo começa em 57.
- Se esse conteúdo ocupar um espaço reutilizado de 40 bytes, o tamanho permanece
  40 e a sobra de 8 bytes recebe `$`.
- `siglaPais` nula ocupa `$$`; uma sigla de um caractere é completada com `$` e
  exibida sem ele. Nomes nulos são representados somente por `|`.
- Strings não levam `\0` ao disco. A escrita é feita campo a campo.

### Índice

O cabeçalho tem apenas `status`, de 1 byte. Cada entrada tem `idPoPs` de 4 bytes
e `byteoffset` de 8 bytes, totalizando 12 bytes, sem preenchimento entre campos.
O índice contém somente registros ativos, em ordem crescente de ID.

O índice é carregado em memória. Antes de uma busca, todos os critérios são
examinados para identificar `idPoPs`, mesmo quando ele não é o primeiro campo.
Quando presente, usa-se busca binária no índice em memória (sempre ordenado),
acessando diretamente o offset encontrado e conferindo os demais critérios e o
byte `removido` (um índice desatualizado não derruba a busca). Sem ID, a busca
é sequencial no arquivo de dados. Registros removidos têm somente o controle
lido; o restante é pulado por posicionamento no arquivo.

A mesma busca (`iniciar_busca_pops` e `proximo_encontrado_pops`) serve à 11, à
12 e à 14. Ela entrega um registro por vez, já lido, e a funcionalidade exibe,
remove ou atualiza esse registro sem lê-lo de novo. Não há vetor com os
registros encontrados.

As alterações atualizam o índice em memória a cada registro, sempre com
inserção e remoção ordenadas (busca binária e `memmove`). Ao finalizar o lote,
o arquivo de índice é regravado do byte 0. Se ele ficou com menos entradas
(remoções), é reaberto com `wb` para não sobrarem entradas antigas no fim;
senão, é regravado por cima no próprio modo `rb+`.

### Worst Fit e atualização

A lista de removidos fica em **ordem decrescente de tamanho**, como na matéria
de aula: o maior espaço é sempre o `topoLista`. A remoção insere o registro na
posição do seu tamanho, antes dos espaços de tamanho menor ou igual (entre
tamanhos iguais, o mais recente fica na frente). A inserção examina só o
primeiro espaço: se ele comporta o registro, é reaproveitado; se não, nenhum
outro comporta e o registro vai para o fim do arquivo. A sobra permanece no
mesmo registro, preenchida com `$`, sem divisão em um novo espaço livre.

A escolha do espaço é a mesma que a de uma lista desordenada percorrida por
inteiro, e o checksum do run.codes também, porque o conjunto de valores de
`topoLista` e dos encadeamentos não muda com a ordem.

Uma atualização compara o conteúdo novo com todo o espaço físico atual,
incluindo sobra anterior. Quando cabe, mantém o offset e o tamanho físico.
Quando não cabe, remove e reinsere por Worst Fit, corrigindo o índice.

A busca sequencial da 14 vai só até o `proxByteOffset` do início da
solicitação, então um registro realocado para o fim do arquivo não é visto de
novo. Um registro realocado para um espaço mais adiante é visto de novo, mas
reaplicar os mesmos valores não muda nada. A solicitação seguinte faz uma nova
busca sobre o estado atualizado. A ausência de resultados não interrompe o lote.

### Consistência e entradas inválidas

O status é verificado antes de ler o restante do cabeçalho. Consultas usam `rb`;
alterações usam `rb+`; o índice só é reaberto com `wb` quando encolheu.
Antes de modificar os registros, ambos os arquivos são marcados com status `0`.
Os retornos de escrita e de descarga dos buffers são conferidos antes de marcar
os arquivos como consistentes.

Um critério com campo desconhecido ou valor inválido (por exemplo,
`idPoPs NULO` ou `siglaPais "B"`) não interrompe o lote: nenhum registro o
atende e a saída é `Registro inexistente.`. Na inserção, uma linha com valor que
não pode ser gravado (`idPoPs` nulo, `|` num nome, sigla com mais de dois
caracteres) é ignorada; na atualização, só o campo inválido é ignorado. IDs
repetidos não são conferidos, por decisão do grupo. Entrada malformada (aspas
sem fechar, valor faltando) gera `Falha no processamento do arquivo.`; não há
rollback das alterações já realizadas.

## Compilação e testes

Compile normalmente com `make` ou com o comando equivalente do README.
Depois, execute os testes usando Python 3:

```sh
python tests/test_pops.py --program ./programaTrab
```

No Windows, use o caminho do executável `.exe`.
Os testes geram os binários de entrada diretamente para exercitar 11 a 14
de forma independente.
Eles cobrem o CSV fornecido, buscas indexadas e sequenciais, critérios combinados,
nulos, ausência de resultados, strings longas, crescimento dos vetores, remoções,
Worst Fit em lista não ordenada, empate, atualização no lugar, realocação,
alteração de ID e arquivos inconsistentes ou truncados.

Além da saída, os testes verificam os bytes de preenchimento, limites dos registros,
contadores, lista de removidos e correspondência exata entre índice e dados.
Eles validam o contrato adotado aqui; não substituem os casos oficiais do run.codes
nem confirmam as convenções que os materiais deixaram ambíguas.
