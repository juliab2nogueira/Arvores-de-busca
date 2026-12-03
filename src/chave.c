#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "../include/chave.h"
#include "../include/binio.h"

const char *chave_tipo_nome(ChaveTipo t) {
    switch (t) {
        case CHAVE_INT:    return "int";
        case CHAVE_DOUBLE: return "double";
        case CHAVE_BOOL:   return "bool";
        case CHAVE_STRING: return "string";
    }
    return "?";
}

/* Copia o texto sem espaços nas pontas para buf; false se não couber. */
static bool aparar(const char *s, char *buf, size_t tam) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    if (n + 1 > tam) return false;
    memcpy(buf, s, n);
    buf[n] = '\0';
    return true;
}

static bool parse_double(const char *t, double *out) {
    char buf[64];
    if (!aparar(t, buf, sizeof buf) || buf[0] == '\0') return false;
    if (!strchr(buf, '.'))                       /* vírgula decimal (CSV com ';') */
        for (char *c = buf; *c; c++) if (*c == ',') *c = '.';
    char *fim;
    double d = strtod(buf, &fim);
    if (*fim != '\0' || !isfinite(d)) return false;
    *out = d;
    return true;
}

bool chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out) {
    if (!texto || !out) return false;
    out->tipo = tipo;
    switch (tipo) {
        case CHAVE_INT: {
            double d;
            if (!parse_double(texto, &d) || d > 9e15 || d < -9e15 || d != (double)(long long)d) return false;
            out->v.i = (long long)d;
            return true;
        }
        case CHAVE_DOUBLE:
            return parse_double(texto, &out->v.d);
        case CHAVE_BOOL: {
            char buf[16];
            if (!aparar(texto, buf, sizeof buf)) return false;
            if (strcasecmp(buf, "true") == 0 || strcmp(buf, "1") == 0)  { out->v.i = 1; return true; }
            if (strcasecmp(buf, "false") == 0 || strcmp(buf, "0") == 0) { out->v.i = 0; return true; }
            return false;
        }
        case CHAVE_STRING: {
            size_t n = strlen(texto);
            out->v.s = malloc(n + 1);
            if (!out->v.s) return false;
            memcpy(out->v.s, texto, n + 1);
            return true;
        }
    }
    return false;
}

int chave_comparar(const CHAVE *a, const CHAVE *b) {
    switch (a->tipo) {
        case CHAVE_INT:
        case CHAVE_BOOL:   return (a->v.i > b->v.i) - (a->v.i < b->v.i);
        case CHAVE_DOUBLE: return (a->v.d > b->v.d) - (a->v.d < b->v.d);
        case CHAVE_STRING: return strcmp(a->v.s, b->v.s);
    }
    return 0;
}

bool chave_copiar(CHAVE *dst, const CHAVE *src) {
    *dst = *src;
    if (src->tipo == CHAVE_STRING) {
        size_t n = strlen(src->v.s);
        dst->v.s = malloc(n + 1);
        if (!dst->v.s) return false;
        memcpy(dst->v.s, src->v.s, n + 1);
    }
    return true;
}

void chave_liberar(CHAVE *k) {
    if (k && k->tipo == CHAVE_STRING) {
        free(k->v.s);
        k->v.s = NULL;
    }
}

bool chave_salvar(FILE *f, const CHAVE *k) {
    switch (k->tipo) {
        case CHAVE_INT:
        case CHAVE_BOOL:   return bin_w_u64(f, (uint64_t)k->v.i);
        case CHAVE_DOUBLE: return bin_w_dbl(f, k->v.d);
        case CHAVE_STRING: return bin_w_str(f, k->v.s);
    }
    return false;
}

bool chave_carregar(FILE *f, ChaveTipo tipo, CHAVE *k) {
    k->tipo = tipo;
    switch (tipo) {
        case CHAVE_INT:
        case CHAVE_BOOL: {
            uint64_t u;
            if (!bin_r_u64(f, &u)) return false;
            k->v.i = (long long)u;
            return true;
        }
        case CHAVE_DOUBLE: return bin_r_dbl(f, &k->v.d);
        case CHAVE_STRING: return bin_r_str(f, &k->v.s);
    }
    return false;
}
