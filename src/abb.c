#include <stdlib.h>
#include "../include/abb.h"
#include "../include/binio.h"

typedef struct no {
    CHAVE chave;
    OFFSETS offs;
    struct no *esq, *dir;
} NO;

struct abb {
    NO *raiz;
    long n_chaves;
    ARV_STATS st;
};

/* Pilha dinâmica: a ABB pode degenerar em lista, então nada aqui é recursivo. */
typedef struct { NO *no; int aux; } ELEM;
typedef struct { ELEM *v; size_t n, cap; } PILHA;

static bool pilha_push(PILHA *p, NO *no, int aux) {
    if (p->n == p->cap) {
        size_t nc = p->cap ? p->cap * 2 : 64;
        ELEM *t = realloc(p->v, nc * sizeof *t);
        if (!t) return false;
        p->v = t;
        p->cap = nc;
    }
    p->v[p->n].no = no;
    p->v[p->n].aux = aux;
    p->n++;
    return true;
}

static void no_liberar(NO *n) {
    chave_liberar(&n->chave);
    offsets_liberar(&n->offs);
    free(n);
}

static NO *no_criar(const CHAVE *k, off_t off) {
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    if (!chave_copiar(&n->chave, k)) { free(n); return NULL; }
    offsets_iniciar(&n->offs);
    if (!offsets_adicionar(&n->offs, off)) { no_liberar(n); return NULL; }
    return n;
}

ABB *abb_criar(void) {
    return calloc(1, sizeof(ABB));
}

void abb_apagar(ABB **a) {
    if (!a || !*a) return;
    PILHA p = {0};
    if ((*a)->raiz) pilha_push(&p, (*a)->raiz, 0);
    while (p.n > 0) {
        NO *n = p.v[--p.n].no;
        if (n->esq) pilha_push(&p, n->esq, 0);
        if (n->dir) pilha_push(&p, n->dir, 0);
        no_liberar(n);
    }
    free(p.v);
    free(*a);
    *a = NULL;
}

int abb_inserir(ABB *a, const CHAVE *k, off_t offset) {
    NO **pp = &a->raiz;
    while (*pp) {
        int c = chave_comparar(k, &(*pp)->chave);
        a->st.comp_insercao++;
        if (c == 0)                                   /* chave repetida: só acrescenta o offset */
            return offsets_adicionar(&(*pp)->offs, offset) ? 0 : -1;
        pp = (c < 0) ? &(*pp)->esq : &(*pp)->dir;
    }
    NO *n = no_criar(k, offset);
    if (!n) return -1;
    *pp = n;
    a->n_chaves++;
    return 0;
}

const OFFSETS *abb_buscar(ABB *a, const CHAVE *k) {
    NO *n = a->raiz;
    while (n) {
        int c = chave_comparar(k, &n->chave);
        a->st.comp_busca++;
        if (c == 0) return &n->offs;
        n = (c < 0) ? n->esq : n->dir;
    }
    return NULL;
}

long abb_num_chaves(const ABB *a) { return a->n_chaves; }
ARV_STATS abb_stats(const ABB *a) { return a->st; }

int abb_altura(const ABB *a) {
    if (!a->raiz) return -1;
    PILHA p = {0};
    int maior = 0;
    pilha_push(&p, a->raiz, 0);
    while (p.n > 0) {
        ELEM e = p.v[--p.n];
        if (e.aux > maior) maior = e.aux;
        if (e.no->esq) pilha_push(&p, e.no->esq, e.aux + 1);
        if (e.no->dir) pilha_push(&p, e.no->dir, e.aux + 1);
    }
    free(p.v);
    return maior;
}

/* ---- persistência: pré-ordem; cada nó grava chave, offsets e flags (bit0 = tem esq, bit1 = tem dir) ---- */

bool abb_salvar(const ABB *a, FILE *f) {
    PILHA p = {0};
    bool ok = true;
    if (a->raiz) ok = pilha_push(&p, a->raiz, 0);
    while (ok && p.n > 0) {
        NO *n = p.v[--p.n].no;
        ok = chave_salvar(f, &n->chave) && offsets_salvar(f, &n->offs)
             && bin_w_u8(f, (n->esq ? 1u : 0u) | (n->dir ? 2u : 0u));
        if (ok && n->dir) ok = pilha_push(&p, n->dir, 0);
        if (ok && n->esq) ok = pilha_push(&p, n->esq, 0);
    }
    free(p.v);
    return ok;
}

static NO *ler_no(FILE *f, ChaveTipo tipo, unsigned *flags) {
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    if (!chave_carregar(f, tipo, &n->chave)) { free(n); return NULL; }
    if (!offsets_carregar(f, &n->offs) || !bin_r_u8(f, flags) || *flags > 3) {
        chave_liberar(&n->chave);
        offsets_liberar(&n->offs);
        free(n);
        return NULL;
    }
    return n;
}

ABB *abb_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos) {
    ABB *a = abb_criar();
    if (!a) return NULL;
    if (n_nos == 0) return a;

    PILHA p = {0};
    unsigned fl;
    uint64_t lidos = 0;
    bool ok = true;

    NO *r = ler_no(f, tipo, &fl);
    if (!r) { abb_apagar(&a); return NULL; }
    a->raiz = r;
    lidos = 1;
    a->n_chaves = 1;
    if (fl) ok = pilha_push(&p, r, (int)fl);

    while (ok && p.n > 0) {
        size_t t = p.n - 1;
        int pend = p.v[t].aux;
        if (pend == 0) { p.n--; continue; }
        NO *pai = p.v[t].no;
        bool esq = (pend & 1) != 0;
        p.v[t].aux = esq ? (pend & ~1) : (pend & ~2);
        if (lidos >= n_nos) { ok = false; break; }
        NO *c = ler_no(f, tipo, &fl);
        if (!c) { ok = false; break; }
        lidos++;
        a->n_chaves++;
        if (esq) pai->esq = c; else pai->dir = c;
        if (fl && !pilha_push(&p, c, (int)fl)) ok = false;
    }
    free(p.v);
    if (!ok || lidos != n_nos) { abb_apagar(&a); return NULL; }
    return a;
}
