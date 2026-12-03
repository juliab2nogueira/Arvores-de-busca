#include "item.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

struct item_st {
    ReaderType type;
    union {
        AsteroidData asteroide;
        ChamadoData chamado;
    } dados;
    double similarity;
    char *linha_bruta;
};

static char *copiar_texto(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char *c = (char *)malloc(n + 1);
    if (c) memcpy(c, s, n + 1);
    return c;
}

static char *trim_copia(const char *s) {
    if (!s) return NULL;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, s, len);
    out[len] = '\0';
    return out;
}

static bool parse_bool_texto(const char *txt, bool *out) {
    if (!txt || !out) return false;
    char *limpo = trim_copia(txt);
    if (!limpo) return false;

    for (char *p = limpo; *p; p++) {
        *p = (char)tolower((unsigned char)*p);
    }

    bool ok = true;
    if (strcmp(limpo, "true") == 0 || strcmp(limpo, "1") == 0 ||
        strcmp(limpo, "sim") == 0 || strcmp(limpo, "yes") == 0) {
        *out = true;
    } else if (strcmp(limpo, "false") == 0 || strcmp(limpo, "0") == 0 ||
               strcmp(limpo, "nao") == 0 || strcmp(limpo, "não") == 0 ||
               strcmp(limpo, "no") == 0) {
        *out = false;
    } else {
        ok = false;
    }

    free(limpo);
    return ok;
}

ITEM *item_criar_asteroide(const AsteroidData *data, const char *linha_bruta) {
    if (!data) return NULL;
    ITEM *item = (ITEM *)malloc(sizeof(ITEM));
    if (!item) return NULL;

    item->type = READER_NASA;
    item->dados.asteroide = *data;
    item->similarity = 1.0;
    item->linha_bruta = copiar_texto(linha_bruta ? linha_bruta : "");
    if (!item->linha_bruta) {
        free(item);
        return NULL;
    }
    return item;
}

ITEM *item_criar_chamado(const ChamadoData *data, const char *linha_bruta) {
    if (!data) return NULL;
    ITEM *item = (ITEM *)malloc(sizeof(ITEM));
    if (!item) return NULL;

    item->type = READER_CHAMADOS;
    item->dados.chamado = *data;
    item->similarity = 1.0;
    item->linha_bruta = copiar_texto(linha_bruta ? linha_bruta : "");
    if (!item->linha_bruta) {
        free(item);
        return NULL;
    }
    return item;
}

ITEM *item_criar_asteroide_sem_linha(const AsteroidData *data) {
    if (!data) return NULL;
    ITEM *item = (ITEM *)malloc(sizeof(ITEM));
    if (!item) return NULL;

    item->type = READER_NASA;
    item->dados.asteroide = *data;
    item->similarity = 1.0;
    item->linha_bruta = NULL;
    return item;
}

ITEM *item_criar_chamado_sem_linha(const ChamadoData *data) {
    if (!data) return NULL;
    ITEM *item = (ITEM *)malloc(sizeof(ITEM));
    if (!item) return NULL;

    item->type = READER_CHAMADOS;
    item->dados.chamado = *data;
    item->similarity = 1.0;
    item->linha_bruta = NULL;
    return item;
}

void item_destruir(ITEM **item) {
    if (item && *item) {
        free((*item)->linha_bruta);
        free(*item);
        *item = NULL;
    }
}

ReaderType item_get_type(const ITEM *item) {
    return item ? item->type : READER_NASA;
}

const char *item_linha_bruta(const ITEM *item) {
    return (item && item->linha_bruta) ? item->linha_bruta : "";
}

bool item_campo_valido_reader(ReaderType reader, const char *campo) {
    if (!campo) return false;
    if (reader == READER_NASA) {
        return strcmp(campo, "asteroid_designation") == 0 ||
               strcmp(campo, "asteroid_fullname") == 0 ||
               strcmp(campo, "close_approach_date") == 0 ||
               strcmp(campo, "year") == 0 ||
               strcmp(campo, "month") == 0 ||
               strcmp(campo, "distance_au") == 0 ||
               strcmp(campo, "velocity_km_s") == 0 ||
               strcmp(campo, "absolute_magnitude") == 0 ||
               strcmp(campo, "days_until_approach") == 0 ||
               strcmp(campo, "is_past_event") == 0 ||
               strcmp(campo, "is_future_event") == 0 ||
               strcmp(campo, "risk_score") == 0 ||
               strcmp(campo, "panic_level") == 0 ||
               strcmp(campo, "threat_category") == 0 ||
               strcmp(campo, "panic_verdict") == 0 ||
               strcmp(campo, "on_sentry_list") == 0 ||
               strcmp(campo, "sentry_impact_prob") == 0 ||
               strcmp(campo, "sentry_torino_scale") == 0 ||
               strcmp(campo, "sentry_palermo_scale") == 0 ||
               strcmp(campo, "sentry_diameter_km") == 0;
    } else {
        return strcmp(campo, "solicitacao") == 0 ||
               strcmp(campo, "atividade") == 0 ||
               strcmp(campo, "data_hora_abertura") == 0 ||
               strcmp(campo, "sla") == 0 ||
               strcmp(campo, "data_hora_fechamento") == 0 ||
               strcmp(campo, "grupo") == 0 ||
               strcmp(campo, "situacao") == 0 ||
               strcmp(campo, "unidade") == 0 ||
               strcmp(campo, "ano_abertura") == 0;
    }
}

