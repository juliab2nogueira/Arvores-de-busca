#ifndef READER_H
#define READER_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>

/* Leitores dos datasets: leitura sequencial (um registro por vez) com o offset de cada registro.
   O visitante recebe o offset em bytes do início do registro e os campos na ORDEM CANÔNICA das colunas
   do dataset (ver dataset.c); campo ausente vem como "". Retornar false interrompe a leitura. */
typedef bool (*REG_VISITOR)(off_t offset, char *const *valores, int ncols, void *ctx);

// limite > 0: só os primeiros 'limite' registros válidos; 0 = todos
bool nasa_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx);
bool chamados_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx);

// Lê direto do arquivo o registro que começa em 'offset' (sem '\r'/'\n' finais). false se falhar.
bool nasa_ler_registro(FILE *f, off_t offset, char *buf, size_t tam);
bool chamados_ler_registro(FILE *f, off_t offset, char *buf, size_t tam);

#endif
