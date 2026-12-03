#include "rubro_negra.h"
#include <stdlib.h>

typedef enum {
    COR_PRETO = 0,
    COR_VERMELHO = 1
} CorNo;

typedef struct no_rb_ {
    REGISTRO_INDICE *reg;
    CorNo cor;
    struct no_rb_ *esq;
    struct no_rb_ *dir;
    struct no_rb_ *pai;
} NO_RB;

struct rb_ {
    NO_RB *raiz;
    TipoChave tipo;
    int tamanho;
    MetricasArvore metricas;
};

static bool eh_vermelho(const NO_RB *no) {
    return no != NULL && no->cor == COR_VERMELHO;
}

static void definir_cor(RUBRO_NEGRA *rb, NO_RB *no, CorNo nova_cor) {
    if (no != NULL && no->cor != nova_cor) {
        no->cor = nova_cor;
        rb->metricas.recoloracoes++;
    }
}

static NO_RB *no_criar(TipoChave tipo, ValorChave chave, long offset) {
    NO_RB *novo = (NO_RB *)malloc(sizeof(NO_RB));
    if (novo == NULL) return NULL;

    novo->reg = reg_criar(tipo, chave, offset);
    if (novo->reg == NULL) {
        free(novo);
        return NULL;
    }

    novo->cor = COR_VERMELHO; /* Todo novo nó entra vermelho */
    novo->esq = NULL;
    novo->dir = NULL;
    novo->pai = NULL;
    return novo;
}

static void rotacao_esquerda(RUBRO_NEGRA *rb, NO_RB *x) {
    NO_RB *y = x->dir;
    x->dir = y->esq;
    if (y->esq != NULL) {
        y->esq->pai = x;
    }

    y->pai = x->pai;
    if (x->pai == NULL) {
        rb->raiz = y;
    } else if (x == x->pai->esq) {
        x->pai->esq = y;
    } else {
        x->pai->dir = y;
    }

    y->esq = x;
    x->pai = y;
    rb->metricas.rotacoes++;
}

static void rotacao_direita(RUBRO_NEGRA *rb, NO_RB *y) {
    NO_RB *x = y->esq;
    y->esq = x->dir;
    if (x->dir != NULL) {
        x->dir->pai = y;
    }

    x->pai = y->pai;
    if (y->pai == NULL) {
        rb->raiz = x;
    } else if (y == y->pai->esq) {
        y->pai->esq = x;
    } else {
        y->pai->dir = x;
    }

    x->dir = y;
    y->pai = x;
    rb->metricas.rotacoes++;
}

static void corrigir_insercao(RUBRO_NEGRA *rb, NO_RB *z) {
    while (z != rb->raiz && eh_vermelho(z->pai)) {
        NO_RB *pai = z->pai;
        NO_RB *avo = pai->pai;

        if (pai == avo->esq) {
            NO_RB *tio = avo->dir;

            if (eh_vermelho(tio)) {
                /* Caso 1: Tio vermelho -> apenas recoloração */
                definir_cor(rb, pai, COR_PRETO);
                definir_cor(rb, tio, COR_PRETO);
                definir_cor(rb, avo, COR_VERMELHO);
                z = avo;
            } else {
                /* Caso 2: Tio preto e z é filho direito -> rotação esquerda no pai */
                if (z == pai->dir) {
                    z = pai;
                    rotacao_esquerda(rb, z);
                    pai = z->pai;
                    avo = pai->pai;
                }
                /* Caso 3: Tio preto e z é filho esquerdo -> recoloração + rotação direita no avô */
                definir_cor(rb, pai, COR_PRETO);
                definir_cor(rb, avo, COR_VERMELHO);
                rotacao_direita(rb, avo);
            }
        } else {
            NO_RB *tio = avo->esq;

            if (eh_vermelho(tio)) {
                /* Caso 1 espelhado */
                definir_cor(rb, pai, COR_PRETO);
                definir_cor(rb, tio, COR_PRETO);
                definir_cor(rb, avo, COR_VERMELHO);
                z = avo;
            } else {
                /* Caso 2 espelhado */
                if (z == pai->esq) {
                    z = pai;
                    rotacao_direita(rb, z);
                    pai = z->pai;
                    avo = pai->pai;
                }
                /* Caso 3 espelhado */
                definir_cor(rb, pai, COR_PRETO);
                definir_cor(rb, avo, COR_VERMELHO);
                rotacao_esquerda(rb, avo);
            }
        }
    }

    definir_cor(rb, rb->raiz, COR_PRETO);
}

RUBRO_NEGRA *rb_criar(TipoChave tipo) {
    RUBRO_NEGRA *rb = (RUBRO_NEGRA *)calloc(1, sizeof(RUBRO_NEGRA));
    if (rb != NULL) {
        rb->tipo = tipo;
    }
    return rb;
}

static void apagar_no(NO_RB *r) {
    if (r == NULL) return;
    apagar_no(r->esq);
    apagar_no(r->dir);
    reg_apagar(&r->reg);
    free(r);
}

void rb_apagar(RUBRO_NEGRA **rb) {
    if (rb == NULL || *rb == NULL) return;
    apagar_no((*rb)->raiz);
    free(*rb);
    *rb = NULL;
}

