#ifndef INDICE_H
#define INDICE_H

#include <stdbool.h>
#include <stdint.h>
#include "arvore.h"
#include "dataset.h"

/* Metadados gravados no arquivo de índice (ver indice.c para o formato). */
typedef struct {
    ArvTipo tipo;
    ChaveTipo tipo_chave;
    char coluna[64];
    char reader[32];
    char arquivo_dados[256];      /* só o nome base: informativo */
    uint64_t tam_dados;           /* tamanho do arquivo de dados em bytes */
    uint64_t hash_dados;          /* hash de amostra (início + fim) do arquivo de dados */
    uint64_t registros_entrada;
    uint64_t registros_indexados;
} INDICE_META;

typedef struct {
    INDICE_META meta;
    ARVORE *arv;
} INDICE;

typedef struct {
    uint64_t registros_entrada;
    uint64_t registros_indexados;
    double insert_ms;             /* tempo só nas inserções em árvore */
} CONSTR_STATS;

/* Converte texto em chave do tipo dado (strings: apara espaços e normaliza para UTF-8). */
bool indice_chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out);

/* Etapa 1: lê o arquivo de dados um registro por vez e insere chave -> offset na árvore. */
ARVORE *indice_construir(const DATASET *ds, const char *dados, int coluna, ArvTipo tipo,
                         long limite, CONSTR_STATS *st);

/* Identificação do arquivo de dados (tamanho + hash de amostra) para detectar índice obsoleto. */
bool indice_id_arquivo(const char *dados, uint64_t *tam, uint64_t *hash);

bool indice_salvar(const char *caminho, const INDICE_META *meta, const ARVORE *arv);
INDICE *indice_carregar(const char *caminho);          /* NULL (mensagem em stderr) se inválido */
void indice_apagar(INDICE **ind);

/* Confere se o índice combina com reader e arquivo de dados informados. */
bool indice_validar(const INDICE *ind, const DATASET *ds, const char *dados);

/* Cria os diretórios que faltam no caminho de um arquivo a ser gravado. */
void criar_diretorios_do_caminho(const char *caminho);

#endif
