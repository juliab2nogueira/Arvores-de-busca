#include "estrutura.h"
#include "abb.h"
#include "avl.h"
#include "rubro_negra.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC_IDX 0x49445832 /* "IDX2" */

typedef enum {
    T_ABB,
    T_AVL,
    T_RUBRO_NEGRA
} TIPO_ARVORE;

struct estrutura {
    TIPO_ARVORE tipo;
    TipoChave tipo_chave;
    char coluna[128];
    void *ptr;
};

static bool parse_tipo(const char *s, TIPO_ARVORE *t) {
    if (!s) return false;
    if (strcmp(s, "abb") == 0)              *t = T_ABB;
    else if (strcmp(s, "avl") == 0)         *t = T_AVL;
    else if (strcmp(s, "rubro_negra") == 0) *t = T_RUBRO_NEGRA;
    else return false;
    return true;
}

static ESTRUTURA *est_criar_por_enum(TIPO_ARVORE t, TipoChave tipo_chave, const char *coluna) {
    ESTRUTURA *e = (ESTRUTURA *)malloc(sizeof *e);
    if (!e) return NULL;

    e->tipo = t;
    e->tipo_chave = tipo_chave;
    snprintf(e->coluna, sizeof(e->coluna), "%s", coluna ? coluna : "");

    switch (t) {
        case T_ABB:         e->ptr = abb_criar(tipo_chave); break;
        case T_AVL:         e->ptr = avl_criar(tipo_chave); break;
        case T_RUBRO_NEGRA: e->ptr = rb_criar(tipo_chave); break;
        default:            e->ptr = NULL; break;
    }

    if (!e->ptr) {
        free(e);
        return NULL;
    }
    return e;
}

ESTRUTURA *est_criar(const char *nome_arvore, TipoChave tipo_chave, const char *coluna) {
    TIPO_ARVORE t;
    if (!parse_tipo(nome_arvore, &t)) return NULL;
    return est_criar_por_enum(t, tipo_chave, coluna);
}

void est_apagar(ESTRUTURA **e) {
    if (!e || !*e) return;

    void *p = (*e)->ptr;
    switch ((*e)->tipo) {
        case T_ABB:         abb_apagar((ABB **)&p); break;
        case T_AVL:         avl_apagar((AVL **)&p); break;
        case T_RUBRO_NEGRA: rb_apagar((RUBRO_NEGRA **)&p); break;
    }

    free(*e);
    *e = NULL;
}

bool est_inserir(ESTRUTURA *e, ValorChave chave, long offset) {
    if (!e) return false;
    switch (e->tipo) {
        case T_ABB:         return abb_inserir(e->ptr, chave, offset);
        case T_AVL:         return avl_inserir(e->ptr, chave, offset);
        case T_RUBRO_NEGRA: return rb_inserir(e->ptr, chave, offset);
    }
    return false;
}

const long *est_buscar(ESTRUTURA *e, ValorChave chave, int *qtd_offsets) {
    if (qtd_offsets) *qtd_offsets = 0;
    if (!e) return NULL;

    switch (e->tipo) {
        case T_ABB:         return abb_buscar(e->ptr, chave, qtd_offsets);
        case T_AVL:         return avl_buscar(e->ptr, chave, qtd_offsets);
        case T_RUBRO_NEGRA: return rb_buscar(e->ptr, chave, qtd_offsets);
    }
    return NULL;
}

const char *est_nome_tipo(const ESTRUTURA *e) {
    if (!e) return "desconhecido";
    switch (e->tipo) {
        case T_ABB:         return "abb";
        case T_AVL:         return "avl";
        case T_RUBRO_NEGRA: return "rubro_negra";
    }
    return "desconhecido";
}

TipoChave est_tipo_chave(const ESTRUTURA *e) {
    return e ? e->tipo_chave : CHAVE_STRING;
}

const char *est_coluna(const ESTRUTURA *e) {
    return e ? e->coluna : "";
}

