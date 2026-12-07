#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include "../include/busca.h"
#include "../include/indice.h"
#include "../include/tempo.h"

//tamanho maximo de um registro lido do arquivo de dados
#define TAM_REG 16384
//tamanho maximo de uma linha do arquivo de consultas
#define TAM_LINHA_CONSULTA 2048

//uma consulta ja lida do arquivo
typedef struct {
    //indice da coluna usada nessa consulta
    INDICE *ind;
    //chave ja convertida para o tipo da coluna
    CHAVE chave;
    //false se o texto nao serve para o tipo da coluna
    bool chave_valida;
    //true se a chave foi criada e precisa ser liberada depois
    bool tem_chave;
} CONSULTA;

//compara dois offsets, usada pelo qsort
static int cmp_off(const void *a, const void *b) {
    off_t x = *(const off_t *)a, y = *(const off_t *)b;
    return (x > y) - (x < y);
}

//le o arquivo de consultas, cada linha tem a forma KEY|coluna|valor, linhas vazias ou iniciadas por # sao ignoradas
static bool ler_consultas(const char *caminho, INDICE **inds, int n_inds, CONSULTA **out, long *n_out) {
    FILE *f = fopen(caminho, "r");
    if (!f) {
        fprintf(stderr, "Nao foi possivel abrir o arquivo de consultas '%s'\n", caminho);
        return false;
    }
    CONSULTA *v = NULL;
    long n = 0, cap = 0;
    char linha[TAM_LINHA_CONSULTA];
    bool ok = true;

    while (ok && fgets(linha, sizeof linha, f)) {
        //tira o fim de linha e os espacos do comeco
        linha[strcspn(linha, "\r\n")] = '\0';
        char *p = linha;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '#') continue;

        //acha as duas barras que separam KEY, coluna e valor
        char *sep1 = strchr(p, '|');
        char *sep2 = sep1 ? strchr(sep1 + 1, '|') : NULL;
        if (!sep1 || !sep2 || strncmp(p, "KEY", (size_t)(sep1 - p)) != 0 || sep1 - p != 3) {
            fprintf(stderr, "Linha de consulta invalida (esperado KEY|coluna|valor): %s\n", p);
            ok = false;
            break;
        }
        //corta a linha em tres partes, colocando fim de texto no lugar das barras
        *sep1 = '\0';
        *sep2 = '\0';
        const char *coluna = sep1 + 1;
        const char *valor = sep2 + 1;

        //procura entre os indices fornecidos o que e da coluna pedida
        INDICE *ind = NULL;
        for (int i = 0; i < n_inds; i++)
            if (strcmp(inds[i]->meta.coluna, coluna) == 0) { ind = inds[i]; break; }
        if (!ind) {
            fprintf(stderr, "A consulta usa a coluna '%s', mas nenhum indice dela foi fornecido\n", coluna);
            ok = false;
            break;
        }

        //aumenta o vetor de consultas quando ele enche
        if (n == cap) {
            long nc = cap ? cap * 2 : 64;
            CONSULTA *t = realloc(v, (size_t)nc * sizeof *t);
            if (!t) { ok = false; break; }
            v = t;
            cap = nc;
        }
        //guarda a consulta e converte o valor de texto para a chave do tipo da coluna
        CONSULTA *c = &v[n++];
        c->ind = ind;
        c->tem_chave = false;
        c->chave_valida = indice_chave_de_texto(ind->meta.tipo_chave, valor, &c->chave);
        c->tem_chave = c->chave_valida;
    }
    fclose(f);
    //se deu erro, libera as chaves que ja tinham sido criadas
    if (!ok) {
        for (long i = 0; i < n; i++) if (v[i].tem_chave) chave_liberar(&v[i].chave);
        free(v);
        return false;
    }
    *out = v;
    *n_out = n;
    return true;
}

