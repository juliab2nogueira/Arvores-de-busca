#ifndef DATASET_H
#define DATASET_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>
#include "chave.h"
#include "reader.h"

/* Descrição de um dataset: colunas indexáveis, tipo de chave de cada uma e funções do leitor.
   As colunas aparecem na ordem canônica entregue pelo leitor ao REG_VISITOR. */
typedef struct {
    const char *nome;                  /* valor de --reader: "nasa" | "chamados" */
    int ncols;
    const char *const *colunas;        /* nomes usados em --key e nas consultas */
    const ChaveTipo *tipos;
    bool (*varrer)(const char *caminho, long limite, REG_VISITOR f, void *ctx);
    bool (*ler_registro)(FILE *f, off_t offset, char *buf, size_t tam);
} DATASET;

const DATASET *dataset_obter(const char *reader);           /* NULL se desconhecido */
int dataset_coluna(const DATASET *ds, const char *nome);    /* índice da coluna ou -1 */

/* Primeira linha do arquivo (cabeçalho), sem BOM e sem '\r'/'\n' finais. */
bool dataset_ler_cabecalho(const char *caminho, char *buf, size_t tam);

#endif
