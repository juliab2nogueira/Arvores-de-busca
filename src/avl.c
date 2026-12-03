#include "avl.h"
#include <stdlib.h>

typedef struct no_avl_ {
    REGISTRO_INDICE *reg;
    int altura;
    struct no_avl_ *esq;
    struct no_avl_ *dir;
} NO_AVL;

struct avl_ {
    NO_AVL *raiz;
    TipoChave tipo;
    int tamanho;
    MetricasArvore metricas;
};

static int maximo(int a, int b) {
    return a > b ? a : b;
}

/* Convenção: NULL = 0, folha = 1 */
static int altura_no(const NO_AVL *no) {
    return no == NULL ? 0 : no->altura;
}

static int fator_balanceamento(const NO_AVL *no) {
    return no == NULL ? 0 : altura_no(no->esq) - altura_no(no->dir);
}

static void atualizar_altura(NO_AVL *no) {
    if (no != NULL) {
        no->altura = 1 + maximo(altura_no(no->esq), altura_no(no->dir));
    }
}

static NO_AVL *no_criar(TipoChave tipo, ValorChave chave, long offset) {
    NO_AVL *novo = (NO_AVL *)malloc(sizeof(NO_AVL));
    if (novo == NULL) return NULL;

    novo->reg = reg_criar(tipo, chave, offset);
    if (novo->reg == NULL) {
        free(novo);
        return NULL;
    }

    novo->altura = 1;
    novo->esq = NULL;
    novo->dir = NULL;
    return novo;
}

static NO_AVL *rotacao_direita(AVL *avl, NO_AVL *a) {
    NO_AVL *b = a->esq;
    NO_AVL *t2 = b->dir;

    b->dir = a;
    a->esq = t2;

    atualizar_altura(a);
    atualizar_altura(b);
    avl->metricas.rotacoes++;

    return b;
}

static NO_AVL *rotacao_esquerda(AVL *avl, NO_AVL *a) {
    NO_AVL *b = a->dir;
    NO_AVL *t2 = b->esq;

    b->esq = a;
    a->dir = t2;

    atualizar_altura(a);
    atualizar_altura(b);
    avl->metricas.rotacoes++;

    return b;
}

static NO_AVL *rotacao_esquerda_direita(AVL *avl, NO_AVL *a) {
    a->esq = rotacao_esquerda(avl, a->esq);
    return rotacao_direita(avl, a);
}

static NO_AVL *rotacao_direita_esquerda(AVL *avl, NO_AVL *a) {
    a->dir = rotacao_direita(avl, a->dir);
    return rotacao_esquerda(avl, a);
}

static NO_AVL *rebalancear(AVL *avl, NO_AVL *a) {
    if (a == NULL) return NULL;

    atualizar_altura(a);
    int fb_a = fator_balanceamento(a);

    if (fb_a == 2) {
        if (fator_balanceamento(a->esq) >= 0) {
            return rotacao_direita(avl, a);
        }
        return rotacao_esquerda_direita(avl, a);
    }

    if (fb_a == -2) {
        if (fator_balanceamento(a->dir) <= 0) {
            return rotacao_esquerda(avl, a);
        }
        return rotacao_direita_esquerda(avl, a);
    }

    return a;
}

static NO_AVL *inserir_no(AVL *avl, NO_AVL *raiz, ValorChave chave, long offset, bool *nova_chave, bool *ok) {
    if (raiz == NULL) {
        NO_AVL *novo = no_criar(avl->tipo, chave, offset);
        if (novo != NULL) {
            *nova_chave = true;
            *ok = true;
        }
        return novo;
    }

    avl->metricas.comparacoes_insercao++;
    int cmp = reg_comparar_chave(raiz->reg, avl->tipo, chave);

    if (cmp < 0) {
        raiz->esq = inserir_no(avl, raiz->esq, chave, offset, nova_chave, ok);
    } else if (cmp > 0) {
        raiz->dir = inserir_no(avl, raiz->dir, chave, offset, nova_chave, ok);
    } else {
        /* Chave duplicada: não altera estrutura nem altura da árvore */
        *nova_chave = false;
        *ok = reg_adicionar_offset(raiz->reg, offset);
        return raiz;
    }

    if (!*nova_chave) return raiz;
    return rebalancear(avl, raiz);
}

