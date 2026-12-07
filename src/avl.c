#include <stdlib.h>
#include "../include/avl.h"
#include "../include/binio.h"

// limite de profundidade ao carregar do arquivo (protege contra arquivo corrompido)
#define PROF_MAX 128

// nó da árvore: uma chave, a lista de offsets dessa chave, a altura do nó e os dois filhos
typedef struct no {
    CHAVE chave;
    OFFSETS offs;
    int altura;// altura guardada no nó folha = 1, vazio (NULL) = 0
    struct no *esq, *dir;
} NO;

//estrutura da AVL: raiz, quantidade de chaves distintas, aviso de erro e contadores
struct avl {
    NO *raiz;
    long n_chaves;
    bool erro;// vira true se faltar memória durante uma inserção
    ARV_STATS st;
};

//altura de um nó (0 se não existir)
static int alt(const NO *n) { return n ? n->altura : 0; }
//maior entre dois números
static int maxi(int a, int b) { return a > b ? a : b; }
//recalcula a altura do nó a partir da altura dos filhos
static void atualizar(NO *n) { n->altura = 1 + maxi(alt(n->esq), alt(n->dir)); }
//diferença de altura entre o lado esquerdo e o direito (precisa ficar entre -1 e 1)
static int fator(const NO *n) { return n ? alt(n->esq) - alt(n->dir) : 0; }

//libera um único nó, a chave, a lista de offsets e o próprio nó
static void no_liberar(NO *n) {
    chave_liberar(&n->chave);
    offsets_liberar(&n->offs);
    free(n);
}

//libera o nó e tudo que está abaixo dele (a função chama a si mesma para cada filho)
static void liberar_rec(NO *n) {
    if (!n) return;
    liberar_rec(n->esq);
    liberar_rec(n->dir);
    no_liberar(n);
}

//cria um nó com uma cópia da chave e o primeiro offset
static NO *no_criar(const CHAVE *k, off_t off) {
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    if (!chave_copiar(&n->chave, k)) { free(n); return NULL; }
    offsets_iniciar(&n->offs);
    if (!offsets_adicionar(&n->offs, off)) { no_liberar(n); return NULL; }
    n->altura = 1;
    return n;
}

//cria uma AVL vazia
AVL *avl_criar(void) { return calloc(1, sizeof(AVL)); }

//libera todos os nós e depois a própria árvore
void avl_apagar(AVL **a) {
    if (!a || !*a) return;
    liberar_rec((*a)->raiz);
    free(*a);
    *a = NULL;
}

// rotação para a direita
static NO *rot_dir(AVL *a, NO *y) {
    NO *x = y->esq;
    y->esq = x->dir;
    x->dir = y;
    atualizar(y);
    atualizar(x);
    a->st.rotacoes++;
    return x;
}

// rotação para a esquerda
static NO *rot_esq(AVL *a, NO *x) {
    NO *y = x->dir;
    x->dir = y->esq;
    y->esq = x;
    atualizar(x);
    atualizar(y);
    a->st.rotacoes++;
    return y;
}

// confere se o no não ficou balanceado e arruma com rotações
static NO *balancear(AVL *a, NO *n) {
    atualizar(n);
    int fb = fator(n);
    // lado esquerdo muito alto
    if (fb > 1) {
        // se o peso está no filho de dentro, primeiro gira o filho (são 2 rotações no total)
        if (fator(n->esq) < 0) n->esq = rot_esq(a, n->esq);
        return rot_dir(a, n);
    }
    // lado direito muito alto
    if (fb < -1) {
        // mesmo caso espelhado
        if (fator(n->dir) > 0) n->dir = rot_dir(a, n->dir);
        return rot_esq(a, n);
    }
    return n;
}

// desce procurando o lugar da chave, insere e arruma o fb na volta devolve a nova raiz deste pedaço
static NO *inserir_rec(AVL *a, NO *n, const CHAVE *k, off_t off) {
    // achou o lugar vazio cria o nó novo aqui
    if (!n) {
        NO *novo = no_criar(k, off);
        if (!novo) a->erro = true; else a->n_chaves++;
        return novo;
    }
    int c = chave_comparar(k, &n->chave);
    a->st.comp_insercao++;
    // chave repetida só acrescenta o offset, a árvore não muda
    if (c == 0) {
        if (!offsets_adicionar(&n->offs, off)) a->erro = true;
        return n;
    }
    if (c < 0) n->esq = inserir_rec(a, n->esq, k, off);
    else       n->dir = inserir_rec(a, n->dir, k, off);
    // na volta da chamada confere e arruma o fb deste nó
    return balancear(a, n);
}