TipoChave item_tipo_chave_coluna(ReaderType reader, const char *campo) {
    if (!campo) return CHAVE_STRING;
    if (reader == READER_NASA) {
        if (strcmp(campo, "year") == 0 ||
            strcmp(campo, "month") == 0 ||
            strcmp(campo, "days_until_approach") == 0 ||
            strcmp(campo, "is_past_event") == 0 ||
            strcmp(campo, "is_future_event") == 0 ||
            strcmp(campo, "on_sentry_list") == 0) {
            return CHAVE_INT;
        }
        if (strcmp(campo, "distance_au") == 0 ||
            strcmp(campo, "velocity_km_s") == 0 ||
            strcmp(campo, "absolute_magnitude") == 0 ||
            strcmp(campo, "risk_score") == 0 ||
            strcmp(campo, "panic_level") == 0 ||
            strcmp(campo, "sentry_impact_prob") == 0 ||
            strcmp(campo, "sentry_torino_scale") == 0 ||
            strcmp(campo, "sentry_palermo_scale") == 0 ||
            strcmp(campo, "sentry_diameter_km") == 0) {
            return CHAVE_DOUBLE;
        }
        return CHAVE_STRING;
    } else {
        if (strcmp(campo, "solicitacao") == 0 ||
            strcmp(campo, "ano_abertura") == 0) {
            return CHAVE_INT;
        }
        return CHAVE_STRING;
    }
}

bool item_extrair_chave_asteroide(const AsteroidData *a, const char *campo, ValorChave *out_chave) {
    if (!a || !campo || !out_chave) return false;
    TipoChave tipo = item_tipo_chave_coluna(READER_NASA, campo);

    if (tipo == CHAVE_INT) {
        if (strcmp(campo, "year") == 0) out_chave->i = a->year;
        else if (strcmp(campo, "month") == 0) out_chave->i = a->month;
        else if (strcmp(campo, "days_until_approach") == 0) out_chave->i = a->days_until_approach;
        else if (strcmp(campo, "is_past_event") == 0) out_chave->i = a->is_past_event ? 1 : 0;
        else if (strcmp(campo, "is_future_event") == 0) out_chave->i = a->is_future_event ? 1 : 0;
        else if (strcmp(campo, "on_sentry_list") == 0) out_chave->i = a->on_sentry_list ? 1 : 0;
        else return false;
        return true;
    }

    if (tipo == CHAVE_DOUBLE) {
        if (strcmp(campo, "distance_au") == 0) out_chave->d = a->distance_au;
        else if (strcmp(campo, "velocity_km_s") == 0) out_chave->d = a->velocity_km_s;
        else if (strcmp(campo, "absolute_magnitude") == 0) out_chave->d = a->absolute_magnitude;
        else if (strcmp(campo, "risk_score") == 0) out_chave->d = a->risk_score;
        else if (strcmp(campo, "panic_level") == 0) out_chave->d = a->panic_level;
        else if (strcmp(campo, "sentry_impact_prob") == 0) out_chave->d = a->sentry_impact_prob;
        else if (strcmp(campo, "sentry_torino_scale") == 0) out_chave->d = a->sentry_torino_scale;
        else if (strcmp(campo, "sentry_palermo_scale") == 0) out_chave->d = a->sentry_palermo_scale;
        else if (strcmp(campo, "sentry_diameter_km") == 0) out_chave->d = a->sentry_diameter_km;
        else return false;
        return true;
    }

    if (strcmp(campo, "asteroid_designation") == 0) out_chave->s = (char *)a->asteroid_designation;
    else if (strcmp(campo, "asteroid_fullname") == 0) out_chave->s = (char *)a->asteroid_fullname;
    else if (strcmp(campo, "close_approach_date") == 0) out_chave->s = (char *)a->close_approach_date;
    else if (strcmp(campo, "threat_category") == 0) out_chave->s = (char *)a->threat_category;
    else if (strcmp(campo, "panic_verdict") == 0) out_chave->s = (char *)a->panic_verdict;
    else return false;

    return true;
}

