#include <stdlib.h>
#include "../include/abb.h"
#include "../include/binio.h"

// Nó da árvore: uma chave distinta, a lista de offsets dos registros com essa chave e os dois filhos
typedef struct no {
    CHAVE chave;
    OFFSETS offs;
    struct no *esq, *dir;
} NO;

// Estrutura da ABB: raiz, quantidade de chaves distintas e contadores de comparações
struct abb {
    NO *raiz;
    long n_chaves;
    ARV_STATS st;
};

// Pilha dinâmica a ABB pode degenerar em lista, então nada aqui é recursivo
// ELEM guarda um nó e um inteiro auxiliar (profundidade na altura, filhos pendentes no carregar)
typedef struct { NO *no; int aux; } ELEM;
// PILHA: vetor de elementos, quantidade usada (n) e capacidade (cap)
typedef struct { ELEM *v; size_t n, cap; } PILHA;

// Empilha um nó com seu valor auxiliar, dobrando a capacidade quando enche devolve false se faltar memória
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

// Libera um único nó a chave, a lista de offsets e o próprio nó
static void no_liberar(NO *n) {
    chave_liberar(&n->chave);
    offsets_liberar(&n->offs);
    free(n);
}

// Cria um nó com uma cópia da chave e o primeiro offset devolve NULL se falhar
static NO *no_criar(const CHAVE *k, off_t off) {
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    if (!chave_copiar(&n->chave, k)) { free(n); return NULL; }
    offsets_iniciar(&n->offs);
    if (!offsets_adicionar(&n->offs, off)) { no_liberar(n); return NULL; }
    return n;
}

// Cria uma ABB vazia (calloc já zera raiz, n_chaves e contadores)
ABB *abb_criar(void) {
    return calloc(1, sizeof(ABB));
}

// libera todos os nós sem recursão (usando pilha) e depois a própria árvore
void abb_apagar(ABB **a) {
    if (!a || !*a) return;
    PILHA p = {0};
    if ((*a)->raiz) pilha_push(&p, (*a)->raiz, 0);
    while (p.n > 0) {
        NO *n = p.v[--p.n].no;
        // empilha os filhos antes de liberar o pai
        if (n->esq) pilha_push(&p, n->esq, 0);
        if (n->dir) pilha_push(&p, n->dir, 0);
        no_liberar(n);
    }
    free(p.v);
    free(*a);
    *a = NULL;
}

// insere chave e offset de forma iterativa devolve 0 se deu certo e -1 se faltou memória
int abb_inserir(ABB *a, const CHAVE *k, off_t offset) {
    // pp é o endereço do ponteiro que vai receber o novo nó
    NO **pp = &a->raiz;
    while (*pp) {
        int c = chave_comparar(k, &(*pp)->chave);
        a->st.comp_insercao++;
        // chave repetida só acrescenta o offset a árvore não muda
        if (c == 0)
            return offsets_adicionar(&(*pp)->offs, offset) ? 0 : -1;
        pp = (c < 0) ? &(*pp)->esq : &(*pp)->dir;
    }
    NO *n = no_criar(k, offset);
    if (!n) return -1;
    *pp = n;
    a->n_chaves++;
    return 0;
}

// Busca a chave descendo na árvore devolve a lista de offsets ou NULL se não existir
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

//Quantidade de chaves diferentes (um nó por chave)
long abb_num_chaves(const ABB *a) { return a->n_chaves; }
// Devolve uma cópia dos contadores de comparações
ARV_STATS abb_stats(const ABB *a) { return a->st; }

//altura sem recursão, guardando a profundidade de cada nó na pilha vazia = -1, folha = 0
int abb_altura(const ABB *a) {
    if (!a->raiz) return -1;
    PILHA p = {0};
    int maior = 0;
    pilha_push(&p, a->raiz, 0);
    while (p.n > 0) {
        ELEM e = p.v[--p.n];
        // aux é a profundidade do nó; guarda a maior encontrada
        if (e.aux > maior) maior = e.aux;
        if (e.no->esq) pilha_push(&p, e.no->esq, e.aux + 1);
        if (e.no->dir) pilha_push(&p, e.no->dir, e.aux + 1);
    }
    free(p.v);
    return maior;
}

//persistência: pré-ordem; cada nó grava chave, offsets e flags (bit0 = tem esq, bit1 = tem dir)

// Grava a árvore em pré-ordem usando pilha; devolve false se algum fwrite ou push falhar
bool abb_salvar(const ABB *a, FILE *f) {
    PILHA p = {0};
    bool ok = true;
    if (a->raiz) ok = pilha_push(&p, a->raiz, 0);
    while (ok && p.n > 0) {
        NO *n = p.v[--p.n].no;
        // grava chave, offsets e 1 byte de flags indicando quais filhos existem
        ok = chave_salvar(f, &n->chave) && offsets_salvar(f, &n->offs)
             && bin_w_u8(f, (n->esq ? 1u : 0u) | (n->dir ? 2u : 0u));
        //empilha dir antes de esq para que a esquerda seja gravada primeiro
        if (ok && n->dir) ok = pilha_push(&p, n->dir, 0);
        if (ok && n->esq) ok = pilha_push(&p, n->esq, 0);
    }
    free(p.v);
    return ok;
}

//lê um nó do arquivo (chave, offsets, flags) valida as flags e devolve NULL se algo falhar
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

//reconstrói a árvore lendo n_nos nós em pré-odem -- recria os ponteiros e devolve NULL se o arquivo estiver inconsistente
ABB *abb_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos) {
    ABB *a = abb_criar();
    if (!a) return NULL;
    if (n_nos == 0) return a;

    PILHA p = {0};
    unsigned fl;
    uint64_t lidos = 0;
    bool ok = true;

    //primeiro nó lido é a raiz
    NO *r = ler_no(f, tipo, &fl);
    if (!r) { abb_apagar(&a); return NULL; }
    a->raiz = r;
    lidos = 1;
    a->n_chaves = 1;
    //aux na pilha = filhos que ainda faltam ler deste nó (bit0 = esq, bit1 = dir)
    if (fl) ok = pilha_push(&p, r, (int)fl);

    while (ok && p.n > 0) {
        size_t t = p.n - 1;
        int pend = p.v[t].aux;
        //nó sem filhos pendentes: já está completo, sai da pilha
        if (pend == 0) { p.n--; continue; }
        NO *pai = p.v[t].no;
        //a esquerda é sempre lida antes da direita
        bool esq = (pend & 1) != 0;
        //marca como lido o filho que está prestes a ser carregado
        p.v[t].aux = esq ? (pend & ~1) : (pend & ~2);
        //mais nós do que o cabeçalho declarou o é arquivo corrompido
        if (lidos >= n_nos) { ok = false; break; }
        NO *c = ler_no(f, tipo, &fl);
        if (!c) { ok = false; break; }
        lidos++;
        a->n_chaves++;
        //liga o filho recém-lido ao pai
        if (esq) pai->esq = c; else pai->dir = c;
        //se o filho também tem filhos, ele vai para a pilha
        if (fl && !pilha_push(&p, c, (int)fl)) ok = false;
    }
    free(p.v);
    //erro ou quantidade de nós diferente da esperada: descarta a árvore
    if (!ok || lidos != n_nos) { abb_apagar(&a); return NULL; }
    return a;
}