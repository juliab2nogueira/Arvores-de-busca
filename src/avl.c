#include <stdlib.h>
#include "../include/avl.h"
#include "../include/binio.h"

#define PROF_MAX 128   /* limite de recursão ao carregar (uma AVL com 2^64 nós tem altura < 100) */

typedef struct no {
    CHAVE chave;
    OFFSETS offs;
    int altura;                 /* altura em nós: folha = 1, NULL = 0 */
    struct no *esq, *dir;
} NO;

struct avl {
    NO *raiz;
    long n_chaves;
    bool erro;
    ARV_STATS st;
};

static int alt(const NO *n) { return n ? n->altura : 0; }
static int maxi(int a, int b) { return a > b ? a : b; }
static void atualizar(NO *n) { n->altura = 1 + maxi(alt(n->esq), alt(n->dir)); }
static int fator(const NO *n) { return n ? alt(n->esq) - alt(n->dir) : 0; }

static void no_liberar(NO *n) {
    chave_liberar(&n->chave);
    offsets_liberar(&n->offs);
    free(n);
}

static void liberar_rec(NO *n) {
    if (!n) return;
    liberar_rec(n->esq);
    liberar_rec(n->dir);
    no_liberar(n);
}

static NO *no_criar(const CHAVE *k, off_t off) {
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    if (!chave_copiar(&n->chave, k)) { free(n); return NULL; }
    offsets_iniciar(&n->offs);
    if (!offsets_adicionar(&n->offs, off)) { no_liberar(n); return NULL; }
    n->altura = 1;
    return n;
}

AVL *avl_criar(void) { return calloc(1, sizeof(AVL)); }

void avl_apagar(AVL **a) {
    if (!a || !*a) return;
    liberar_rec((*a)->raiz);
    free(*a);
    *a = NULL;
}

static NO *rot_dir(AVL *a, NO *y) {
    NO *x = y->esq;
    y->esq = x->dir;
    x->dir = y;
    atualizar(y);
    atualizar(x);
    a->st.rotacoes++;
    return x;
}

static NO *rot_esq(AVL *a, NO *x) {
    NO *y = x->dir;
    x->dir = y->esq;
    y->esq = x;
    atualizar(x);
    atualizar(y);
    a->st.rotacoes++;
    return y;
}

static NO *balancear(AVL *a, NO *n) {
    atualizar(n);
    int fb = fator(n);
    if (fb > 1) {
        if (fator(n->esq) < 0) n->esq = rot_esq(a, n->esq);   /* caso esquerda-direita: 2 rotações */
        return rot_dir(a, n);
    }
    if (fb < -1) {
        if (fator(n->dir) > 0) n->dir = rot_dir(a, n->dir);   /* caso direita-esquerda: 2 rotações */
        return rot_esq(a, n);
    }
    return n;
}

static NO *inserir_rec(AVL *a, NO *n, const CHAVE *k, off_t off) {
    if (!n) {
        NO *novo = no_criar(k, off);
        if (!novo) a->erro = true; else a->n_chaves++;
        return novo;
    }
    int c = chave_comparar(k, &n->chave);
    a->st.comp_insercao++;
    if (c == 0) {                                  /* chave repetida: só acrescenta o offset */
        if (!offsets_adicionar(&n->offs, off)) a->erro = true;
        return n;
    }
    if (c < 0) n->esq = inserir_rec(a, n->esq, k, off);
    else       n->dir = inserir_rec(a, n->dir, k, off);
    return balancear(a, n);
}

int avl_inserir(AVL *a, const CHAVE *k, off_t offset) {
    a->erro = false;
    a->raiz = inserir_rec(a, a->raiz, k, offset);
    return a->erro ? -1 : 0;
}

const OFFSETS *avl_buscar(AVL *a, const CHAVE *k) {
    NO *n = a->raiz;
    while (n) {
        int c = chave_comparar(k, &n->chave);
        a->st.comp_busca++;
        if (c == 0) return &n->offs;
        n = (c < 0) ? n->esq : n->dir;
    }
    return NULL;
}

long avl_num_chaves(const AVL *a) { return a->n_chaves; }
int avl_altura(const AVL *a) { return alt(a->raiz) - 1; }
ARV_STATS avl_stats(const AVL *a) { return a->st; }

/* ---- persistência: pré-ordem; chave, offsets, altura, flags (bit0 = esq, bit1 = dir) ---- */

static bool salvar_rec(const NO *n, FILE *f) {
    if (!n) return true;
    if (!chave_salvar(f, &n->chave) || !offsets_salvar(f, &n->offs)
        || !bin_w_u32(f, (uint32_t)n->altura)
        || !bin_w_u8(f, (n->esq ? 1u : 0u) | (n->dir ? 2u : 0u)))
        return false;
    return salvar_rec(n->esq, f) && salvar_rec(n->dir, f);
}

bool avl_salvar(const AVL *a, FILE *f) { return salvar_rec(a->raiz, f); }

static NO *carregar_rec(FILE *f, ChaveTipo tipo, uint64_t *restam, int prof, long *cont) {
    if (prof > PROF_MAX || *restam == 0) return NULL;
    (*restam)--;
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    uint32_t h;
    unsigned fl;
    if (!chave_carregar(f, tipo, &n->chave) || !offsets_carregar(f, &n->offs)
        || !bin_r_u32(f, &h) || !bin_r_u8(f, &fl) || fl > 3) {
        chave_liberar(&n->chave);
        offsets_liberar(&n->offs);
        free(n);
        return NULL;
    }
    n->altura = (int)h;
    (*cont)++;
    if (fl & 1) { n->esq = carregar_rec(f, tipo, restam, prof + 1, cont); if (!n->esq) goto erro; }
    if (fl & 2) { n->dir = carregar_rec(f, tipo, restam, prof + 1, cont); if (!n->dir) goto erro; }
    /* confere a altura gravada e o balanceamento: detecta índice corrompido */
    if (n->altura != 1 + maxi(alt(n->esq), alt(n->dir)) || abs(fator(n)) > 1) goto erro;
    return n;
erro:
    liberar_rec(n);
    return NULL;
}

AVL *avl_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos) {
    AVL *a = avl_criar();
    if (!a) return NULL;
    if (n_nos == 0) return a;
    uint64_t restam = n_nos;
    a->raiz = carregar_rec(f, tipo, &restam, 0, &a->n_chaves);
    if (!a->raiz || restam != 0) { avl_apagar(&a); return NULL; }
    return a;
}
