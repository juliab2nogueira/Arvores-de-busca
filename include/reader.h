#ifndef READER_H
#define READER_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>

//Função que o leitor chama a cada registro lido
//recebe o offset do registro, os valores das colunas (como texto, "" se estiver vazio) e um ponteiro de contexto
//se ela devolver false, a leitura para
typedef bool (*REG_VISITOR)(off_t offset, char *const *valores, int ncols, void *ctx);

//le o arquivo de asteroides um registro por vez
bool nasa_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx);
//le o arquivo de chamados um registro por vez
bool chamados_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx);

//vai direto ao offset no arquivo de asteroides e copia o registro para buf
bool nasa_ler_registro(FILE *f, off_t offset, char *buf, size_t tam);
//vai direto ao offset no arquivo de chamados e copia o registro para buf
bool chamados_ler_registro(FILE *f, off_t offset, char *buf, size_t tam);

#endif