#ifndef INDICE_H
#define INDICE_H

#include <stdbool.h>
#include <stdint.h>
#include "arvore.h"
#include "dataset.h"

// Informações gravadas no começo do arquivo de índice
typedef struct {
    ArvTipo tipo; // qual árvore foi usada (abb, avl ou rubro-negra)
    ChaveTipo tipo_chave; // tipo da chave (int, double ou string)
    char coluna[64]; // coluna que foi indexada
    char reader[32]; // base de dados (nasa ou chamados)
    char arquivo_dados[256]; // nome do arquivo de dados (só para informar)
    uint64_t tam_dados; // tamanho do arquivo de dados em bytes
    uint64_t hash_dados; // "impressão digital" do arquivo, para saber se ele mudou
    uint64_t registros_entrada; // quantos registros foram lidos
    uint64_t registros_indexados; // quantos entraram na árvore
} INDICE_META;

// Um índice completo as informações acima mais a árvore
typedef struct {
    INDICE_META meta;
    ARVORE *arv;
} INDICE;

//Números coletados durante a construção do índice
typedef struct {
    uint64_t registros_entrada;
    uint64_t registros_indexados;
    double insert_ms; // tempo gasto só inserindo na árvore
} CONSTR_STATS;

//transforma um texto em chave do tipo pedido
bool indice_chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out);

//lê o arquivo um registro por vez e coloca chave -> offset na árvore
ARVORE *indice_construir(const DATASET *ds, const char *dados, int coluna, ArvTipo tipo,
                         long limite, CONSTR_STATS *st);

// Calcula o tamanho e a "impressão digital" do arquivo de dados
bool indice_id_arquivo(const char *dados, uint64_t *tam, uint64_t *hash);

//salva o índice em arquivo
bool indice_salvar(const char *caminho, const INDICE_META *meta, const ARVORE *arv);
// crrega o índice de um arquivo
INDICE *indice_carregar(const char *caminho);
//libera o índice da memória
void indice_apagar(INDICE **ind);

//confere se o índice combina com a base e o arquivo de dados informados
bool indice_validar(const INDICE *ind, const DATASET *ds, const char *dados);

//cria as pastas do caminho que ainda não existem
void criar_diretorios_do_caminho(const char *caminho);

#endif