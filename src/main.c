#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/arvore.h"
#include "../include/busca.h"
#include "../include/dataset.h"
#include "../include/indice.h"
#include "../include/tempo.h"

#define MAX_INDICES 64

static int erro(const char *msg) {
    if (msg) fprintf(stderr, "%s\n", msg);
    printf("STATUS=ERROR\n");
    return 1;
}

static const char *base_do_caminho(const char *p) {
    const char *s = strrchr(p, '/');
    return s ? s + 1 : p;
}

/* ---- modo index: constrói a árvore lendo um registro por vez e salva o índice ---- */
static int modo_index(const char *reader, const char *input, const char *tree, const char *key,
                      const char *index, long limit) {
    const DATASET *ds = dataset_obter(reader);
    ArvTipo tipo;
    if (!ds) return erro("Leitor invalido (use nasa ou chamados)");
    if (!arvore_tipo_de_nome(tree, &tipo)) return erro("Arvore invalida (use abb, avl ou rubro_negra)");
    int col = dataset_coluna(ds, key);
    if (col < 0) return erro("Coluna invalida para o reader escolhido");

    INDICE_META meta;
    memset(&meta, 0, sizeof meta);
    if (!indice_id_arquivo(input, &meta.tam_dados, &meta.hash_dados)) return erro("Nao foi possivel ler o arquivo de dados");

    CONSTR_STATS cs;
    double t0 = agora_ms();
    ARVORE *arv = indice_construir(ds, input, col, tipo, limit, &cs);
    double build_ms = agora_ms() - t0;
    if (!arv) return erro("Falha na construcao do indice");

    meta.tipo = tipo;
    meta.tipo_chave = ds->tipos[col];
    snprintf(meta.coluna, sizeof meta.coluna, "%s", key);
    snprintf(meta.reader, sizeof meta.reader, "%s", reader);
    snprintf(meta.arquivo_dados, sizeof meta.arquivo_dados, "%s", base_do_caminho(input));
    meta.registros_entrada = cs.registros_entrada;
    meta.registros_indexados = cs.registros_indexados;

    t0 = agora_ms();
    bool salvo = indice_salvar(index, &meta, arv);
    double save_ms = agora_ms() - t0;

    ARV_STATS as = arvore_stats(arv);
    int altura = arvore_altura(arv);
    printf("STATUS=%s\n", salvo ? "OK" : "ERROR");
    printf("TREE=%s\n", arvore_nome(tipo));
    printf("KEY=%s\n", key);
    printf("INPUT_RECORDS=%llu\n", (unsigned long long)cs.registros_entrada);
    printf("INDEXED_RECORDS=%llu\n", (unsigned long long)cs.registros_indexados);
    printf("DISTINCT_KEYS=%ld\n", arvore_num_chaves(arv));
    printf("TREE_HEIGHT=%d\n", altura < 0 ? 0 : altura);          /* altura em arestas; raiz sozinha = 0 */
    printf("INSERT_COMPARISONS=%ld\n", as.comp_insercao);
    printf("ROTATIONS=%ld\n", as.rotacoes);
    printf("RECOLORS=%ld\n", as.recolors);
    printf("BUILD_MS=%.3f\n", build_ms);                           /* leitura do arquivo + inserções */
    printf("INSERT_MS=%.3f\n", cs.insert_ms);                      /* só as inserções na árvore */
    printf("SAVE_INDEX_MS=%.3f\n", save_ms);

    arvore_apagar(&arv);
    return salvo ? 0 : 1;
}

/* ---- modo search: busca simples (1 índice) ou complexa (2+ índices, união) ---- */
static int modo_search(const char *reader, const char *input, char *const *indices, int n_indices,
                       const char *query, const char *output) {
    const DATASET *ds = dataset_obter(reader);
    if (!ds) return erro("Leitor invalido (use nasa ou chamados)");

    BUSCA_STATS st;
    if (!busca_executar(ds, input, indices, n_indices, query, output, &st))
        return erro(NULL);

    printf("STATUS=OK\n");
    printf("INDEX_COUNT=%d\n", st.index_count);
    printf("QUERY_KEYS=%ld\n", st.query_keys);
    printf("SEARCH_COMPARISONS=%ld\n", st.search_comparisons);
    printf("MATCHED_OFFSETS=%ld\n", st.matched_offsets);
    printf("OUTPUT_RECORDS=%ld\n", st.output_records);
    printf("LOAD_INDEX_MS=%.3f\n", st.load_index_ms);
    printf("SEARCH_MS=%.3f\n", st.search_ms);
    printf("DEDUP_MS=%.3f\n", st.dedup_ms);
    printf("FETCH_MS=%.3f\n", st.fetch_ms);
    printf("WRITE_MS=%.3f\n", st.write_ms);
    printf("TOTAL_MS=%.3f\n", st.total_ms);
    return 0;
}

int main(int argc, char *argv[]) {
    const char *mode = NULL, *reader = NULL, *input = NULL, *tree = NULL, *key = NULL;
    const char *query = NULL, *output = NULL;
    char *indices[MAX_INDICES];
    int n_indices = 0;
    long limit = 0;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (i + 1 >= argc) {
            fprintf(stderr, "Argumento sem valor ou desconhecido: %s\n", a);
            return erro(NULL);
        }
        char *v = argv[++i];
        if (strcmp(a, "--mode") == 0) mode = v;
        else if (strcmp(a, "--reader") == 0) reader = v;
        else if (strcmp(a, "--input") == 0) input = v;
        else if (strcmp(a, "--tree") == 0) tree = v;
        else if (strcmp(a, "--key") == 0) key = v;
        else if (strcmp(a, "--query") == 0) query = v;
        else if (strcmp(a, "--output") == 0) output = v;
        else if (strcmp(a, "--limit") == 0) limit = atol(v);
        else if (strcmp(a, "--index") == 0) {
            if (n_indices >= MAX_INDICES) return erro("Indices demais em --index");
            indices[n_indices++] = v;
        } else {
            fprintf(stderr, "Argumento desconhecido: %s\n", a);
            return erro(NULL);
        }
    }

    if (mode && strcmp(mode, "index") == 0) {
        if (!reader || !input || !tree || !key || n_indices != 1)
            return erro("Uso: --mode index --reader [nasa|chamados] --input arq.csv --tree [abb|avl|rubro_negra] "
                        "--key coluna --index saida.idx [--limit N]");
        return modo_index(reader, input, tree, key, indices[0], limit);
    }
    if (mode && strcmp(mode, "search") == 0) {
        if (!reader || !input || n_indices < 1 || !query || !output)
            return erro("Uso: --mode search --reader [nasa|chamados] --input arq.csv --index a.idx [--index b.idx ...] "
                        "--query consultas.txt --output saida.csv");
        return modo_search(reader, input, indices, n_indices, query, output);
    }
    return erro("Use --mode index ou --mode search");
}
