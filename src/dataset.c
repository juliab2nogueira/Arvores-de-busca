#include <string.h>
#include "../include/dataset.h"

/* Ordem idêntica à do enum F_* de reader.c */
static const char *const COLS_NASA[] = {
    "asteroid_designation", "asteroid_fullname", "close_approach_date", "year", "month",
    "distance_au", "velocity_km_s", "absolute_magnitude", "days_until_approach",
    "is_past_event", "is_future_event", "risk_score", "panic_level", "threat_category",
    "panic_verdict", "on_sentry_list", "sentry_impact_prob", "sentry_torino_scale",
    "sentry_palermo_scale", "sentry_diameter_km"
};

static const ChaveTipo TIPOS_NASA[] = {
    CHAVE_STRING, CHAVE_STRING, CHAVE_STRING, CHAVE_INT, CHAVE_INT,
    CHAVE_DOUBLE, CHAVE_DOUBLE, CHAVE_DOUBLE, CHAVE_INT,
    CHAVE_BOOL, CHAVE_BOOL, CHAVE_DOUBLE, CHAVE_DOUBLE, CHAVE_STRING,
    CHAVE_STRING, CHAVE_BOOL, CHAVE_DOUBLE, CHAVE_DOUBLE,
    CHAVE_DOUBLE, CHAVE_DOUBLE
};

/* Ordem das colunas do CSV de chamados (mesmos nomes usados no Projeto 1) */
static const char *const COLS_CHAMADOS[] = {
    "solicitacao", "atividade", "data_hora_abertura", "sla",
    "data_hora_fechamento", "grupo", "situacao", "unidade"
};

static const ChaveTipo TIPOS_CHAMADOS[] = {
    CHAVE_INT, CHAVE_STRING, CHAVE_STRING, CHAVE_STRING,
    CHAVE_STRING, CHAVE_STRING, CHAVE_STRING, CHAVE_STRING
};

static const DATASET DATASETS[] = {
    { "nasa", 20, COLS_NASA, TIPOS_NASA, nasa_varrer_registros, nasa_ler_registro },
    { "chamados", 8, COLS_CHAMADOS, TIPOS_CHAMADOS, chamados_varrer_registros, chamados_ler_registro }
};

const DATASET *dataset_obter(const char *reader) {
    for (size_t i = 0; reader && i < sizeof DATASETS / sizeof DATASETS[0]; i++)
        if (strcmp(reader, DATASETS[i].nome) == 0) return &DATASETS[i];
    return NULL;
}

int dataset_coluna(const DATASET *ds, const char *nome) {
    for (int i = 0; nome && i < ds->ncols; i++)
        if (strcmp(nome, ds->colunas[i]) == 0) return i;
    return -1;
}

bool dataset_ler_cabecalho(const char *caminho, char *buf, size_t tam) {
    FILE *f = fopen(caminho, "rb");
    if (!f) return false;
    bool ok = fgets(buf, (int)tam, f) != NULL;
    fclose(f);
    if (!ok) return false;
    buf[strcspn(buf, "\r\n")] = '\0';
    if ((unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF)
        memmove(buf, buf + 3, strlen(buf + 3) + 1);          /* descarta BOM */
    return true;
}
