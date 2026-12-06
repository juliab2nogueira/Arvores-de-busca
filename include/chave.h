//chave -- valor da coluna escolhida para indexar
#ifndef CHAVE_H
#define CHAVE_H

#include <stdbool.h>
#include <stdio.h>

//valor da coluna usado como chave de indexação
typedef enum {
    CHAVE_INT = 0,
    CHAVE_DOUBLE = 1,
    CHAVE_BOOL = 2,
    CHAVE_STRING = 3
} ChaveTipo;

// uma chave: o tipo e o valor
typedef struct {
    ChaveTipo tipo;
    union {
        long long i;//CHAVE_INT e CHAVE_BOOL
        double d;//CHAVE_DOUBLE
        char *s;//CHAVE_STRING
    } v;
} CHAVE;

//devovelve o nome do tipo da chave 
const char *chave_tipo_nome(ChaveTipo t);

// converte um texto em chave do tipo pedido
bool chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out);

//compara duas chaves do mesmo tipo
int chave_comparar(const CHAVE *a, const CHAVE *b);   
//copia chave 
bool chave_copiar(CHAVE *dst, const CHAVE *src);
//libera memória alocada para a chave
void chave_liberar(CHAVE *k);
//grava a chave no arquivo de índice
bool chave_salvar(FILE *f, const CHAVE *k);
//lê a chave do arquivo de índice do tipo informado
bool chave_carregar(FILE *f, ChaveTipo tipo, CHAVE *k);

#endif
