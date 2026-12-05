#ifndef ARV_STATS_H
#define ARV_STATS_H

//Contadores de operações das árvores (três implementações).
typedef struct {
    long comp_insercao;//comparação da chave durante inserção
    long comp_busca;//comparação durante busca
    long rotacoes;//para rotação
    long recolors;//mudança de cor (para árvore rubro-negra)
} ARV_STATS;

#endif
