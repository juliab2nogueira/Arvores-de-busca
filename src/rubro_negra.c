#include <stdlib.h>
#include "../include/rubro_negra.h"
#include "../include/binio.h"

//limite maximo de profundidade
#define PROF_MAX 256

//cores possiveis para cada no
enum { VERMELHO = 0, PRETO = 1 };

//estrutura de cada no da arvore
typedef struct no {
    CHAVE chave;
    OFFSETS offs;
    int cor;
    struct no *esq, *dir, *pai;
} NO;

//estrutura principal da arvore
struct rubro_negra {
    NO *raiz;
    long n_chaves;
    ARV_STATS st;
};

//libera a memoria de um no
static void no_liberar(NO *n) {
    chave_liberar(&n->chave);
    offsets_liberar(&n->offs);
    free(n);
}

//libera todos os nos da arvore
static void liberar_rec(NO *n) {
    if (!n) return;
    liberar_rec(n->esq);
    liberar_rec(n->dir);
    no_liberar(n);
}

//cria um novo no com uma chave e um deslocamento
static NO *no_criar(const CHAVE *k, off_t off) {
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    if (!chave_copiar(&n->chave, k)) { free(n); return NULL; }
    offsets_iniciar(&n->offs);
    if (!offsets_adicionar(&n->offs, off)) { no_liberar(n); return NULL; }
    //novo no comeca vermelho
    n->cor = VERMELHO;
    return n;
}

//cria uma arvore vazia
RUBRO_NEGRA *rb_criar(void) { return calloc(1, sizeof(RUBRO_NEGRA)); }

//apaga a arvore inteira e limpa o ponteiro
void rb_apagar(RUBRO_NEGRA **a) {
    if (!a || !*a) return;
    liberar_rec((*a)->raiz);
    free(*a);
    *a = NULL;
}

//muda a cor do no e conta se houve troca real
static void pintar(RUBRO_NEGRA *a, NO *n, int cor) {
    if (n->cor != cor) {
        n->cor = cor;
        a->st.recolors++;
    }
}

//gira a arvore para a esquerda para manter o equilibrio
static void rot_esq(RUBRO_NEGRA *a, NO *x) {
    NO *y = x->dir;
    x->dir = y->esq;
    if (y->esq) y->esq->pai = x;
    y->pai = x->pai;
    if (!x->pai) a->raiz = y;
    else if (x == x->pai->esq) x->pai->esq = y;
    else x->pai->dir = y;
    y->esq = x;
    x->pai = y;
    a->st.rotacoes++;
}

//gira a arvore para a direita para manter o equilibrio
static void rot_dir(RUBRO_NEGRA *a, NO *y) {
    NO *x = y->esq;
    y->esq = x->dir;
    if (x->dir) x->dir->pai = y;
    x->pai = y->pai;
    if (!y->pai) a->raiz = x;
    else if (y == y->pai->esq) y->pai->esq = x;
    else y->pai->dir = x;
    x->dir = y;
    y->pai = x;
    a->st.rotacoes++;
}

//ajusta cores e giros apos inserir um no
static void corrigir(RUBRO_NEGRA *a, NO *z) {
    while (z->pai && z->pai->cor == VERMELHO) {
        NO *p = z->pai;
        //pai nao e raiz pois a raiz e preta
        NO *g = p->pai;
        if (p == g->esq) {
            NO *tio = g->dir;
            //troca cores quando o tio tambem e vermelho
            if (tio && tio->cor == VERMELHO) {
                pintar(a, p, PRETO);
                pintar(a, tio, PRETO);
                pintar(a, g, VERMELHO);
                z = g;
            } else {
                //ajusta para o giro principal
                if (z == p->dir) {
                    z = p;
                    rot_esq(a, z);
                    p = z->pai;
                }
                //pinta e gira para equilibrar
                pintar(a, p, PRETO);
                pintar(a, g, VERMELHO);
                rot_dir(a, g);
            }
        } else {
            NO *tio = g->esq;
            if (tio && tio->cor == VERMELHO) {
                pintar(a, p, PRETO);
                pintar(a, tio, PRETO);
                pintar(a, g, VERMELHO);
                z = g;
            } else {
                if (z == p->esq) {
                    z = p;
                    rot_dir(a, z);
                    p = z->pai;
                }
                pintar(a, p, PRETO);
                pintar(a, g, VERMELHO);
                rot_esq(a, g);
            }
        }
    }
    //garante que a raiz fique preta no final
    pintar(a, a->raiz, PRETO);
}

