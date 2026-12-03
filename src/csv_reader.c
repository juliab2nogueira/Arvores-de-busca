#include "csv_reader.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define MAX_COLUNAS_CSV 64

struct csv_reader_ {
    FILE *fp;
    ReaderType tipo;
    char *cabecalho;
    long offset_dados;
    long tamanho_bytes;
    int mapa_colunas[MAX_COLUNAS_CSV];
    int num_colunas_csv;
};

static char *copiar_str(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char *c = (char *)malloc(n + 1);
    if (c) memcpy(c, s, n + 1);
    return c;
}

static void trim_inplace(char *s) {
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[--len] = '\0';
    }
    size_t i = 0;
    while (s[i] && isspace((unsigned char)s[i])) {
        i++;
    }
    if (i > 0) {
        memmove(s, s + i, len - i + 1);
    }
}

/* Lê uma linha completa até '\n' ou EOF, removendo '\r' e '\n' finais */
static bool ler_linha_bruta(FILE *fp, char **out_linha) {
    if (!fp || !out_linha) return false;
    *out_linha = NULL;

    size_t cap = 1024;
    size_t tam = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return false;

    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '\n') break;
        if (tam + 1 >= cap) {
            cap *= 2;
            char *novo = (char *)realloc(buf, cap);
            if (!novo) {
                free(buf);
                return false;
            }
            buf = novo;
        }
        buf[tam++] = (char)ch;
    }

    if (tam == 0 && ch == EOF) {
        free(buf);
        return false;
    }

    if (tam > 0 && buf[tam - 1] == '\r') {
        tam--;
    }
    buf[tam] = '\0';
    *out_linha = buf;
    return true;
}

/* Detecta delimitador predominante na linha de cabeçalho (',' ou ';') */
static char detectar_delimitador(const char *linha) {
    int virgulas = 0;
    int ponto_virgula = 0;
    bool em_aspas = false;

    for (size_t i = 0; linha[i] != '\0'; i++) {
        char c = linha[i];
        if (c == '"') {
            if (em_aspas && linha[i + 1] == '"') {
                i++;
            } else {
                em_aspas = !em_aspas;
            }
        } else if (!em_aspas) {
            if (c == ',') virgulas++;
            else if (c == ';') ponto_virgula++;
        }
    }
    return (ponto_virgula > virgulas) ? ';' : ',';
}

/* Divide uma linha CSV respeitando aspas duplas; retorna quantidade de campos */
static int dividir_campos_csv(const char *linha, char delim, char ***out_campos) {
    int cap = 32;
    int qtd = 0;
    char **campos = (char **)malloc((size_t)cap * sizeof(char *));
    if (!campos) return 0;

    size_t buf_cap = 256;
    size_t buf_len = 0;
    char *atual = (char *)malloc(buf_cap);
    if (!atual) {
        free(campos);
        return 0;
    }

    bool em_aspas = false;
    for (size_t i = 0; ; i++) {
        char c = linha[i];
        bool fim_campo = false;
        bool fim_linha = (c == '\0');

        if (c == '"') {
            if (em_aspas && linha[i + 1] == '"') {
                if (buf_len + 1 >= buf_cap) {
                    buf_cap *= 2;
                    char *tmp = (char *)realloc(atual, buf_cap);
                    if (!tmp) goto erro;
                    atual = tmp;
                }
                atual[buf_len++] = '"';
                i++;
            } else {
                em_aspas = !em_aspas;
            }
        } else if (!em_aspas && (c == delim || fim_linha)) {
            fim_campo = true;
        } else {
            if (buf_len + 1 >= buf_cap) {
                buf_cap *= 2;
                char *tmp = (char *)realloc(atual, buf_cap);
                if (!tmp) goto erro;
                atual = tmp;
            }
            atual[buf_len++] = c;
        }

        if (fim_campo) {
            atual[buf_len] = '\0';
            if (qtd >= cap) {
                cap *= 2;
                char **tmp_c = (char **)realloc(campos, (size_t)cap * sizeof(char *));
                if (!tmp_c) goto erro;
                campos = tmp_c;
            }
            campos[qtd] = copiar_str(atual);
            if (!campos[qtd]) goto erro;
            qtd++;
            buf_len = 0;
            if (fim_linha) break;
        }
    }

    free(atual);
    *out_campos = campos;
    return qtd;

erro:
    free(atual);
    for (int k = 0; k < qtd; k++) free(campos[k]);
    free(campos);
    *out_campos = NULL;
    return 0;
}

static void liberar_campos_csv(char **campos, int qtd) {
    if (!campos) return;
    for (int i = 0; i < qtd; i++) free(campos[i]);
    free(campos);
}

