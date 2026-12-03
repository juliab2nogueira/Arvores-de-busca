#include "arvore_indice.h"
#include "abb.h"
#include "avl.h"
#include "rubro_negra.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC_IDX 0x49445832 /* "IDX2" */

struct arvore_indice_ {
    TipoArvore tipo_arv;
    TipoChave tipo_chave;
    char coluna[128];
    void *impl;
};

ARVORE_INDICE *arvore_criar(TipoArvore tipo_arv, TipoChave tipo_chave, const char *coluna) {
    ARVORE_INDICE *arv = (ARVORE_INDICE *)malloc(sizeof(ARVORE_INDICE));
    if (arv == NULL) return NULL;

    arv->tipo_arv = tipo_arv;
    arv->tipo_chave = tipo_chave;
    strncpy(arv->coluna, coluna != NULL ? coluna : "", sizeof(arv->coluna) - 1);
    arv->coluna[sizeof(arv->coluna) - 1] = '\0';

    if (tipo_arv == TIPO_ABB) {
        arv->impl = abb_criar(tipo_chave);
    } else if (tipo_arv == TIPO_AVL) {
        arv->impl = avl_criar(tipo_chave);
    } else {
        arv->impl = rb_criar(tipo_chave);
    }

    if (arv->impl == NULL) {
        free(arv);
        return NULL;
    }
    return arv;
}

void arvore_apagar(ARVORE_INDICE **arv) {
    if (arv == NULL || *arv == NULL) return;

    if ((*arv)->tipo_arv == TIPO_ABB) {
        ABB *p = (ABB *)(*arv)->impl;
        abb_apagar(&p);
    } else if ((*arv)->tipo_arv == TIPO_AVL) {
        AVL *p = (AVL *)(*arv)->impl;
        avl_apagar(&p);
    } else {
        RUBRO_NEGRA *p = (RUBRO_NEGRA *)(*arv)->impl;
        rb_apagar(&p);
    }

    free(*arv);
    *arv = NULL;
}

bool arvore_inserir(ARVORE_INDICE *arv, ValorChave chave, long offset) {
    if (arv == NULL) return false;
    if (arv->tipo_arv == TIPO_ABB) return abb_inserir((ABB *)arv->impl, chave, offset);
    if (arv->tipo_arv == TIPO_AVL) return avl_inserir((AVL *)arv->impl, chave, offset);
    return rb_inserir((RUBRO_NEGRA *)arv->impl, chave, offset);
}

const long *arvore_buscar(ARVORE_INDICE *arv, ValorChave chave, int *qtd_offsets) {
    if (arv == NULL) return NULL;
    if (arv->tipo_arv == TIPO_ABB) return abb_buscar((ABB *)arv->impl, chave, qtd_offsets);
    if (arv->tipo_arv == TIPO_AVL) return avl_buscar((AVL *)arv->impl, chave, qtd_offsets);
    return rb_buscar((RUBRO_NEGRA *)arv->impl, chave, qtd_offsets);
}

TipoArvore arvore_get_tipo(const ARVORE_INDICE *arv) { return arv->tipo_arv; }
TipoChave arvore_get_tipo_chave(const ARVORE_INDICE *arv) { return arv->tipo_chave; }
const char *arvore_get_coluna(const ARVORE_INDICE *arv) { return arv->coluna; }

int arvore_tamanho(const ARVORE_INDICE *arv) {
    if (arv == NULL) return 0;
    if (arv->tipo_arv == TIPO_ABB) return abb_tamanho((const ABB *)arv->impl);
    if (arv->tipo_arv == TIPO_AVL) return avl_tamanho((const AVL *)arv->impl);
    return rb_tamanho((const RUBRO_NEGRA *)arv->impl);
}

int arvore_altura(const ARVORE_INDICE *arv) {
    if (arv == NULL) return 0;
    if (arv->tipo_arv == TIPO_ABB) return abb_altura((const ABB *)arv->impl);
    if (arv->tipo_arv == TIPO_AVL) return avl_altura((const AVL *)arv->impl);
    return rb_altura((const RUBRO_NEGRA *)arv->impl);
}

MetricasArvore arvore_get_metricas(const ARVORE_INDICE *arv) {
    MetricasArvore vazia = {0, 0, 0, 0};
    if (arv == NULL) return vazia;
    if (arv->tipo_arv == TIPO_ABB) return abb_get_metricas((const ABB *)arv->impl);
    if (arv->tipo_arv == TIPO_AVL) return avl_get_metricas((const AVL *)arv->impl);
    return rb_get_metricas((const RUBRO_NEGRA *)arv->impl);
}

bool arvore_salvar_arquivo(const ARVORE_INDICE *arv, const char *caminho_idx, long tamanho_dataset) {
    if (arv == NULL || caminho_idx == NULL) return false;

    FILE *fp = fopen(caminho_idx, "wb");
    if (fp == NULL) return false;

    unsigned int magic = MAGIC_IDX;
    fwrite(&magic, sizeof(unsigned int), 1, fp);
    fwrite(&arv->tipo_arv, sizeof(TipoArvore), 1, fp);
    fwrite(&arv->tipo_chave, sizeof(TipoChave), 1, fp);
    fwrite(arv->coluna, sizeof(char), sizeof(arv->coluna), fp);
    fwrite(&tamanho_dataset, sizeof(long), 1, fp);

    if (arv->tipo_arv == TIPO_ABB) {
        abb_salvar_nos((const ABB *)arv->impl, fp);
    } else if (arv->tipo_arv == TIPO_AVL) {
        avl_salvar_nos((const AVL *)arv->impl, fp);
    } else {
        rb_salvar_nos((const RUBRO_NEGRA *)arv->impl, fp);
    }

    fclose(fp);
    return true;
}

ARVORE_INDICE *arvore_carregar_arquivo(const char *caminho_idx, long tamanho_dataset_atual) {
    if (caminho_idx == NULL) return NULL;

    FILE *fp = fopen(caminho_idx, "rb");
    if (fp == NULL) return NULL;

    unsigned int magic = 0;
    TipoArvore tipo_arv;
    TipoChave tipo_chave;
    char coluna[128];
    long tamanho_dataset_salvo = 0;

    if (fread(&magic, sizeof(unsigned int), 1, fp) != 1 || magic != MAGIC_IDX ||
        fread(&tipo_arv, sizeof(TipoArvore), 1, fp) != 1 ||
        fread(&tipo_chave, sizeof(TipoChave), 1, fp) != 1 ||
        fread(coluna, sizeof(char), sizeof(coluna), fp) != sizeof(coluna) ||
        fread(&tamanho_dataset_salvo, sizeof(long), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    /* Valida compatibilidade com o arquivo de dados */
    if (tamanho_dataset_atual >= 0 && tamanho_dataset_salvo != tamanho_dataset_atual) {
        fclose(fp);
        return NULL;
    }

    ARVORE_INDICE *arv = arvore_criar(tipo_arv, tipo_chave, coluna);
    if (arv == NULL) {
        fclose(fp);
        return NULL;
    }

    bool ok = false;
    if (tipo_arv == TIPO_ABB) {
        ok = abb_carregar_nos((ABB *)arv->impl, fp);
    } else if (tipo_arv == TIPO_AVL) {
        ok = avl_carregar_nos((AVL *)arv->impl, fp);
    } else {
        ok = rb_carregar_nos((RUBRO_NEGRA *)arv->impl, fp);
    }

    fclose(fp);
    if (!ok) {
        arvore_apagar(&arv);
        return NULL;
    }
    return arv;
}