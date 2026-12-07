#include <stdlib.h>
#include <string.h>
#include "../include/binio.h"

// tamanho máximo aceito para um texto
#define MAX_STR (1u << 20)

//escrita

// grava 1 byte
bool bin_w_u8(FILE *f, unsigned v) {
    return fputc((int)(v & 0xFF), f) != EOF;
}

// grava um inteiro de 4 bytes
bool bin_w_u32(FILE *f, uint32_t v) {
    unsigned char b[4];
    for (int i = 0; i < 4; i++) b[i] = (unsigned char)(v >> (8 * i));
    return fwrite(b, 1, 4, f) == 4;
}

// grava um inteiro de 8 bytes
bool bin_w_u64(FILE *f, uint64_t v) {
    unsigned char b[8];
    for (int i = 0; i < 8; i++) b[i] = (unsigned char)(v >> (8 * i));
    return fwrite(b, 1, 8, f) == 8;
}

// grava um double
bool bin_w_dbl(FILE *f, double v) {
    uint64_t bits;
    memcpy(&bits, &v, sizeof bits);
    return bin_w_u64(f, bits);
}

// grava um texto: primeiro o tamanho (4 bytes) e depois os caracteres
bool bin_w_str(FILE *f, const char *s) {
    size_t n = s ? strlen(s) : 0;
    if (n > MAX_STR) return false;
    if (!bin_w_u32(f, (uint32_t)n)) return false;
    return n == 0 || fwrite(s, 1, n, f) == n;
}

//leitura

// lê 1 byte
bool bin_r_u8(FILE *f, unsigned *v) {
    int c = fgetc(f);
    if (c == EOF) return false;
    *v = (unsigned)c;
    return true;
}

// lê um inteiro de 4 bytes
bool bin_r_u32(FILE *f, uint32_t *v) {
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return false;
    *v = 0;
    for (int i = 0; i < 4; i++) *v |= (uint32_t)b[i] << (8 * i);
    return true;
}

// lê um inteiro de 8 bytes
bool bin_r_u64(FILE *f, uint64_t *v) {
    unsigned char b[8];
    if (fread(b, 1, 8, f) != 8) return false;
    *v = 0;
    for (int i = 0; i < 8; i++) *v |= (uint64_t)b[i] << (8 * i);
    return true;
}

// lê um double
bool bin_r_dbl(FILE *f, double *v) {
    uint64_t bits;
    if (!bin_r_u64(f, &bits)) return false;
    memcpy(v, &bits, sizeof *v);
    return true;
}

//lê um texto lê o tamanho, reserva memória e lê os caracteres
bool bin_r_str(FILE *f, char **s) {
    uint32_t n;
    if (!bin_r_u32(f, &n) || n > MAX_STR) return false;
    char *p = malloc((size_t)n + 1);
    if (!p) return false;
    if (n > 0 && fread(p, 1, n, f) != n) { free(p); return false; }
    p[n] = '\0';
    *s = p;
    return true;
}