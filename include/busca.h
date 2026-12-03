#ifndef BUSCA_H
#define BUSCA_H

#include <stdbool.h>
#include "dataset.h"

typedef struct {
    int index_count;
    long query_keys;
    long search_comparisons;
    long matched_offsets;       /* offsets devolvidos pelas árvores (antes de eliminar duplicatas) */
    long output_records;        /* registros únicos exportados */
    double load_index_ms;
    double search_ms;           /* só as buscas nas árvores */
    double dedup_ms;            /* ordenação e eliminação de offsets repetidos */
    double fetch_ms;            /* leitura direta (fseeko + leitura) dos registros */
    double write_ms;            /* escrita do arquivo de saída */
    double total_ms;
} BUSCA_STATS;

/* Etapa 2: carrega os índices, executa as consultas KEY|coluna|valor (união dos resultados),
   lê cada registro único direto do arquivo de dados pelo offset e grava a saída.
   Com 1 índice é busca simples; com 2 ou mais, busca complexa. */
bool busca_executar(const DATASET *ds, const char *dados, char *const *indices, int n_indices,
                    const char *consultas, const char *saida, BUSCA_STATS *st);

#endif
