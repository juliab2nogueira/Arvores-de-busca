#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../include/indice.h"
#include "../include/binio.h"
#include "../include/utf8.h"
#include "../include/tempo.h"

/* Formato do arquivo de índice (binário, inteiros little-endian):
     magia "SCC202IX" (8 bytes) | versão u32
     tipo da árvore u8 | tipo da chave u8
     coluna (str) | reader (str) | arquivo de dados (str)
     tamanho do arquivo de dados u64 | hash de amostra u64
     registros lidos u64 | registros indexados u64 | número de nós u64
     nós em pré-ordem; cada nó: chave | nº de offsets u64 + offsets u64... |
         [AVL: altura u32] [rubro-negra: cor u8] | flags u8 (bit0 = tem filho esq, bit1 = tem filho dir)
   A topologia, as alturas (AVL) e as cores (rubro-negra) são gravadas, então o carregamento
   restaura exatamente a mesma árvore, sem reinserir. Nenhum ponteiro é gravado. */
#define MAGIA "SCC202IX"
#define VERSAO 1u
#define AMOSTRA (64 * 1024)

bool indice_chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out) {
    if (tipo != CHAVE_STRING) return chave_de_texto(tipo, texto, out);
    char buf[512], limpo[512];
    utf8_normalizar(texto, buf, sizeof buf);          /* cp1252 -> UTF-8 */
    const char *ini = buf;
    while (*ini == ' ' || *ini == '\t' || *ini == '\r' || *ini == '\n') ini++;
    size_t n = strlen(ini);
    while (n > 0 && (ini[n - 1] == ' ' || ini[n - 1] == '\t' || ini[n - 1] == '\r' || ini[n - 1] == '\n')) n--;
    memcpy(limpo, ini, n);
    limpo[n] = '\0';
    return chave_de_texto(CHAVE_STRING, limpo, out);
}

/* ---------------- construção ---------------- */

typedef struct {
    ARVORE *arv;
    int coluna;
    ChaveTipo tipo_chave;
    CONSTR_STATS *st;
    bool erro;
} CTX_CONSTR;

static bool visita_registro(off_t offset, char *const *valores, int ncols, void *arg) {
    CTX_CONSTR *c = arg;
    c->st->registros_entrada++;
    if (c->coluna >= ncols) return true;

    CHAVE k;
    if (!indice_chave_de_texto(c->tipo_chave, valores[c->coluna], &k))
        return true;                                       /* valor ausente/inválido: registro não indexado */

    double t0 = agora_ms();
    int r = arvore_inserir(c->arv, &k, offset);
    c->st->insert_ms += agora_ms() - t0;
    chave_liberar(&k);
    if (r != 0) {
        fprintf(stderr, "Memoria insuficiente ao inserir no indice\n");
        c->erro = true;
        return false;
    }
    c->st->registros_indexados++;
    return true;
}

ARVORE *indice_construir(const DATASET *ds, const char *dados, int coluna, ArvTipo tipo,
                         long limite, CONSTR_STATS *st) {
    ARVORE *arv = arvore_criar(tipo);
    if (!arv) return NULL;
    st->registros_entrada = 0;
    st->registros_indexados = 0;
    st->insert_ms = 0.0;
    CTX_CONSTR c = { arv, coluna, ds->tipos[coluna], st, false };
    if (!ds->varrer(dados, limite, visita_registro, &c) || c.erro) {
        arvore_apagar(&arv);
        return NULL;
    }
    return arv;
}

/* ---------------- identificação do arquivo de dados ---------------- */