bool rb_inserir(RUBRO_NEGRA *rb, ValorChave chave, long offset) {
    if (rb == NULL) return false;

    NO_RB *pai = NULL;
    NO_RB *atual = rb->raiz;

    while (atual != NULL) {
        pai = atual;
        rb->metricas.comparacoes_insercao++;
        int cmp = reg_comparar_chave(atual->reg, rb->tipo, chave);

        if (cmp < 0) {
            atual = atual->esq;
        } else if (cmp > 0) {
            atual = atual->dir;
        } else {
            /* Chave já existente: anexa offset sem alterar estrutura ou cores */
            return reg_adicionar_offset(atual->reg, offset);
        }
    }

    NO_RB *novo = no_criar(rb->tipo, chave, offset);
    if (novo == NULL) return false;

    novo->pai = pai;
    if (pai == NULL) {
        rb->raiz = novo;
    } else {
        int cmp = reg_comparar_regs(novo->reg, pai->reg);
        if (cmp < 0) {
            pai->esq = novo;
        } else {
            pai->dir = novo;
        }
    }

    rb->tamanho++;
    corrigir_insercao(rb, novo);
    return true;
}

const long *rb_buscar(RUBRO_NEGRA *rb, ValorChave chave, int *qtd_offsets) {
    if (qtd_offsets != NULL) *qtd_offsets = 0;
    if (rb == NULL) return NULL;

    NO_RB *atual = rb->raiz;
    while (atual != NULL) {
        rb->metricas.comparacoes_busca++;
        int cmp = reg_comparar_chave(atual->reg, rb->tipo, chave);
        if (cmp == 0) {
            return reg_get_offsets(atual->reg, qtd_offsets);
        }
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }
    return NULL;
}

int rb_tamanho(const RUBRO_NEGRA *rb) {
    return rb == NULL ? 0 : rb->tamanho;
}

/* Convenção: árvore vazia = 0, folha = 1 (mesma da ABB e AVL) */
static int altura_no(const NO_RB *r) {
    if (r == NULL) return 0;
    int he = altura_no(r->esq);
    int hd = altura_no(r->dir);
    return 1 + (he > hd ? he : hd);
}

int rb_altura(const RUBRO_NEGRA *rb) {
    return rb == NULL ? 0 : altura_no(rb->raiz);
}

MetricasArvore rb_get_metricas(const RUBRO_NEGRA *rb) {
    MetricasArvore vazia = {0, 0, 0, 0};
    return rb == NULL ? vazia : rb->metricas;
}

void rb_resetar_metricas(RUBRO_NEGRA *rb) {
    if (rb != NULL) {
        rb->metricas.comparacoes_insercao = 0;
        rb->metricas.comparacoes_busca = 0;
        rb->metricas.rotacoes = 0;
        rb->metricas.recoloracoes = 0;
    }
}

static void salvar_pre_ordem(const NO_RB *r, FILE *fp) {
    unsigned char existe = (r != NULL) ? 1 : 0;
    fwrite(&existe, sizeof(unsigned char), 1, fp);
    if (r == NULL) return;

    unsigned char cor = (unsigned char)r->cor;
    fwrite(&cor, sizeof(unsigned char), 1, fp);
    reg_salvar_dados(fp, r->reg);
    salvar_pre_ordem(r->esq, fp);
    salvar_pre_ordem(r->dir, fp);
}

void rb_salvar_nos(const RUBRO_NEGRA *rb, FILE *fp) {
    if (rb == NULL || fp == NULL) return;
    fwrite(&rb->tamanho, sizeof(int), 1, fp);
    salvar_pre_ordem(rb->raiz, fp);
}

static NO_RB *carregar_pre_ordem(TipoChave tipo, NO_RB *pai, FILE *fp, bool *erro) {
    unsigned char existe = 0;
    if (fread(&existe, sizeof(unsigned char), 1, fp) != 1) {
        *erro = true;
        return NULL;
    }
    if (!existe) return NULL;

    NO_RB *n = (NO_RB *)malloc(sizeof(NO_RB));
    if (n == NULL) {
        *erro = true;
        return NULL;
    }

    unsigned char cor = 0;
    if (fread(&cor, sizeof(unsigned char), 1, fp) != 1) {
        free(n);
        *erro = true;
        return NULL;
    }
    n->cor = (CorNo)cor;
    n->pai = pai;

    n->reg = reg_carregar_dados(fp, tipo);
    if (n->reg == NULL) {
        free(n);
        *erro = true;
        return NULL;
    }
    n->esq = carregar_pre_ordem(tipo, n, fp, erro);
    n->dir = carregar_pre_ordem(tipo, n, fp, erro);
    return n;
}

bool rb_carregar_nos(RUBRO_NEGRA *rb, FILE *fp) {
    if (rb == NULL || fp == NULL) return false;
    apagar_no(rb->raiz);
    rb->raiz = NULL;

    if (fread(&rb->tamanho, sizeof(int), 1, fp) != 1) return false;
    bool erro = false;
    rb->raiz = carregar_pre_ordem(rb->tipo, NULL, fp, &erro);
    if (erro) {
        apagar_no(rb->raiz);
        rb->raiz = NULL;
        rb->tamanho = 0;
        return false;
    }
    return true;
}