# Busca-e-organizacao-de-dados
Projeto 2 da disciplina SCC0202 - Algoritmos e Estruturas de Dados I (ICMC USP): índices em árvores de busca (ABB, AVL e rubro-negra) sobre os datasets de asteroides da NASA e de [Chamados de TI do MDHC, MIR e MMulheres](https://dados.gov.br/dados/conjuntos-dados/chamados-de-tecnologia-da-informacao-do-mdhc-mir-e-mmulheres).

## Autores
|Alunos|Número USP|GitHub|
|------|----------|------|
|Carolina Goulart Kowalczuk|13854629|[GitHub Carolina Kowalczuk](https://github.com/kowalczukcarolina)|
|Julia Barbosa Nogueira|17901347|[GitHub Julia Nogueira](https://github.com/juliab2nogueira)|
|Victor Hugo Adão de Oliveira|17969072|[GitHub Victor Adão](https://github.com/VihAdao)|

## Árvores de Busca (ABB, AVL e Rubro-Negra)

`make` gera o executável `trabalho`, que tem dois modos (`--mode index` e `--mode search`).

## Uso
```
# indexação (um registro lido por vez; salva o índice em disco)
./trabalho --mode index --reader nasa --input asteroid_dataset.csv --tree avl --key year --index indices/ano.avl.idx --limit 0

# busca simples (1 índice) e complexa (2+ índices de colunas distintas, união/OU sem duplicatas)
./trabalho --mode search --reader nasa --input asteroid_dataset.csv --index indices/ano.avl.idx --query consultas/p2_nasa_simples.txt --output resultados/anos.csv
./trabalho --mode search --reader nasa --input asteroid_dataset.csv --index indices/ano.avl.idx --index indices/sentry.rubro_negra.idx --query consultas/p2_nasa_complexa.txt --output resultados/multiplas.csv
```
`./exemplos_projeto2.sh` roda indexação e buscas (simples e complexas) nos dois datasets com as 3 árvores, grava as métricas em `resultados/` e confere que as três árvores exportam a mesma saída.

| Argumento | Função |
| --- | --- |
| --mode | `index` ou `search` |
| --reader | `nasa` ou `chamados` |
| --input | arquivo de dados (CSV) |
| --tree | `abb`, `avl` ou `rubro_negra` (index) |
| --key | coluna indexada (index) |
| --index | arquivo de índice: saída no modo index; entrada (repetível) no modo search |
| --limit | máximo de registros indexados; 0 = todos |
| --query | arquivo de consultas, uma por linha: `KEY|coluna|valor` (`#` = comentário) |
| --output | CSV com os registros encontrados (mesmo cabeçalho/colunas/delimitador do dataset) |

Colunas: as do CSV da NASA (`year`, `on_sentry_list`, `threat_category`, ...) e, em chamados, `solicitacao, atividade, data_hora_abertura, sla, data_hora_fechamento, grupo, situacao, unidade`. Campos numéricos vazios não são indexados; strings vazias viram a chave `""`.

## Organização do código
* `utf8` (cp1252 -> UTF-8), `binio` (E/S binária portável), `chave` (TAD chave: int/double/bool/string), `offsets` (coleção de offsets de uma chave)
* `abb`, `avl`, `rubro_negra`: três TADs independentes com a mesma interface; `arvore` despacha pelo tipo
* `reader.c` / `chamados_reader.c`: leitura sequencial com offset (`*_varrer_registros`) e leitura direta por offset (`*_ler_registro`); `dataset` descreve colunas e tipos
* `indice`: construção, formato do arquivo de índice, persistência e validação; `busca`: busca simples/complexa; `main`: argumentos e métricas

## Decisões
* Altura = número de arestas do maior caminho raiz→folha (raiz sozinha = 0).
* Rotação dupla conta 2 rotações; `RECOLORS` conta só mudanças efetivas de cor (a cor inicial do nó novo não conta).
* O índice grava a topologia (pré-ordem + flags de filhos), alturas da AVL e cores da rubro-negra, mais tipo da árvore, coluna, tipo da chave, reader, nome/tamanho/hash de amostra do arquivo de dados. Ao carregar, a AVL e a rubro-negra têm suas propriedades conferidas, e um índice cujo arquivo de dados mudou é recusado.
* A saída sai ordenada por offset, então é idêntica nas três árvores. `MATCHED_OFFSETS` conta os offsets devolvidos pelas árvores; `OUTPUT_RECORDS`, os registros únicos exportados.
* Métricas extras além das exigidas: `INSERT_MS` (só inserções na árvore) e `DEDUP_MS`.
