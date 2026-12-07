#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "../include/chave.h"
#include "../include/binio.h"

//devolve o nome do tipo da chave em texto
const char *chave_tipo_nome(ChaveTipo t) {
    switch (t) {
        case CHAVE_INT:    return "int";
        case CHAVE_DOUBLE: return "double";
        case CHAVE_BOOL:   return "bool";
        case CHAVE_STRING: return "string";
    }
    return "?";
}

//copia o texto para buf sem os espacos das pontas, devolve false se nao couber
static bool aparar(const char *s, char *buf, size_t tam) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    if (n + 1 > tam) return false;
    memcpy(buf, s, n);
    buf[n] = '\0';
    return true;
}

//converte texto em numero decimal, devolve false se o texto nao for um numero valido
static bool parse_double(const char *t, double *out) {
    char buf[64];
    if (!aparar(t, buf, sizeof buf) || buf[0] == '\0') return false;
    //se nao tem ponto, troca virgula por ponto (arquivos que usam virgula como separador decimal)
    if (!strchr(buf, '.'))
        for (char *c = buf; *c; c++) if (*c == ',') *c = '.';
    char *fim;
    double d = strtod(buf, &fim);
    //sobrou texto depois do numero, ou o numero e infinito, entao e invalido
    if (*fim != '\0' || !isfinite(d)) return false;
    *out = d;
    return true;
}

//transforma um texto em chave do tipo pedido, devolve false se o texto nao serve para esse tipo
bool chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out) {
    if (!texto || !out) return false;
    out->tipo = tipo;
    switch (tipo) {
        case CHAVE_INT: {
            double d;
            //aceita so numeros inteiros dentro de um limite seguro, 2028.0 vale mas 2028.5 nao
            if (!parse_double(texto, &d) || d > 9e15 || d < -9e15 || d != (double)(long long)d) return false;
            out->v.i = (long long)d;
            return true;
        }
        case CHAVE_DOUBLE:
            return parse_double(texto, &out->v.d);
        case CHAVE_BOOL: {
            char buf[16];
            if (!aparar(texto, buf, sizeof buf)) return false;
            //true ou 1 viram 1, false ou 0 viram 0, qualquer outra coisa e invalida
            if (strcasecmp(buf, "true") == 0 || strcmp(buf, "1") == 0)  { out->v.i = 1; return true; }
            if (strcasecmp(buf, "false") == 0 || strcmp(buf, "0") == 0) { out->v.i = 0; return true; }
            return false;
        }
        case CHAVE_STRING: {
            //texto guarda uma copia propria, por isso precisa ser liberada depois
            size_t n = strlen(texto);
            out->v.s = malloc(n + 1);
            if (!out->v.s) return false;
            memcpy(out->v.s, texto, n + 1);
            return true;
        }
    }
    return false;
}

//compara duas chaves do mesmo tipo, devolve negativo se a e menor, 0 se iguais e positivo se a e maior
int chave_comparar(const CHAVE *a, const CHAVE *b) {
    switch (a->tipo) {
        case CHAVE_INT:
        case CHAVE_BOOL:   return (a->v.i > b->v.i) - (a->v.i < b->v.i);
        case CHAVE_DOUBLE: return (a->v.d > b->v.d) - (a->v.d < b->v.d);
        case CHAVE_STRING: return strcmp(a->v.s, b->v.s);
    }
    return 0;
}

//faz uma copia da chave, se for texto copia tambem os caracteres para nao dividir memoria com a original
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

//libera a memoria da chave, so o texto precisa disso
void chave_liberar(CHAVE *k) {
    if (k && k->tipo == CHAVE_STRING) {
        free(k->v.s);
        k->v.s = NULL;
    }
}

//grava a chave no arquivo de indice
bool chave_salvar(FILE *f, const CHAVE *k) {
    switch (k->tipo) {
        //inteiro e bool sao gravados do mesmo jeito, como numero de 8 bytes
        case CHAVE_INT:
        case CHAVE_BOOL:   return bin_w_u64(f, (uint64_t)k->v.i);
        case CHAVE_DOUBLE: return bin_w_dbl(f, k->v.d);
        case CHAVE_STRING: return bin_w_str(f, k->v.s);
    }
    return false;
}

//le a chave do arquivo de indice, o tipo vem de fora porque nao e gravado junto com cada chave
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