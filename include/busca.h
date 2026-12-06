#ifndef BUSCA_H
#define BUSCA_H

#include <stdbool.h>
#include "dataset.h"

// métricas da busca, preenchidas por busca_executar e impressas pelo main como NOME=VALOR
typedef struct {
    int index_count;//quantos indices foram usados -- busca simples ou complexa
    long query_keys;//quantidade de chaves pedidas
    long search_comparisons;//soma das comparações de chave feitas nas árvores
    long matched_offsets;//offsets devolvidos pelas árvores
    long output_records;//registros únicos que foram para o arquivo de saída
    //tempo das ações
    double load_index_ms;//tempo para carregar os índices
    double search_ms;//so busca nas arvores
    double dedup_ms;//ordenação e eliminação de offsets repetidos 
    double fetch_ms;//leitura direta dos registros
    double write_ms;//escrita do arquivo de saída 
    double total_ms;
} BUSCA_STATS;

//executa a busca (simples ou complexa) e preenche as métricas BUSCA_STATS. Retorna true se tudo ocorreu bem.
bool busca_executar(const DATASET *ds, const char *dados, char *const *indices, int n_indices,
                    const char *consultas, const char *saida, BUSCA_STATS *st);

#endif