//insere uma chave nova ou guarda novo local se ja existir
int rb_inserir(RUBRO_NEGRA *a, const CHAVE *k, off_t offset) {
    NO *pai = NULL, *cur = a->raiz;
    int c = 0;
    while (cur) {
        c = chave_comparar(k, &cur->chave);
        a->st.comp_insercao++;
        //se a chave ja existe so salva o novo offset
        if (c == 0)
            return offsets_adicionar(&cur->offs, offset) ? 0 : -1;
        pai = cur;
        cur = (c < 0) ? cur->esq : cur->dir;
    }
    NO *z = no_criar(k, offset);
    if (!z) return -1;
    z->pai = pai;
    if (!pai) a->raiz = z;
    else if (c < 0) pai->esq = z;
    else pai->dir = z;
    a->n_chaves++;
    corrigir(a, z);
    return 0;
}

//procura uma chave e retorna os deslocamentos ligados a ela
const OFFSETS *rb_buscar(RUBRO_NEGRA *a, const CHAVE *k) {
    NO *n = a->raiz;
    while (n) {
        int c = chave_comparar(k, &n->chave);
        a->st.comp_busca++;
        if (c == 0) return &n->offs;
        n = (c < 0) ? n->esq : n->dir;
    }
    return NULL;
}

//retorna o total de chaves guardadas
long rb_num_chaves(const RUBRO_NEGRA *a) { return a->n_chaves; }
//retorna as estatisticas coletadas
ARV_STATS rb_stats(const RUBRO_NEGRA *a) { return a->st; }

//calcula a altura de um trecho da arvore
static int altura_rec(const NO *n) {
    if (!n) return -1;
    int e = altura_rec(n->esq), d = altura_rec(n->dir);
    return 1 + (e > d ? e : d);
}

//retorna a altura total da arvore
int rb_altura(const RUBRO_NEGRA *a) { return altura_rec(a->raiz); }

//salva os dados de cada no no arquivo
static bool salvar_rec(const NO *n, FILE *f) {
    if (!n) return true;
    if (!chave_salvar(f, &n->chave) || !offsets_salvar(f, &n->offs)
        || !bin_w_u8(f, (unsigned)n->cor)
        || !bin_w_u8(f, (n->esq ? 1u : 0u) | (n->dir ? 2u : 0u)))
        return false;
    return salvar_rec(n->esq, f) && salvar_rec(n->dir, f);
}

//salva a arvore completa no arquivo
bool rb_salvar(const RUBRO_NEGRA *a, FILE *f) { return salvar_rec(a->raiz, f); }

//le um no do arquivo e confere se as regras da arvore estao validas
static NO *carregar_rec(FILE *f, ChaveTipo tipo, uint64_t *restam, int prof, long *cont, int *bh) {
    if (prof > PROF_MAX || *restam == 0) return NULL;
    (*restam)--;
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    unsigned cor, fl;
    if (!chave_carregar(f, tipo, &n->chave) || !offsets_carregar(f, &n->offs)
        || !bin_r_u8(f, &cor) || !bin_r_u8(f, &fl) || cor > 1 || fl > 3) {
        chave_liberar(&n->chave);
        offsets_liberar(&n->offs);
        free(n);
        return NULL;
    }
    n->cor = (int)cor;
    (*cont)++;
    //ramo vazio conta como preto na contagem
    int be = 1, bd = 1;
    if (fl & 1) {
        n->esq = carregar_rec(f, tipo, restam, prof + 1, cont, &be);
        if (!n->esq) goto erro;
        n->esq->pai = n;
    }
    if (fl & 2) {
        n->dir = carregar_rec(f, tipo, restam, prof + 1, cont, &bd);
        if (!n->dir) goto erro;
        n->dir->pai = n;
    }
    if (be != bd) goto erro;
    if (n->cor == VERMELHO && ((n->esq && n->esq->cor == VERMELHO) || (n->dir && n->dir->cor == VERMELHO)))
        goto erro;
    *bh = be + (n->cor == PRETO ? 1 : 0);
    return n;
erro:
    liberar_rec(n);
    return NULL;
}

//carrega uma arvore salva do arquivo
RUBRO_NEGRA *rb_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos) {
    RUBRO_NEGRA *a = rb_criar();
    if (!a) return NULL;
    if (n_nos == 0) return a;
    uint64_t restam = n_nos;
    int bh;
    a->raiz = carregar_rec(f, tipo, &restam, 0, &a->n_chaves, &bh);
    if (!a->raiz || restam != 0 || a->raiz->cor != PRETO) { rb_apagar(&a); return NULL; }
    return a;
}