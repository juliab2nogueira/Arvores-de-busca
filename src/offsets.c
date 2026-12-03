#include <stdint.h>
#include <stdlib.h>
#include "../include/offsets.h"
#include "../include/binio.h"

void offsets_iniciar(OFFSETS *o) {
    o->v = NULL;
    o->n = 0;
    o->cap = 0;
}

bool offsets_adicionar(OFFSETS *o, off_t off) {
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

void offsets_liberar(OFFSETS *o) {
    free(o->v);
    offsets_iniciar(o);
}

bool offsets_salvar(FILE *f, const OFFSETS *o) {
    if (!bin_w_u64(f, (uint64_t)o->n)) return false;
    for (size_t i = 0; i < o->n; i++)
        if (!bin_w_u64(f, (uint64_t)o->v[i])) return false;
    return true;
}

bool offsets_carregar(FILE *f, OFFSETS *o) {
    uint64_t n;
    offsets_iniciar(o);
    if (!bin_r_u64(f, &n) || n == 0 || n > (1ull << 32)) return false;  /* todo nó tem >= 1 offset */
    o->v = malloc((size_t)n * sizeof *o->v);
    if (!o->v) return false;
    o->cap = (size_t)n;
    for (uint64_t i = 0; i < n; i++) {
        uint64_t x;
        if (!bin_r_u64(f, &x)) { offsets_liberar(o); return false; }
        o->v[o->n++] = (off_t)x;
    }
    return true;
}
