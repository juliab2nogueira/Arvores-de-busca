#include <stdlib.h>
#include <string.h>
#include "../include/arvore.h"
#include "../include/abb.h"
#include "../include/avl.h"
#include "../include/rubro_negra.h"

struct arvore {
    ArvTipo tipo;
    union {
        ABB *abb;
        AVL *avl;
        RUBRO_NEGRA *rb;
    } t;
};

static const char *const NOMES[] = { "abb", "avl", "rubro_negra" };

bool arvore_tipo_de_nome(const char *nome, ArvTipo *tipo) {
    for (int i = 0; i < 3; i++)
        if (nome && strcmp(nome, NOMES[i]) == 0) { *tipo = (ArvTipo)i; return true; }
    return false;
}

const char *arvore_nome(ArvTipo tipo) { return NOMES[tipo]; }

static ARVORE *envolver(ArvTipo tipo, void *impl) {
    if (!impl) return NULL;
    ARVORE *a = malloc(sizeof *a);
    if (!a) return NULL;
    a->tipo = tipo;
    switch (tipo) {
        case ARV_ABB:         a->t.abb = impl; break;
        case ARV_AVL:         a->t.avl = impl; break;
        case ARV_RUBRO_NEGRA: a->t.rb = impl; break;
    }
    return a;
}

ARVORE *arvore_criar(ArvTipo tipo) {
    switch (tipo) {
        case ARV_ABB:         return envolver(tipo, abb_criar());
        case ARV_AVL:         return envolver(tipo, avl_criar());
        case ARV_RUBRO_NEGRA: return envolver(tipo, rb_criar());
    }
    return NULL;
}

void arvore_apagar(ARVORE **a) {
    if (!a || !*a) return;
    switch ((*a)->tipo) {
        case ARV_ABB:         abb_apagar(&(*a)->t.abb); break;
        case ARV_AVL:         avl_apagar(&(*a)->t.avl); break;
        case ARV_RUBRO_NEGRA: rb_apagar(&(*a)->t.rb); break;
    }
    free(*a);
    *a = NULL;
}

int arvore_inserir(ARVORE *a, const CHAVE *k, off_t offset) {
    switch (a->tipo) {
        case ARV_ABB:         return abb_inserir(a->t.abb, k, offset);
        case ARV_AVL:         return avl_inserir(a->t.avl, k, offset);
        case ARV_RUBRO_NEGRA: return rb_inserir(a->t.rb, k, offset);
    }
    return -1;
}

const OFFSETS *arvore_buscar(ARVORE *a, const CHAVE *k) {
    switch (a->tipo) {
        case ARV_ABB:         return abb_buscar(a->t.abb, k);
        case ARV_AVL:         return avl_buscar(a->t.avl, k);
        case ARV_RUBRO_NEGRA: return rb_buscar(a->t.rb, k);
    }
    return NULL;
}

long arvore_num_chaves(const ARVORE *a) {
    switch (a->tipo) {
        case ARV_ABB:         return abb_num_chaves(a->t.abb);
        case ARV_AVL:         return avl_num_chaves(a->t.avl);
        case ARV_RUBRO_NEGRA: return rb_num_chaves(a->t.rb);
    }
    return 0;
}

int arvore_altura(const ARVORE *a) {
    switch (a->tipo) {
        case ARV_ABB:         return abb_altura(a->t.abb);
        case ARV_AVL:         return avl_altura(a->t.avl);
        case ARV_RUBRO_NEGRA: return rb_altura(a->t.rb);
    }
    return -1;
}

ARV_STATS arvore_stats(const ARVORE *a) {
    ARV_STATS vazio = {0, 0, 0, 0};
    switch (a->tipo) {
        case ARV_ABB:         return abb_stats(a->t.abb);
        case ARV_AVL:         return avl_stats(a->t.avl);
        case ARV_RUBRO_NEGRA: return rb_stats(a->t.rb);
    }
    return vazio;
}

bool arvore_salvar(const ARVORE *a, FILE *f) {
    switch (a->tipo) {
        case ARV_ABB:         return abb_salvar(a->t.abb, f);
        case ARV_AVL:         return avl_salvar(a->t.avl, f);
        case ARV_RUBRO_NEGRA: return rb_salvar(a->t.rb, f);
    }
    return false;
}

ARVORE *arvore_carregar(ArvTipo tipo, ChaveTipo tipo_chave, FILE *f, uint64_t n_nos) {
    switch (tipo) {
        case ARV_ABB:         return envolver(tipo, abb_carregar(f, tipo_chave, n_nos));
        case ARV_AVL:         return envolver(tipo, avl_carregar(f, tipo_chave, n_nos));
        case ARV_RUBRO_NEGRA: return envolver(tipo, rb_carregar(f, tipo_chave, n_nos));
    }
    return NULL;
}