static uint64_t fnv1a(uint64_t h, const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

bool indice_id_arquivo(const char *dados, uint64_t *tam, uint64_t *hash) {
    FILE *f = fopen(dados, "rb");
    if (!f) return false;
    if (fseeko(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    off_t fim = ftello(f);
    if (fim < 0) { fclose(f); return false; }

    unsigned char buf[AMOSTRA];
    uint64_t h = 1469598103934665603ull;
    size_t n = (size_t)(fim < AMOSTRA ? fim : AMOSTRA);
    rewind(f);
    size_t lidos = fread(buf, 1, n, f);
    h = fnv1a(h, buf, lidos);
    if (fim > AMOSTRA) {
        if (fseeko(f, fim - AMOSTRA, SEEK_SET) != 0) { fclose(f); return false; }
        lidos = fread(buf, 1, AMOSTRA, f);
        h = fnv1a(h, buf, lidos);
    }
    fclose(f);
    *tam = (uint64_t)fim;
    *hash = h;
    return true;
}

/* ---------------- persistência ---------------- */

void criar_diretorios_do_caminho(const char *caminho) {
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", caminho);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0777);                              /* ignora erro (já existe) */
            *p = '/';
        }
    }
}

bool indice_salvar(const char *caminho, const INDICE_META *m, const ARVORE *arv) {
    criar_diretorios_do_caminho(caminho);
    FILE *f = fopen(caminho, "wb");
    if (!f) {
        perror("Erro ao criar arquivo de indice");
        return false;
    }
    bool ok = fwrite(MAGIA, 1, 8, f) == 8
        && bin_w_u32(f, VERSAO)
        && bin_w_u8(f, (unsigned)m->tipo) && bin_w_u8(f, (unsigned)m->tipo_chave)
        && bin_w_str(f, m->coluna) && bin_w_str(f, m->reader) && bin_w_str(f, m->arquivo_dados)
        && bin_w_u64(f, m->tam_dados) && bin_w_u64(f, m->hash_dados)
        && bin_w_u64(f, m->registros_entrada) && bin_w_u64(f, m->registros_indexados)
        && bin_w_u64(f, (uint64_t)arvore_num_chaves(arv))
        && arvore_salvar(arv, f);
    if (fclose(f) != 0) ok = false;
    if (!ok) fprintf(stderr, "Erro ao gravar o indice '%s'\n", caminho);
    return ok;
}

static void copiar(char *dst, size_t tam, const char *src) {
    snprintf(dst, tam, "%s", src);
}

INDICE *indice_carregar(const char *caminho) {
    FILE *f = fopen(caminho, "rb");
    if (!f) {
        fprintf(stderr, "Nao foi possivel abrir o indice '%s'\n", caminho);
        return NULL;
    }
    INDICE *ind = calloc(1, sizeof *ind);
    char magia[8];
    uint32_t versao;
    unsigned tipo, tchave;
    char *coluna = NULL, *reader = NULL, *arq = NULL;
    uint64_t n_nos = 0;
    bool ok = ind != NULL;

    ok = ok && fread(magia, 1, 8, f) == 8 && memcmp(magia, MAGIA, 8) == 0
        && bin_r_u32(f, &versao) && versao == VERSAO
        && bin_r_u8(f, &tipo) && tipo <= ARV_RUBRO_NEGRA
        && bin_r_u8(f, &tchave) && tchave <= CHAVE_STRING
        && bin_r_str(f, &coluna) && bin_r_str(f, &reader) && bin_r_str(f, &arq)
        && bin_r_u64(f, &ind->meta.tam_dados) && bin_r_u64(f, &ind->meta.hash_dados)
        && bin_r_u64(f, &ind->meta.registros_entrada) && bin_r_u64(f, &ind->meta.registros_indexados)
        && bin_r_u64(f, &n_nos);
    if (ok) {
        ind->meta.tipo = (ArvTipo)tipo;
        ind->meta.tipo_chave = (ChaveTipo)tchave;
        copiar(ind->meta.coluna, sizeof ind->meta.coluna, coluna);
        copiar(ind->meta.reader, sizeof ind->meta.reader, reader);
        copiar(ind->meta.arquivo_dados, sizeof ind->meta.arquivo_dados, arq);
        ind->arv = arvore_carregar(ind->meta.tipo, ind->meta.tipo_chave, f, n_nos);
        ok = ind->arv != NULL;
    }
    free(coluna);
    free(reader);
    free(arq);
    fclose(f);
    if (!ok) {
        fprintf(stderr, "Arquivo de indice invalido ou corrompido: '%s'\n", caminho);
        indice_apagar(&ind);
    }
    return ind;
}

void indice_apagar(INDICE **ind) {
    if (!ind || !*ind) return;
    arvore_apagar(&(*ind)->arv);
    free(*ind);
    *ind = NULL;
}

bool indice_validar(const INDICE *ind, const DATASET *ds, const char *dados) {
    if (strcmp(ind->meta.reader, ds->nome) != 0) {
        fprintf(stderr, "Indice da coluna '%s' foi criado para o reader '%s', nao '%s'\n",
                ind->meta.coluna, ind->meta.reader, ds->nome);
        return false;
    }
    int col = dataset_coluna(ds, ind->meta.coluna);
    if (col < 0 || ds->tipos[col] != ind->meta.tipo_chave) {
        fprintf(stderr, "Indice incompativel com a coluna '%s' do reader '%s'\n", ind->meta.coluna, ds->nome);
        return false;
    }
    uint64_t tam, hash;
    if (!indice_id_arquivo(dados, &tam, &hash)) {
        fprintf(stderr, "Nao foi possivel ler o arquivo de dados '%s'\n", dados);
        return false;
    }
    if (tam != ind->meta.tam_dados || hash != ind->meta.hash_dados) {
        fprintf(stderr, "Indice da coluna '%s' nao corresponde ao arquivo '%s' (arquivo alterado?): reconstrua o indice\n",
                ind->meta.coluna, dados);
        return false;
    }
    return true;
}