bool item_extrair_chave_chamado(const ChamadoData *c, const char *campo, ValorChave *out_chave) {
    if (!c || !campo || !out_chave) return false;
    TipoChave tipo = item_tipo_chave_coluna(READER_CHAMADOS, campo);

    if (tipo == CHAVE_INT) {
        if (strcmp(campo, "solicitacao") == 0) out_chave->i = c->solicitacao;
        else if (strcmp(campo, "ano_abertura") == 0) out_chave->i = c->ano_abertura;
        else return false;
        return true;
    }

    if (strcmp(campo, "atividade") == 0) out_chave->s = (char *)c->atividade;
    else if (strcmp(campo, "data_hora_abertura") == 0) out_chave->s = (char *)c->data_hora_abertura;
    else if (strcmp(campo, "sla") == 0) out_chave->s = (char *)c->sla;
    else if (strcmp(campo, "data_hora_fechamento") == 0) out_chave->s = (char *)c->data_hora_fechamento;
    else if (strcmp(campo, "grupo") == 0) out_chave->s = (char *)c->grupo;
    else if (strcmp(campo, "situacao") == 0) out_chave->s = (char *)c->situacao;
    else if (strcmp(campo, "unidade") == 0) out_chave->s = (char *)c->unidade;
    else return false;

    return true;
}

bool item_parse_valor_chave(TipoChave tipo, const char *texto, ValorChave *out_chave) {
    if (!texto || !out_chave) return false;

    if (tipo == CHAVE_INT) {
        bool b = false;
        if (parse_bool_texto(texto, &b)) {
            out_chave->i = b ? 1 : 0;
            return true;
        }
        char *limpo = trim_copia(texto);
        if (!limpo || limpo[0] == '\0') {
            free(limpo);
            return false;
        }
        char *end = NULL;
        long val = strtol(limpo, &end, 10);
        bool ok = (*end == '\0');
        free(limpo);
        if (!ok) return false;
        out_chave->i = (int)val;
        return true;
    }

    if (tipo == CHAVE_DOUBLE) {
        char *limpo = trim_copia(texto);
        if (!limpo || limpo[0] == '\0') {
            free(limpo);
            return false;
        }
        for (char *p = limpo; *p; p++) {
            if (*p == ',') *p = '.';
        }
        char *end = NULL;
        double val = strtod(limpo, &end);
        bool ok = (*end == '\0');
        free(limpo);
        if (!ok) return false;
        out_chave->d = val;
        return true;
    }

    out_chave->s = trim_copia(texto);
    return out_chave->s != NULL;
}

void item_liberar_valor_chave(TipoChave tipo, ValorChave *chave) {
    if (!chave) return;
    if (tipo == CHAVE_STRING) {
        free(chave->s);
        chave->s = NULL;
    }
}

double item_obter_valor_numerico(const ITEM *item, const char *campo) {
    if (!item || !campo) return 0.0;
    if (strcmp(campo, "similarity") == 0) return item->similarity;

    if (item->type == READER_NASA) {
        const AsteroidData *a = &item->dados.asteroide;
        if (strcmp(campo, "distance_au") == 0) return a->distance_au;
        if (strcmp(campo, "velocity_km_s") == 0) return a->velocity_km_s;
        if (strcmp(campo, "absolute_magnitude") == 0) return a->absolute_magnitude;
        if (strcmp(campo, "year") == 0) return (double)a->year;
        if (strcmp(campo, "month") == 0) return (double)a->month;
        if (strcmp(campo, "days_until_approach") == 0) return (double)a->days_until_approach;
        if (strcmp(campo, "is_past_event") == 0) return a->is_past_event ? 1.0 : 0.0;
        if (strcmp(campo, "is_future_event") == 0) return a->is_future_event ? 1.0 : 0.0;
        if (strcmp(campo, "risk_score") == 0) return a->risk_score;
        if (strcmp(campo, "panic_level") == 0) return a->panic_level;
        if (strcmp(campo, "on_sentry_list") == 0) return a->on_sentry_list ? 1.0 : 0.0;
        if (strcmp(campo, "sentry_impact_prob") == 0) return a->sentry_impact_prob;
        if (strcmp(campo, "sentry_torino_scale") == 0) return a->sentry_torino_scale;
        if (strcmp(campo, "sentry_palermo_scale") == 0) return a->sentry_palermo_scale;
        if (strcmp(campo, "sentry_diameter_km") == 0) return a->sentry_diameter_km;
    } else {
        const ChamadoData *c = &item->dados.chamado;
        if (strcmp(campo, "solicitacao") == 0) return (double)c->solicitacao;
        if (strcmp(campo, "ano_abertura") == 0) return (double)c->ano_abertura;
    }
    return 0.0;
}

