#ifndef UTF8_H
#define UTF8_H

#include <stddef.h>

/* Copia src em dest convertendo cp1252 -> UTF-8 quando src não for UTF-8 válido */
void utf8_normalizar(const char *src, char *dest, size_t tam);

#endif