/* Mapeia índice da coluna no CSV -> ID interno do campo */
static int mapear_coluna_nasa(const char *nome) {
    char copia[128];
    snprintf(copia, sizeof(copia), "%s", nome);
    trim_inplace(copia);

    if (strcmp(copia, "asteroid_designation") == 0) return 0;
    if (strcmp(copia, "asteroid_fullname") == 0) return 1;
    if (strcmp(copia, "close_approach_date") == 0) return 2;
    if (strcmp(copia, "year") == 0) return 3;
    if (strcmp(copia, "month") == 0) return 4;
    if (strcmp(copia, "distance_au") == 0) return 5;
    if (strcmp(copia, "velocity_km_s") == 0) return 6;
    if (strcmp(copia, "absolute_magnitude") == 0) return 7;
    if (strcmp(copia, "days_until_approach") == 0) return 8;
    if (strcmp(copia, "is_past_event") == 0) return 9;
    if (strcmp(copia, "is_future_event") == 0) return 10;
    if (strcmp(copia, "risk_score") == 0) return 11;
    if (strcmp(copia, "panic_level") == 0) return 12;
    if (strcmp(copia, "threat_category") == 0) return 13;
    if (strcmp(copia, "panic_verdict") == 0) return 14;
    if (strcmp(copia, "on_sentry_list") == 0) return 15;
    if (strcmp(copia, "sentry_impact_prob") == 0) return 16;
    if (strcmp(copia, "sentry_torino_scale") == 0) return 17;
    if (strcmp(copia, "sentry_palermo_scale") == 0) return 18;
    if (strcmp(copia, "sentry_diameter_km") == 0) return 19;
    return -1;
}

static int mapear_coluna_chamados(const char *nome) {
    char copia[128];
    snprintf(copia, sizeof(copia), "%s", nome);
    trim_inplace(copia);

    if (strcmp(copia, "solicitacao") == 0) return 0;
    if (strcmp(copia, "atividade") == 0) return 1;
    if (strcmp(copia, "data_hora_abertura") == 0) return 2;
    if (strcmp(copia, "sla") == 0) return 3;
    if (strcmp(copia, "data_hora_fechamento") == 0) return 4;
    if (strcmp(copia, "grupo") == 0) return 5;
    if (strcmp(copia, "situacao") == 0) return 6;
    if (strcmp(copia, "unidade") == 0) return 7;
    if (strcmp(copia, "ano_abertura") == 0) return 8;
    return -1;
}

static int parse_int_seguro(const char *s) {
    if (!s || !*s) return 0;
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", s);
    trim_inplace(buf);
    if (!*buf) return 0;
    return (int)strtol(buf, NULL, 10);
}

static double parse_double_seguro(const char *s) {
    if (!s || !*s) return 0.0;
    char buf[64];
    snprintf(buf, sizeof(buf), "%s", s);
    trim_inplace(buf);
    if (!*buf) return 0.0;
    for (size_t i = 0; buf[i]; i++) {
        if (buf[i] == ',') buf[i] = '.';
    }
    return strtod(buf, NULL);
}

static bool parse_bool_seguro(const char *s) {
    if (!s || !*s) return false;
    char buf[32];
    snprintf(buf, sizeof(buf), "%s", s);
    trim_inplace(buf);
    for (size_t i = 0; buf[i]; i++) {
        buf[i] = (char)tolower((unsigned char)buf[i]);
    }
    return (strcmp(buf, "true") == 0 || strcmp(buf, "1") == 0 ||
            strcmp(buf, "sim") == 0 || strcmp(buf, "yes") == 0);
}

static void copiar_campo_str(char *dest, size_t tam, const char *src) {
    if (!dest || tam == 0) return;
    if (!src) {
        dest[0] = '\0';
        return;
    }
    snprintf(dest, tam, "%s", src);
    trim_inplace(dest);
}

static int extrair_ano_data(const char *data_str) {
    if (!data_str) return 0;
    /* Procura um bloco de 4 dígitos (ex: YYYY-MM-DD ou DD/MM/YYYY) */
    size_t len = strlen(data_str);
    for (size_t i = 0; i + 3 < len; i++) {
        if (isdigit((unsigned char)data_str[i]) &&
            isdigit((unsigned char)data_str[i + 1]) &&
            isdigit((unsigned char)data_str[i + 2]) &&
            isdigit((unsigned char)data_str[i + 3])) {
            int val = (data_str[i] - '0') * 1000 +
                      (data_str[i + 1] - '0') * 100 +
                      (data_str[i + 2] - '0') * 10 +
                      (data_str[i + 3] - '0');
            if (val >= 1900 && val <= 2100) return val;
        }
    }
    return 0;
}