bool item_atribuir_valor_numerico(ITEM *item, const char *campo, double valor) {
    if (!item || !campo) return false;
    if (strcmp(campo, "similarity") == 0) {
        item->similarity = valor;
        return true;
    }
    return false;
}

const char *item_obter_valor_string(const ITEM *item, const char *campo) {
    if (!item || !campo) return "";

    if (item->type == READER_NASA) {
        const AsteroidData *a = &item->dados.asteroide;
        if (strcmp(campo, "asteroid_designation") == 0) return a->asteroid_designation;
        if (strcmp(campo, "asteroid_fullname") == 0) return a->asteroid_fullname;
        if (strcmp(campo, "close_approach_date") == 0) return a->close_approach_date;
        if (strcmp(campo, "threat_category") == 0) return a->threat_category;
        if (strcmp(campo, "panic_verdict") == 0) return a->panic_verdict;
        if (strcmp(campo, "on_sentry_list") == 0) return a->on_sentry_list ? "true" : "false";
    } else {
        const ChamadoData *c = &item->dados.chamado;
        if (strcmp(campo, "solicitacao") == 0) {
            static char buf[32];
            snprintf(buf, sizeof(buf), "%d", c->solicitacao);
            return buf;
        }
        if (strcmp(campo, "atividade") == 0) return c->atividade;
        if (strcmp(campo, "data_hora_abertura") == 0) return c->data_hora_abertura;
        if (strcmp(campo, "sla") == 0) return c->sla;
        if (strcmp(campo, "data_hora_fechamento") == 0) return c->data_hora_fechamento;
        if (strcmp(campo, "grupo") == 0) return c->grupo;
        if (strcmp(campo, "situacao") == 0) return c->situacao;
        if (strcmp(campo, "unidade") == 0) return c->unidade;
    }
    return "";
}

bool item_obter_valor_texto(const ITEM *item, const char *campo, char *buf, size_t tam) {
    if (!buf || tam == 0) return false;
    buf[0] = '\0';
    if (!item || !campo) return false;

    const char *str = item_obter_valor_string(item, campo);
    if (str && str[0] != '\0') {
        snprintf(buf, tam, "%s", str);
        return true;
    }
    snprintf(buf, tam, "%.15g", item_obter_valor_numerico(item, campo));
    return true;
}

bool item_campo_valido(const char *campo) {
    if (!campo) return false;
    if (strcmp(campo, "similarity") == 0) return true;
    return item_campo_valido_reader(READER_NASA, campo) ||
           item_campo_valido_reader(READER_CHAMADOS, campo);
}

int item_comparar(const ITEM *a, const ITEM *b, const char *campo_chave) {
    if (!a || !b) return 0;
    double val_a = item_obter_valor_numerico(a, campo_chave);
    double val_b = item_obter_valor_numerico(b, campo_chave);

    if (val_a != 0.0 || val_b != 0.0 || strcmp(campo_chave, "similarity") == 0 || strcmp(campo_chave, "solicitacao") == 0) {
        if (val_a < val_b) return -1;
        if (val_a > val_b) return 1;
    }
    return strcmp(item_obter_valor_string(a, campo_chave), item_obter_valor_string(b, campo_chave));
}

void item_imprimir_linha_csv(const ITEM *item, FILE *stream) {
    if (!item || !stream) return;
    fprintf(stream, "%s\n", item->linha_bruta ? item->linha_bruta : "");
}

void item_imprimir(const ITEM *item) {
    item_imprimir_linha_csv(item, stdout);
}

const char *item_get_chave(const ITEM *item) {
    if (!item) return "";
    if (item->type == READER_NASA) return item->dados.asteroide.asteroid_designation;
    static char buf[32];
    snprintf(buf, sizeof(buf), "%d", item->dados.chamado.solicitacao);
    return buf;
}

bool item_ler_linha_no_offset(FILE *fp_dados, long offset, char **linha_out) {
    if (!fp_dados || offset < 0 || !linha_out) return false;
    *linha_out = NULL;

    if (fseek(fp_dados, offset, SEEK_SET) != 0) return false;

    size_t cap = 1024;
    size_t tam = 0;
    char *buf = (char *)malloc(cap);
    if (!buf) return false;

    int ch;
    while ((ch = fgetc(fp_dados)) != EOF) {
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
    *linha_out = buf;
    return true;
}