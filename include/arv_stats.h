#ifndef ARV_STATS_H
#define ARV_STATS_H

/* Contadores de operações das árvores (comuns às três implementações). */
typedef struct {
    long comp_insercao;   /* comparações de chave durante inserções */
    long comp_busca;      /* comparações de chave durante buscas */
    long rotacoes;        /* rotações elementares (rotação dupla = 2) */
    long recolors;        /* mudanças efetivas de cor (rubro-negra) */
} ARV_STATS;

#endif