AVL *avl_criar(TipoChave tipo) {
    AVL *avl = (AVL *)calloc(1, sizeof(AVL));
    if (avl != NULL) {
        avl->tipo = tipo;
    }
    return avl;
}

static void apagar_no(NO_AVL *raiz) {
    if (raiz == NULL) return;
    apagar_no(raiz->esq);
    apagar_no(raiz->dir);
    reg_apagar(&raiz->reg);
    free(raiz);
}

void avl_apagar(AVL **avl) {
    if (avl == NULL || *avl == NULL) return;
    apagar_no((*avl)->raiz);
    free(*avl);
    *avl = NULL;
}

bool avl_inserir(AVL *avl, ValorChave chave, long offset) {
    if (avl == NULL) return false;
    bool nova_chave = false;
    bool ok = false;
    avl->raiz = inserir_no(avl, avl->raiz, chave, offset, &nova_chave, &ok);
    if (nova_chave) {
        avl->tamanho++;
    }
    return ok;
}

const long *avl_buscar(AVL *avl, ValorChave chave, int *qtd_offsets) {
    if (qtd_offsets != NULL) *qtd_offsets = 0;
    if (avl == NULL) return NULL;

    NO_AVL *atual = avl->raiz;
    while (atual != NULL) {
        avl->metricas.comparacoes_busca++;
        int cmp = reg_comparar_chave(atual->reg, avl->tipo, chave);
        if (cmp == 0) {
            return reg_get_offsets(atual->reg, qtd_offsets);
        }
        atual = (cmp < 0) ? atual->esq : atual->dir;
    }
    return NULL;
}

int avl_tamanho(const AVL *avl) {
    return avl == NULL ? 0 : avl->tamanho;
}

int avl_altura(const AVL *avl) {
    return avl == NULL ? 0 : altura_no(avl->raiz);
}

MetricasArvore avl_get_metricas(const AVL *avl) {
    MetricasArvore vazia = {0, 0, 0, 0};
    return avl == NULL ? vazia : avl->metricas;
}

void avl_resetar_metricas(AVL *avl) {
    if (avl != NULL) {
        avl->metricas.comparacoes_insercao = 0;
        avl->metricas.comparacoes_busca = 0;
        avl->metricas.rotacoes = 0;
        avl->metricas.recoloracoes = 0;
    }
}

static void salvar_pre_ordem(const NO_AVL *r, FILE *fp) {
    unsigned char existe = (r != NULL) ? 1 : 0;
    fwrite(&existe, sizeof(unsigned char), 1, fp);
    if (r == NULL) return;

    fwrite(&r->altura, sizeof(int), 1, fp);
    reg_salvar_dados(fp, r->reg);
    salvar_pre_ordem(r->esq, fp);
    salvar_pre_ordem(r->dir, fp);
}

void avl_salvar_nos(const AVL *avl, FILE *fp) {
    if (avl == NULL || fp == NULL) return;
    fwrite(&avl->tamanho, sizeof(int), 1, fp);
    salvar_pre_ordem(avl->raiz, fp);
}

static NO_AVL *carregar_pre_ordem(TipoChave tipo, FILE *fp, bool *erro) {
    unsigned char existe = 0;
    if (fread(&existe, sizeof(unsigned char), 1, fp) != 1) {
        *erro = true;
        return NULL;
    }
    if (!existe) return NULL;

    NO_AVL *n = (NO_AVL *)malloc(sizeof(NO_AVL));
    if (n == NULL) {
        *erro = true;
        return NULL;
    }
    if (fread(&n->altura, sizeof(int), 1, fp) != 1) {
        free(n);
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

bool avl_carregar_nos(AVL *avl, FILE *fp) {
    if (avl == NULL || fp == NULL) return false;
    apagar_no(avl->raiz);
    avl->raiz = NULL;

    if (fread(&avl->tamanho, sizeof(int), 1, fp) != 1) return false;
    bool erro = false;
    avl->raiz = carregar_pre_ordem(avl->tipo, fp, &erro);
    if (erro) {
        apagar_no(avl->raiz);
        avl->raiz = NULL;
        avl->tamanho = 0;
        return false;
    }
    return true;
}