int est_tamanho(const ESTRUTURA *e) {
    if (!e) return 0;
    switch (e->tipo) {
        case T_ABB:         return abb_tamanho(e->ptr);
        case T_AVL:         return avl_tamanho(e->ptr);
        case T_RUBRO_NEGRA: return rb_tamanho(e->ptr);
    }
    return 0;
}

int est_altura(const ESTRUTURA *e) {
    if (!e) return 0;
    switch (e->tipo) {
        case T_ABB:         return abb_altura(e->ptr);
        case T_AVL:         return avl_altura(e->ptr);
        case T_RUBRO_NEGRA: return rb_altura(e->ptr);
    }
    return 0;
}

MetricasArvore est_metricas(const ESTRUTURA *e) {
    MetricasArvore vazia = {0, 0, 0, 0};
    if (!e) return vazia;
    switch (e->tipo) {
        case T_ABB:         return abb_get_metricas(e->ptr);
        case T_AVL:         return avl_get_metricas(e->ptr);
        case T_RUBRO_NEGRA: return rb_get_metricas(e->ptr);
    }
    return vazia;
}

void est_resetar_metricas(ESTRUTURA *e) {
    if (!e) return;
    switch (e->tipo) {
        case T_ABB:         abb_resetar_metricas(e->ptr); break;
        case T_AVL:         avl_resetar_metricas(e->ptr); break;
        case T_RUBRO_NEGRA: rb_resetar_metricas(e->ptr); break;
    }
}

bool est_salvar_indice(const ESTRUTURA *e, const char *caminho_idx, long tamanho_dataset) {
    if (!e || !caminho_idx) return false;

    FILE *fp = fopen(caminho_idx, "wb");
    if (!fp) return false;

    unsigned int magic = MAGIC_IDX;
    fwrite(&magic, sizeof(unsigned int), 1, fp);
    fwrite(&e->tipo, sizeof(TIPO_ARVORE), 1, fp);
    fwrite(&e->tipo_chave, sizeof(TipoChave), 1, fp);
    fwrite(e->coluna, sizeof(char), sizeof(e->coluna), fp);
    fwrite(&tamanho_dataset, sizeof(long), 1, fp);

    switch (e->tipo) {
        case T_ABB:         abb_salvar_nos(e->ptr, fp); break;
        case T_AVL:         avl_salvar_nos(e->ptr, fp); break;
        case T_RUBRO_NEGRA: rb_salvar_nos(e->ptr, fp); break;
    }

    fclose(fp);
    return true;
}

ESTRUTURA *est_carregar_indice(const char *caminho_idx, long tamanho_dataset_atual) {
    if (!caminho_idx) return NULL;

    FILE *fp = fopen(caminho_idx, "rb");
    if (!fp) return NULL;

    unsigned int magic = 0;
    TIPO_ARVORE tipo;
    TipoChave tipo_chave;
    char coluna[128];
    long tamanho_dataset_salvo = 0;

    if (fread(&magic, sizeof(unsigned int), 1, fp) != 1 || magic != MAGIC_IDX ||
        fread(&tipo, sizeof(TIPO_ARVORE), 1, fp) != 1 ||
        fread(&tipo_chave, sizeof(TipoChave), 1, fp) != 1 ||
        fread(coluna, sizeof(char), sizeof(coluna), fp) != sizeof(coluna) ||
        fread(&tamanho_dataset_salvo, sizeof(long), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    /* Detecta índice incompatível caso o arquivo de dados tenha sido alterado */
    if (tamanho_dataset_atual >= 0 && tamanho_dataset_salvo != tamanho_dataset_atual) {
        fclose(fp);
        return NULL;
    }

    ESTRUTURA *e = est_criar_por_enum(tipo, tipo_chave, coluna);
    if (!e) {
        fclose(fp);
        return NULL;
    }

    bool ok = false;
    switch (tipo) {
        case T_ABB:         ok = abb_carregar_nos(e->ptr, fp); break;
        case T_AVL:         ok = avl_carregar_nos(e->ptr, fp); break;
        case T_RUBRO_NEGRA: ok = rb_carregar_nos(e->ptr, fp); break;
    }

    fclose(fp);
    if (!ok) {
        est_apagar(&e);
        return NULL;
    }
    return e;
}