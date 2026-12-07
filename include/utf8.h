#ifndef UTF8_H
#define UTF8_H

#include <stddef.h>

//copiaia o texto src para dest se src estiver em cp1252 (Windows), converte para UTF-8
// se src já for UTF-8 válido, a cópia sai igual; tam é o tamanho de dest
void utf8_normalizar(const char *src, char *dest, size_t tam);

#endif