//executa a busca simples ou complexa e grava os registros encontrados no arquivo de saida
bool busca_executar(const DATASET *ds, const char *dados, char *const *indices, int n_indices,
                    const char *consultas, const char *saida, BUSCA_STATS *st) {
    memset(st, 0, sizeof *st);
    double t_ini = agora_ms(), t0;
    bool ok = false;

    INDICE **inds = calloc((size_t)n_indices, sizeof *inds);
    CONSULTA *q = NULL;
    long nq = 0;
    const OFFSETS **achados = NULL;
    off_t *offs = NULL;
    size_t n_offs = 0, n_unicos = 0;
    FILE *fd = NULL, *fo = NULL;
    if (!inds) return false;
    st->index_count = n_indices;

    //carrega so os indices na memoria
    t0 = agora_ms();
    for (int i = 0; i < n_indices; i++) {
        inds[i] = indice_carregar(indices[i]);
        //confere se o indice ainda combina com o arquivo de dados
        if (!inds[i] || !indice_validar(inds[i], ds, dados)) goto fim;
        //nao aceita dois indices da mesma coluna
        for (int j = 0; j < i; j++)
            if (strcmp(inds[j]->meta.coluna, inds[i]->meta.coluna) == 0) {
                fprintf(stderr, "Dois indices sobre a mesma coluna ('%s'); a busca complexa exige colunas distintas\n",
                        inds[i]->meta.coluna);
                goto fim;
            }
    }
    st->load_index_ms = agora_ms() - t0;

    //le as consultas do arquivo
    if (!ler_consultas(consultas, inds, n_indices, &q, &nq)) goto fim;
    st->query_keys = nq;
    achados = calloc((size_t)(nq ? nq : 1), sizeof *achados);
    if (!achados) goto fim;

    //procura cada chave na arvore, so isso entra no tempo de busca
    t0 = agora_ms();
    for (long i = 0; i < nq; i++)
        achados[i] = q[i].chave_valida ? arvore_buscar(q[i].ind->arv, &q[i].chave) : NULL;
    st->search_ms = agora_ms() - t0;

    //soma as comparacoes feitas em todos os indices
    for (int i = 0; i < n_indices; i++)
        st->search_comparisons += arvore_stats(inds[i]->arv).comp_busca;

    //junta os offsets de todas as consultas e tira os repetidos
    //quem decide se e repetido e a posicao no arquivo, nao a chave nem o texto
    t0 = agora_ms();
    for (long i = 0; i < nq; i++)
        if (achados[i]) n_offs += achados[i]->n;
    st->matched_offsets = (long)n_offs;
    offs = malloc((n_offs ? n_offs : 1) * sizeof *offs);
    if (!offs) goto fim;
    size_t k = 0;
    for (long i = 0; i < nq; i++)
        if (achados[i])
            for (size_t j = 0; j < achados[i]->n; j++) offs[k++] = achados[i]->v[j];
    //ordena os offsets, assim a saida fica igual nas tres arvores
    qsort(offs, n_offs, sizeof *offs, cmp_off);
    //com a lista ordenada os repetidos ficam lado a lado e e so pular
    for (size_t i = 0; i < n_offs; i++)
        if (n_unicos == 0 || offs[i] != offs[n_unicos - 1]) offs[n_unicos++] = offs[i];
    st->dedup_ms = agora_ms() - t0;

    //le cada registro direto pelo offset e escreve na saida
    char cab[TAM_REG];
    char *buf = malloc(TAM_REG);
    if (!buf) goto fim;

    //abre o arquivo de dados e le o cabecalho
    t0 = agora_ms();
    fd = fopen(dados, "rb");
    bool cab_ok = fd && dataset_ler_cabecalho(dados, cab, sizeof cab);
    st->fetch_ms += agora_ms() - t0;
    if (!cab_ok) {
        fprintf(stderr, "Nao foi possivel ler o cabecalho de '%s'\n", dados);
        free(buf);
        goto fim;
    }

    //cria as pastas e o arquivo de saida e ja escreve o cabecalho
    t0 = agora_ms();
    criar_diretorios_do_caminho(saida);
    fo = fopen(saida, "wb");
    if (fo) fprintf(fo, "%s\n", cab);
    st->write_ms += agora_ms() - t0;
    if (!fo) {
        perror("Erro ao abrir --output");
        free(buf);
        goto fim;
    }

    //para cada offset unico le o registro e escreve na saida, medindo leitura e escrita separados
    bool leitura_ok = true;
    for (size_t i = 0; i < n_unicos; i++) {
        t0 = agora_ms();
        bool r = ds->ler_registro(fd, offs[i], buf, TAM_REG);
        double t1 = agora_ms();
        st->fetch_ms += t1 - t0;
        if (!r) {
            fprintf(stderr, "Falha ao ler o registro no offset %lld: indice desatualizado?\n", (long long)offs[i]);
            leitura_ok = false;
            break;
        }
        fputs(buf, fo);
        fputc('\n', fo);
        st->write_ms += agora_ms() - t1;
        st->output_records++;
    }
    free(buf);

    //fecha o arquivo de saida, o tempo de fechar conta como escrita
    t0 = agora_ms();
    if (fclose(fo) != 0) leitura_ok = false;
    fo = NULL;
    st->write_ms += agora_ms() - t0;
    if (!leitura_ok) goto fim;

    st->total_ms = agora_ms() - t_ini;
    ok = true;

//ponto de saida unico, libera tudo que foi alocado tanto em caso de sucesso quanto de erro
fim:
    if (fo) fclose(fo);
    if (fd) fclose(fd);
    free(offs);
    free(achados);
    if (q) {
        for (long i = 0; i < nq; i++) if (q[i].tem_chave) chave_liberar(&q[i].chave);
        free(q);
    }
    for (int i = 0; i < n_indices; i++) indice_apagar(&inds[i]);
    free(inds);
    return ok;
}