static void preencher_asteroide(AsteroidData *a, char **campos, int qtd, const int *mapa) {
    memset(a, 0, sizeof(*a));
    for (int i = 0; i < qtd && i < MAX_COLUNAS_CSV; i++) {
        const char *val = campos[i];
        switch (mapa[i]) {
            case 0:  copiar_campo_str(a->asteroid_designation, sizeof(a->asteroid_designation), val); break;
            case 1:  copiar_campo_str(a->asteroid_fullname, sizeof(a->asteroid_fullname), val); break;
            case 2:  copiar_campo_str(a->close_approach_date, sizeof(a->close_approach_date), val); break;
            case 3:  a->year = parse_int_seguro(val); break;
            case 4:  a->month = parse_int_seguro(val); break;
            case 5:  a->distance_au = parse_double_seguro(val); break;
            case 6:  a->velocity_km_s = parse_double_seguro(val); break;
            case 7:  a->absolute_magnitude = parse_double_seguro(val); break;
            case 8:  a->days_until_approach = parse_int_seguro(val); break;
            case 9:  a->is_past_event = parse_bool_seguro(val); break;
            case 10: a->is_future_event = parse_bool_seguro(val); break;
            case 11: a->risk_score = parse_double_seguro(val); break;
            case 12: a->panic_level = parse_double_seguro(val); break;
            case 13: copiar_campo_str(a->threat_category, sizeof(a->threat_category), val); break;
            case 14: copiar_campo_str(a->panic_verdict, sizeof(a->panic_verdict), val); break;
            case 15: a->on_sentry_list = parse_bool_seguro(val); break;
            case 16: a->sentry_impact_prob = parse_double_seguro(val); break;
            case 17: a->sentry_torino_scale = parse_double_seguro(val); break;
            case 18: a->sentry_palermo_scale = parse_double_seguro(val); break;
            case 19: a->sentry_diameter_km = parse_double_seguro(val); break;
            default: break;
        }
    }
    if (a->year == 0 && a->close_approach_date[0] != '\0') {
        a->year = extrair_ano_data(a->close_approach_date);
    }
}

static void preencher_chamado(ChamadoData *c, char **campos, int qtd, const int *mapa) {
    memset(c, 0, sizeof(*c));
    for (int i = 0; i < qtd && i < MAX_COLUNAS_CSV; i++) {
        const char *val = campos[i];
        switch (mapa[i]) {
            case 0: c->solicitacao = parse_int_seguro(val); break;
            case 1: copiar_campo_str(c->atividade, sizeof(c->atividade), val); break;
            case 2: copiar_campo_str(c->data_hora_abertura, sizeof(c->data_hora_abertura), val); break;
            case 3: copiar_campo_str(c->sla, sizeof(c->sla), val); break;
            case 4: copiar_campo_str(c->data_hora_fechamento, sizeof(c->data_hora_fechamento), val); break;
            case 5: copiar_campo_str(c->grupo, sizeof(c->grupo), val); break;
            case 6: copiar_campo_str(c->situacao, sizeof(c->situacao), val); break;
            case 7: copiar_campo_str(c->unidade, sizeof(c->unidade), val); break;
            case 8: c->ano_abertura = parse_int_seguro(val); break;
            default: break;
        }
    }
    if (c->ano_abertura == 0 && c->data_hora_abertura[0] != '\0') {
        c->ano_abertura = extrair_ano_data(c->data_hora_abertura);
    }
}

CSV_READER *csv_reader_abrir(const char *caminho_csv, ReaderType tipo) {
    if (!caminho_csv) return NULL;

    FILE *fp = fopen(caminho_csv, "rb");
    if (!fp) return NULL;

    long tam_arq = -1;
    if (fseek(fp, 0, SEEK_END) == 0) {
        tam_arq = ftell(fp);
        rewind(fp);
    }

    char *linha_hdr = NULL;
    if (!ler_linha_bruta(fp, &linha_hdr)) {
        fclose(fp);
        return NULL;
    }

    long offset_apos_hdr = ftell(fp);
    if (offset_apos_hdr < 0) {
        free(linha_hdr);
        fclose(fp);
        return NULL;
    }

    char delim = detectar_delimitador(linha_hdr);
    char **cols = NULL;
    int qtd_cols = dividir_campos_csv(linha_hdr, delim, &cols);
    if (qtd_cols <= 0) {
        free(linha_hdr);
        fclose(fp);
        return NULL;
    }

    CSV_READER *r = (CSV_READER *)calloc(1, sizeof(CSV_READER));
    if (!r) {
        liberar_campos_csv(cols, qtd_cols);
        free(linha_hdr);
        fclose(fp);
        return NULL;
    }

    r->fp = fp;
    r->tipo = tipo;
    r->cabecalho = linha_hdr;
    r->offset_dados = offset_apos_hdr;
    r->tamanho_bytes = tam_arq;
    r->num_colunas_csv = qtd_cols < MAX_COLUNAS_CSV ? qtd_cols : MAX_COLUNAS_CSV;

    for (int i = 0; i < r->num_colunas_csv; i++) {
        r->mapa_colunas[i] = (tipo == READER_NASA)
            ? mapear_coluna_nasa(cols[i])
            : mapear_coluna_chamados(cols[i]);
    }

    liberar_campos_csv(cols, qtd_cols);
    return r;
}

