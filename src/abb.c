#include "abb.h"
#include <stdlib.h>

typedef struct no_abb_ {
    REGISTRO_INDICE *reg;
    struct no_abb_ *esq;
    struct no_abb_ *dir;
} NO_ABB;

struct abb_ {
    NO_ABB *raiz;
    TipoChave tipo;
    int tamanho; /* Quantidade de chaves distintas */
    MetricasArvore metricas;
};

static NO_ABB *criar_no(TipoChave tipo, ValorChave chave, long offset) {
    NO_ABB *n = (NO_ABB *)malloc(sizeof(NO_ABB));
    if (n == NULL) return NULL;
    n->reg = reg_criar(tipo, chave, offset);
    if (n->reg == NULL) {
        free(n);
        return NULL;
    }
    n->esq = NULL;
    n->dir = NULL;
    return n;
}

ABB *abb_criar(TipoChave tipo) {
    ABB *t = (ABB *)calloc(1, sizeof(ABB));
    if (t != NULL) {
        t->tipo = tipo;
    }
    return t;
}

static void apagar_no(NO_ABB *r) {
    if (r == NULL) return;
    apagar_no(r->esq);
    apagar_no(r->dir);
    reg_apagar(&r->reg);
    free(r);
}

void abb_apagar(ABB **t) {
    if (t == NULL || *t == NULL) return;
    apagar_no((*t)->raiz);
    free(*t);
    *t = NULL;
}

static NO_ABB *inserir_no(ABB *t, NO_ABB *r, ValorChave chave, long offset, bool *ok) {
    if (r == NULL) {
        NO_ABB *novo = criar_no(t->tipo, chave, offset);
        if (novo != NULL) {
            t->tamanho++;
            *ok = true;
        }
        return novo;
    }

    t->metricas.comparacoes_insercao++;
    int cmp = reg_comparar_chave(r->reg, t->tipo, chave);

    if (cmp < 0) {
        r->esq = inserir_no(t, r->esq, chave, offset, ok);
    } else if (cmp > 0) {
        r->dir = inserir_no(t, r->dir, chave, offset, ok);
    } else {
        /* Chave já existe: apenas anexa o novo offset */
        *ok = reg_adicionar_offset(r->reg, offset);
    }
    return r;
}

bool abb_inserir(ABB *t, ValorChave chave, long offset) {
    if (t == NULL) return false;
    bool ok = false;
    t->raiz = inserir_no(t, t->raiz, chave, offset, &ok);
    return ok;
}

const long *abb_buscar(ABB *t, ValorChave chave, int *qtd_offsets) {
    if (qtd_offsets != NULL) *qtd_offsets = 0;
    if (t == NULL) return NULL;

    NO_ABB *atual = t->raiz;
    while (atual != NULL) {
        t->metricas.comparacoes_busca++;
        int cmp = reg_comparar_chave(atual->reg, t->tipo, chave);
        if (cmp == 0) {
            return reg_get_offsets(atual->reg, qtd_offsets);
        }
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }
    return NULL;
}

int abb_tamanho(const ABB *t) {
    return t == NULL ? 0 : t->tamanho;
}

/* Convenção: árvore vazia = 0, folha = 1 */
static int altura_no(const NO_ABB *r) {
    if (r == NULL) return 0;
    int he = altura_no(r->esq);
    int hd = altura_no(r->dir);
    return 1 + (he > hd ? he : hd);
}

int abb_altura(const ABB *t) {
    return t == NULL ? 0 : altura_no(t->raiz);
}

MetricasArvore abb_get_metricas(const ABB *t) {
    MetricasArvore vazia = {0, 0, 0, 0};
    return t == NULL ? vazia : t->metricas;
}

void abb_resetar_metricas(ABB *t) {
    if (t != NULL) {
        t->metricas.comparacoes_insercao = 0;
        t->metricas.comparacoes_busca = 0;
        t->metricas.rotacoes = 0;
        t->metricas.recoloracoes = 0;
    }
}

/* Serialização em pré-ordem com marcador de presença (1 = nó, 0 = NULL) */
static void salvar_pre_ordem(const NO_ABB *r, FILE *fp) {
    unsigned char existe = (r != NULL) ? 1 : 0;
    fwrite(&existe, sizeof(unsigned char), 1, fp);
    if (r == NULL) return;

    reg_salvar_dados(fp, r->reg);
    salvar_pre_ordem(r->esq, fp);
    salvar_pre_ordem(r->dir, fp);
}

void abb_salvar_nos(const ABB *t, FILE *fp) {
    if (t == NULL || fp == NULL) return;
    fwrite(&t->tamanho, sizeof(int), 1, fp);
    salvar_pre_ordem(t->raiz, fp);
}

static NO_ABB *carregar_pre_ordem(TipoChave tipo, FILE *fp, bool *erro) {
    unsigned char existe = 0;
    if (fread(&existe, sizeof(unsigned char), 1, fp) != 1) {
        *erro = true;
        return NULL;
    }
    if (!existe) return NULL;

    NO_ABB *n = (NO_ABB *)malloc(sizeof(NO_ABB));
    if (n == NULL) {
        *erro = true;
        return NULL;
    }
    n->reg = reg_carregar_dados(fp, tipo);
    if (n->reg == NULL) {
        free(n);
        *erro = true;
        return NULL;
    }
    n->esq = carregar_pre_ordem(tipo, fp, erro);
    n->dir = carregar_pre_ordem(tipo, fp, erro);
    return n;
}

bool abb_carregar_nos(ABB *t, FILE *fp) {
    if (t == NULL || fp == NULL) return false;
    apagar_no(t->raiz);
    t->raiz = NULL;

    if (fread(&t->tamanho, sizeof(int), 1, fp) != 1) return false;
    bool erro = false;
    t->raiz = carregar_pre_ordem(t->tipo, fp, &erro);
    if (erro) {
        apagar_no(t->raiz);
        t->raiz = NULL;
        t->tamanho = 0;
        return false;
    }
    return true;
}