#ifndef CSV_READER_H
#define CSV_READER_H

#include "item.h"
#include <stdbool.h>
#include <stdio.h>

typedef struct csv_reader_ CSV_READER;

CSV_READER *csv_reader_abrir(const char *caminho_csv, ReaderType tipo);
void csv_reader_fechar(CSV_READER **reader);

ReaderType csv_reader_get_tipo(const CSV_READER *reader);
FILE *csv_reader_get_arquivo(CSV_READER *reader);
const char *csv_reader_get_cabecalho(const CSV_READER *reader);
long csv_reader_get_tamanho_bytes(const CSV_READER *reader);

/* Reinicia para a primeira linha de dados (logo após o cabeçalho) */
bool csv_reader_reiniciar(CSV_READER *reader);

/* Lê o próximo registro capturando seu offset em bytes no arquivo */
bool csv_reader_proximo_asteroide(CSV_READER *reader, AsteroidData *out_data, long *out_offset, char **out_linha);
bool csv_reader_proximo_chamado(CSV_READER *reader, ChamadoData *out_data, long *out_offset, char **out_linha);

/* Lê o próximo registro já instanciado como ITEM (opcional, útil para busca/inspeção) */
bool csv_reader_proximo_item(CSV_READER *reader, ITEM **out_item, long *out_offset);

#endif