// insere chave+offset 
int avl_inserir(AVL *a, const CHAVE *k, off_t offset) {
    a->erro = false;
    a->raiz = inserir_rec(a, a->raiz, k, offset);
    return a->erro ? -1 : 0;
}

// busca a chave descendo pela árvore 
const OFFSETS *avl_buscar(AVL *a, const CHAVE *k) {
    NO *n = a->raiz;
    while (n) {
        int c = chave_comparar(k, &n->chave);
        a->st.comp_busca++;
        if (c == 0) return &n->offs;
        n = (c < 0) ? n->esq : n->dir;
    }
    return NULL;
}

// quantidade de chaves distintas
long avl_num_chaves(const AVL *a) { return a->n_chaves; }
// altura da árvore para 
int avl_altura(const AVL *a) { return alt(a->raiz) - 1; }
// devolve uma cópia dos contadores (comparações e rotações)
ARV_STATS avl_stats(const AVL *a) { return a->st; }

// pré-ordem; chave, offsets, altura, flags (bit0 = esq, bit1 = dir)

// grava o nó (chave, offsets, altura e 1 byte dizendo quais filhos existem) e depois os filhos
static bool salvar_rec(const NO *n, FILE *f) {
    if (!n) return true;
    if (!chave_salvar(f, &n->chave) || !offsets_salvar(f, &n->offs)
        || !bin_w_u32(f, (uint32_t)n->altura)
        || !bin_w_u8(f, (n->esq ? 1u : 0u) | (n->dir ? 2u : 0u)))
        return false;
    return salvar_rec(n->esq, f) && salvar_rec(n->dir, f);
}

// grava a árvore inteira no arquivo; devolve false se alguma escrita falhar
bool avl_salvar(const AVL *a, FILE *f) { return salvar_rec(a->raiz, f); }

// lê um nó e seus filhos do arquivo 
//restam = quantos nós ainda podem ser lidos
// prof = profundidade atual
static NO *carregar_rec(FILE *f, ChaveTipo tipo, uint64_t *restam, int prof, long *cont) {
    // profundidade grande demais ou nós demais = arquivo inválido
    if (prof > PROF_MAX || *restam == 0) return NULL;
    (*restam)--;
    NO *n = calloc(1, sizeof *n);
    if (!n) return NULL;
    uint32_t h;
    unsigned fl;
    // lê chave, offsets, altura e flags, as flags só podem valer de 0 a 3
    if (!chave_carregar(f, tipo, &n->chave) || !offsets_carregar(f, &n->offs)
        || !bin_r_u32(f, &h) || !bin_r_u8(f, &fl) || fl > 3) {
        chave_liberar(&n->chave);
        offsets_liberar(&n->offs);
        free(n);
        return NULL;
    }
    n->altura = (int)h;
    (*cont)++;
    // as flags dizem se existe filho esquerdo e/ou direito para ler em seguida
    if (fl & 1) { n->esq = carregar_rec(f, tipo, restam, prof + 1, cont); if (!n->esq) goto erro; }
    if (fl & 2) { n->dir = carregar_rec(f, tipo, restam, prof + 1, cont); if (!n->dir) goto erro; }
    // confere se a altura gravada e o equilíbrio fazem sentido
    if (n->altura != 1 + maxi(alt(n->esq), alt(n->dir)) || abs(fator(n)) > 1) goto erro;
    return n;
erro:
    // algo deu errado --> libera este nó e o que já foi lido abaixo dele
    liberar_rec(n);
    return NULL;
}

// reconstrói a árvore a partir do arquivo com n_nos nós; devolve NULL se o arquivo estiver inconsistente
AVL *avl_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos) {
    AVL *a = avl_criar();
    if (!a) return NULL;
    if (n_nos == 0) return a;
    uint64_t restam = n_nos;
    a->raiz = carregar_rec(f, tipo, &restam, 0, &a->n_chaves);
    // falhou, ou sobraram nós sem ler: o arquivo não bate com o que foi declarado
    if (!a->raiz || restam != 0) { avl_apagar(&a); return NULL; }
    return a;
}