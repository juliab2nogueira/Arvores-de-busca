#include "indice_item.h"
#include <stdlib.h>
#include <string.h>

struct registro_indice_ {
    TipoChave tipo;
    ValorChave chave;
    long *offsets;
    int qtd_offsets;
    int cap_offsets;
};

static char *duplicar_string(const char *s) {
    if (s == NULL) return NULL;
    size_t len = strlen(s) + 1;
    char *copia = (char *)malloc(len);
    if (copia != NULL) memcpy(copia, s, len);
    return copia;
}

REGISTRO_INDICE *reg_criar(TipoChave tipo, ValorChave chave, long offset) {
    REGISTRO_INDICE *reg = (REGISTRO_INDICE *)malloc(sizeof(REGISTRO_INDICE));
    if (reg == NULL) return NULL;

    reg->tipo = tipo;
    if (tipo == CHAVE_STRING) {
        reg->chave.s = duplicar_string(chave.s);
        if (reg->chave.s == NULL) {
            free(reg);
            return NULL;
        }
    } else {
        reg->chave = chave;
    }

    reg->cap_offsets = 4;
    reg->qtd_offsets = 0;
    reg->offsets = (long *)malloc(sizeof(long) * (size_t)reg->cap_offsets);
    if (reg->offsets == NULL) {
        if (tipo == CHAVE_STRING) free(reg->chave.s);
        free(reg);
        return NULL;
    }

    if (offset >= 0) {
        reg->offsets[reg->qtd_offsets++] = offset;
    }

    return reg;
}

void reg_apagar(REGISTRO_INDICE **reg) {
    if (reg == NULL || *reg == NULL) return;
    if ((*reg)->tipo == CHAVE_STRING) {
        free((*reg)->chave.s);
    }
    free((*reg)->offsets);
    free(*reg);
    *reg = NULL;
}

bool reg_adicionar_offset(REGISTRO_INDICE *reg, long offset) {
    if (reg == NULL || offset < 0) return false;

    /* Evita offset duplicado dentro do mesmo nó, caso ocorra */
    if (reg->qtd_offsets > 0 && reg->offsets[reg->qtd_offsets - 1] == offset) {
        return true;
    }

    if (reg->qtd_offsets == reg->cap_offsets) {
        int nova_cap = reg->cap_offsets * 2;
        long *novo_arr = (long *)realloc(reg->offsets, sizeof(long) * (size_t)nova_cap);
        if (novo_arr == NULL) return false;
        reg->offsets = novo_arr;
        reg->cap_offsets = nova_cap;
    }

    reg->offsets[reg->qtd_offsets++] = offset;
    return true;
}

int reg_comparar_chave(const REGISTRO_INDICE *reg, TipoChave tipo, ValorChave chave) {
    if (tipo == CHAVE_INT) {
        if (chave.i < reg->chave.i) return -1;
        if (chave.i > reg->chave.i) return 1;
        return 0;
    }
    if (tipo == CHAVE_DOUBLE) {
        if (chave.d < reg->chave.d) return -1;
        if (chave.d > reg->chave.d) return 1;
        return 0;
    }
    return strcmp(chave.s, reg->chave.s);
}

int reg_comparar_regs(const REGISTRO_INDICE *a, const REGISTRO_INDICE *b) {
    return reg_comparar_chave(b, a->tipo, a->chave);
}

TipoChave reg_get_tipo(const REGISTRO_INDICE *reg) {
    return reg->tipo;
}

ValorChave reg_get_chave(const REGISTRO_INDICE *reg) {
    return reg->chave;
}

const long *reg_get_offsets(const REGISTRO_INDICE *reg, int *qtd) {
    if (reg == NULL) {
        if (qtd != NULL) *qtd = 0;
        return NULL;
    }
    if (qtd != NULL) *qtd = reg->qtd_offsets;
    return reg->offsets;
}

void reg_salvar_dados(FILE *fp, const REGISTRO_INDICE *reg) {
    if (reg->tipo == CHAVE_INT) {
        fwrite(&reg->chave.i, sizeof(int), 1, fp);
    } else if (reg->tipo == CHAVE_DOUBLE) {
        fwrite(&reg->chave.d, sizeof(double), 1, fp);
    } else {
        int len = (int)strlen(reg->chave.s);
        fwrite(&len, sizeof(int), 1, fp);
        fwrite(reg->chave.s, sizeof(char), (size_t)len, fp);
    }
    fwrite(&reg->qtd_offsets, sizeof(int), 1, fp);
    fwrite(reg->offsets, sizeof(long), (size_t)reg->qtd_offsets, fp);
}

REGISTRO_INDICE *reg_carregar_dados(FILE *fp, TipoChave tipo) {
    ValorChave chave;
    if (tipo == CHAVE_INT) {
        if (fread(&chave.i, sizeof(int), 1, fp) != 1) return NULL;
    } else if (tipo == CHAVE_DOUBLE) {
        if (fread(&chave.d, sizeof(double), 1, fp) != 1) return NULL;
    } else {
        int len = 0;
        if (fread(&len, sizeof(int), 1, fp) != 1) return NULL;
        chave.s = (char *)malloc((size_t)len + 1);
        if (chave.s == NULL) return NULL;
        if (fread(chave.s, sizeof(char), (size_t)len, fp) != (size_t)len) {
            free(chave.s);
            return NULL;
        }
        chave.s[len] = '\0';
    }

    REGISTRO_INDICE *reg = reg_criar(tipo, chave, -1);
    if (tipo == CHAVE_STRING) free(chave.s);
    if (reg == NULL) return NULL;

    int qtd = 0;
    if (fread(&qtd, sizeof(int), 1, fp) != 1) {
        reg_apagar(&reg);
        return NULL;
    }

    for (int i = 0; i < qtd; i++) {
        long off = 0;
        if (fread(&off, sizeof(long), 1, fp) != 1) {
            reg_apagar(&reg);
            return NULL;
        }
        reg_adicionar_offset(reg, off);
    }
    return reg;
}