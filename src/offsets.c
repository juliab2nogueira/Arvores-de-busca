#include <stdint.h>
#include <stdlib.h>
#include "../include/offsets.h"
#include "../include/binio.h"

//deixa a lista vazia, sem memoria reservada ainda
void offsets_iniciar(OFFSETS *o) {
    o->v = NULL;
    o->n = 0;
    o->cap = 0;
}

//acrescenta um offset no final da lista, devolve false se faltar memoria
bool offsets_adicionar(OFFSETS *o, off_t off) {
    //se a lista esta cheia, dobra o espaco reservado (comeca com 2)
    if (o->n == o->cap) {
        size_t nc = o->cap ? o->cap * 2 : 2;
        off_t *p = realloc(o->v, nc * sizeof *p);
        if (!p) return false;
        o->v = p;
        o->cap = nc;
    }
    o->v[o->n++] = off;
    return true;
}

//libera a memoria da lista e deixa ela vazia de novo
void offsets_liberar(OFFSETS *o) {
    free(o->v);
    offsets_iniciar(o);
}

//grava a lista no arquivo, primeiro quantos offsets sao e depois cada um deles
bool offsets_salvar(FILE *f, const OFFSETS *o) {
    if (!bin_w_u64(f, (uint64_t)o->n)) return false;
    for (size_t i = 0; i < o->n; i++)
        if (!bin_w_u64(f, (uint64_t)o->v[i])) return false;
    return true;
}

//le a lista do arquivo, devolve false se o arquivo estiver incompleto ou com uma quantidade absurda
bool offsets_carregar(FILE *f, OFFSETS *o) {
    uint64_t n;
    offsets_iniciar(o);
    //todo no tem pelo menos um offset, entao zero ou um numero gigante indica arquivo corrompido
    if (!bin_r_u64(f, &n) || n == 0 || n > (1ull << 32)) return false;
    //reserva de uma vez o espaco exato, ja que a quantidade e conhecida
    o->v = malloc((size_t)n * sizeof *o->v);
    if (!o->v) return false;
    o->cap = (size_t)n;
    //le cada offset, se algum faltar libera tudo e falha
    for (uint64_t i = 0; i < n; i++) {
        uint64_t x;
        if (!bin_r_u64(f, &x)) { offsets_liberar(o); return false; }
        o->v[o->n++] = (off_t)x;
    }
    return true;
}