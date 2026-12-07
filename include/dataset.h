#ifndef DATASET_H
#define DATASET_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>
#include "chave.h"
#include "reader.h"

//Descrição do dataset, colunas indexáveis, tipo de chave de cada uma e funções do leitor
typedef struct {
    const char *nome;
    int ncols;
    const char *const *colunas;//nomes usados em --key e nas consultas
    const ChaveTipo *tipos;
    //percorre o dataset chamando f para cada registro, até limite registros ou EOF
    bool (*varrer)(const char *caminho, long limite, REG_VISITOR f, void *ctx);
    //Leitura direta. posiciona o arquivo em 'offset'(fseek) e copia a linha para 'buf' (até 'tam' bytes). É o que a BUSCA usa para recuperar um registro pelo offset guardado no índice
    bool (*ler_registro)(FILE *f, off_t offset, char *buf, size_t tam);
} DATASET;

//Devolve o tipo do dataset pelo nome ("nasa", "chamados")
const DATASET *dataset_obter(const char *reader);
//Devolve a posição da coluna 'nome' no vetor ds->colunas(sereve para validar --key e as colunas das consultas)
int dataset_coluna(const DATASET *ds, const char *nome);

//Lê a primeira linha (cabeçalho) do CSV e copia para 'buf'
bool dataset_ler_cabecalho(const char *caminho, char *buf, size_t tam);

#endif