void csv_reader_fechar(CSV_READER **reader) {
    if (!reader || !*reader) return;
    if ((*reader)->fp) fclose((*reader)->fp);
    free((*reader)->cabecalho);
    free(*reader);
    *reader = NULL;
}

ReaderType csv_reader_get_tipo(const CSV_READER *reader) {
    return reader ? reader->tipo : READER_NASA;
}

FILE *csv_reader_get_arquivo(CSV_READER *reader) {
    return reader ? reader->fp : NULL;
}

const char *csv_reader_get_cabecalho(const CSV_READER *reader) {
    return (reader && reader->cabecalho) ? reader->cabecalho : "";
}

long csv_reader_get_tamanho_bytes(const CSV_READER *reader) {
    return reader ? reader->tamanho_bytes : -1;
}

bool csv_reader_reiniciar(CSV_READER *reader) {
    if (!reader || !reader->fp) return false;
    return fseek(reader->fp, reader->offset_dados, SEEK_SET) == 0;
}

bool csv_reader_proximo_asteroide(CSV_READER *reader, AsteroidData *out_data, long *out_offset, char **out_linha) {
    if (!reader || !reader->fp || reader->tipo != READER_NASA) return false;

    while (true) {
        long off_atual = ftell(reader->fp);
        if (off_atual < 0) return false;

        char *linha = NULL;
        if (!ler_linha_bruta(reader->fp, &linha)) return false;

        if (linha[0] == '\0') {
            free(linha);
            continue;
        }

        char delim = detectar_delimitador(reader->cabecalho);
        char **campos = NULL;
        int qtd = dividir_campos_csv(linha, delim, &campos);
        if (qtd <= 0) {
            free(linha);
            return false;
        }

        if (out_data) preencher_asteroide(out_data, campos, qtd, reader->mapa_colunas);
        if (out_offset) *out_offset = off_atual;
        if (out_linha) *out_linha = linha;
        else free(linha);

        liberar_campos_csv(campos, qtd);
        return true;
    }
}

bool csv_reader_proximo_chamado(CSV_READER *reader, ChamadoData *out_data, long *out_offset, char **out_linha) {
    if (!reader || !reader->fp || reader->tipo != READER_CHAMADOS) return false;

    while (true) {
        long off_atual = ftell(reader->fp);
        if (off_atual < 0) return false;

        char *linha = NULL;
        if (!ler_linha_bruta(reader->fp, &linha)) return false;

        if (linha[0] == '\0') {
            free(linha);
            continue;
        }

        char delim = detectar_delimitador(reader->cabecalho);
        char **campos = NULL;
        int qtd = dividir_campos_csv(linha, delim, &campos);
        if (qtd <= 0) {
            free(linha);
            return false;
        }

        if (out_data) preencher_chamado(out_data, campos, qtd, reader->mapa_colunas);
        if (out_offset) *out_offset = off_atual;
        if (out_linha) *out_linha = linha;
        else free(linha);

        liberar_campos_csv(campos, qtd);
        return true;
    }
}

bool csv_reader_proximo_item(CSV_READER *reader, ITEM **out_item, long *out_offset) {
    if (!reader || !out_item) return false;
    *out_item = NULL;

    char *linha = NULL;
    if (reader->tipo == READER_NASA) {
        AsteroidData a;
        if (!csv_reader_proximo_asteroide(reader, &a, out_offset, &linha)) return false;
        *out_item = item_criar_asteroide(&a, linha);
    } else {
        ChamadoData c;
        if (!csv_reader_proximo_chamado(reader, &c, out_offset, &linha)) return false;
        *out_item = item_criar_chamado(&c, linha);
    }

    free(linha);
    return (*out_item != NULL);
}