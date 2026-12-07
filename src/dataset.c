#include <string.h>
#include "../include/dataset.h"

//nomes das colunas de asteroides, na mesma ordem em que o leitor entrega os campos
static const char *const COLS_NASA[] = {
    "asteroid_designation", "asteroid_fullname", "close_approach_date", "year", "month",
    "distance_au", "velocity_km_s", "absolute_magnitude", "days_until_approach",
    "is_past_event", "is_future_event", "risk_score", "panic_level", "threat_category",
    "panic_verdict", "on_sentry_list", "sentry_impact_prob", "sentry_torino_scale",
    "sentry_palermo_scale", "sentry_diameter_km"
};

//tipo de cada coluna acima, a posicao no vetor e a mesma
static const ChaveTipo TIPOS_NASA[] = {
    CHAVE_STRING, CHAVE_STRING, CHAVE_STRING, CHAVE_INT, CHAVE_INT,
    CHAVE_DOUBLE, CHAVE_DOUBLE, CHAVE_DOUBLE, CHAVE_INT,
    CHAVE_BOOL, CHAVE_BOOL, CHAVE_DOUBLE, CHAVE_DOUBLE, CHAVE_STRING,
    CHAVE_STRING, CHAVE_BOOL, CHAVE_DOUBLE, CHAVE_DOUBLE,
    CHAVE_DOUBLE, CHAVE_DOUBLE
};

//nomes das colunas de chamados, na mesma ordem em que o leitor entrega os campos
static const char *const COLS_CHAMADOS[] = {
    "solicitacao", "atividade", "data_hora_abertura", "sla",
    "data_hora_fechamento", "grupo", "situacao", "unidade"
};

//tipo de cada coluna de chamados, a posicao no vetor e a mesma
static const ChaveTipo TIPOS_CHAMADOS[] = {
    CHAVE_INT, CHAVE_STRING, CHAVE_STRING, CHAVE_STRING,
    CHAVE_STRING, CHAVE_STRING, CHAVE_STRING, CHAVE_STRING
};

//lista com os datasets que o programa conhece, cada um com nome, colunas, tipos e as duas funcoes de leitura
static const DATASET DATASETS[] = {
    { "nasa", 20, COLS_NASA, TIPOS_NASA, nasa_varrer_registros, nasa_ler_registro },
    { "chamados", 8, COLS_CHAMADOS, TIPOS_CHAMADOS, chamados_varrer_registros, chamados_ler_registro }
};

//procura o dataset pelo nome, devolve NULL se o nome nao existir
const DATASET *dataset_obter(const char *reader) {
    for (size_t i = 0; reader && i < sizeof DATASETS / sizeof DATASETS[0]; i++)
        if (strcmp(reader, DATASETS[i].nome) == 0) return &DATASETS[i];
    return NULL;
}

//devolve a posicao da coluna na lista do dataset, ou -1 se a coluna nao existir
int dataset_coluna(const DATASET *ds, const char *nome) {
    for (int i = 0; nome && i < ds->ncols; i++)
        if (strcmp(nome, ds->colunas[i]) == 0) return i;
    return -1;
}

//le a primeira linha do arquivo, que e o cabecalho, e copia para buf
bool dataset_ler_cabecalho(const char *caminho, char *buf, size_t tam) {
    FILE *f = fopen(caminho, "rb");
    if (!f) return false;
    bool ok = fgets(buf, (int)tam, f) != NULL;
    fclose(f);
    if (!ok) return false;
    //tira o fim de linha
    buf[strcspn(buf, "\r\n")] = '\0';
    //descarta a marca invisivel que alguns programas colocam no inicio de arquivos UTF-8
    if ((unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF)
        memmove(buf, buf + 3, strlen(buf + 3) + 1);
    return true;
}