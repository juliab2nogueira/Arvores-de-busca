#include <stdbool.h>
#include <stdio.h>
#include "../include/utf8.h"

//verifica se o texto ja esta bem formado em utf8
static bool utf8_valido(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        int extra;
        if (*p < 0x80) extra = 0;
        else if ((*p & 0xE0) == 0xC0 && *p >= 0xC2) extra = 1;
        else if ((*p & 0xF0) == 0xE0) extra = 2;
        else if ((*p & 0xF8) == 0xF0) extra = 3;
        else return false;
        p++;
        for (int i = 0; i < extra; i++, p++)
            if ((*p & 0xC0) != 0x80) return false;
    }
    return true;
}

//converte texto para utf8 mantendo compatibilidade com cp1252
void utf8_normalizar(const char *src, char *dest, size_t tam) {
    //tabela de caracteres especiais de cp1252
    static const unsigned short cp[32] = {
        0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
        0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F,
        0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178
    };
    if (!dest || tam == 0) return;
    dest[0] = '\0';
    if (!src) return;
    //copia direto se ja for utf8 valido
    if (utf8_valido(src)) {
        snprintf(dest, tam, "%s", src);
        return;
    }
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 4 < tam; i++) {
        unsigned char c = (unsigned char)src[i];
        unsigned v = c < 0x80 ? c : (c < 0xA0 ? cp[c - 0x80] : c);
        //monta a sequencia de bytes no destino
        if (v < 0x80) {
            dest[j++] = (char)v;
        } else if (v < 0x800) {
            dest[j++] = (char)(0xC0 | (v >> 6));
            dest[j++] = (char)(0x80 | (v & 0x3F));
        } else {
            dest[j++] = (char)(0xE0 | (v >> 12));
            dest[j++] = (char)(0x80 | ((v >> 6) & 0x3F));
            dest[j++] = (char)(0x80 | (v & 0x3F));
        }
    }
    dest[j] = '\0';
}