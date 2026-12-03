#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "../include/reader.h"

#define TAM_LINHA  8192
#define MAX_COLS   64

//Campos do dataset da NASA, na ordem em que aparecem no CSV original 
enum {
    F_DESIG, F_FULLNAME, F_DATE, F_YEAR, F_MONTH, F_DIST, F_VEL, F_MAG, F_DAYS,
    F_PAST, F_FUTURE, F_RISK, F_PANIC_LVL, F_THREAT, F_VERDICT, F_SENTRY,
    F_PROB, F_TORINO, F_PALERMO, F_DIAM, F_TOTAL
};

// nomes dos campos esperados no cabeçalho do arquivo csv
static const char *const NOMES_CAMPOS[F_TOTAL] = {
    "asteroid_designation", "asteroid_fullname", "close_approach_date", "year", "month",
    "distance_au", "velocity_km_s", "absolute_magnitude", "days_until_approach",
    "is_past_event", "is_future_event", "risk_score", "panic_level", "threat_category",
    "panic_verdict", "on_sentry_list", "sentry_impact_prob", "sentry_torino_scale",
    "sentry_palermo_scale", "sentry_diameter_km"
};

// armazenamento global do cabeçalho lido e do delimitador do arquivo
static char g_cabecalho[TAM_LINHA] = "";
static char g_delim = ',';

// extrai o próximo campo CSV respeitando aspas duplas/delimitadores internos e modifica a linha (troca o delimitador por '\0').
static char *extrair_campo_csv(char **linha_ptr, char delim) {
    if (!linha_ptr || !*linha_ptr) return NULL;

    char *p = *linha_ptr;
    char *inicio = p;
    bool dentro_aspas = false;

    while (*p != '\0') {
        if (*p == '"') {
            dentro_aspas = !dentro_aspas;
        } else if (*p == delim && !dentro_aspas) {
            *p = '\0';
            *linha_ptr = p + 1;
            goto fim;
        }
        p++;
    }
    *linha_ptr = NULL; //ultimo campo da linha

fim:
    // remove as aspas que cercam o valor retornado
    if (*inicio == '"') {
        inicio++;
        size_t len = strlen(inicio);
        if (len > 0 && inicio[len - 1] == '"')
            inicio[len - 1] = '\0';
    }
    return inicio;
}

// mapeia as colunas do cabeçalho para os campos conhecidos. Retorna quantos foram encontrados.
static int mapear_colunas(char *cabecalho_copia, int mapa[F_TOTAL]) {
    for (int i = 0; i < F_TOTAL; i++) mapa[i] = -1;

    int encontrados = 0;
    char *ptr = cabecalho_copia;
    for (int col = 0; ptr != NULL && col < MAX_COLS; col++) {
        char *nome = extrair_campo_csv(&ptr, g_delim);
        if (!nome) break;
        while (isspace((unsigned char)*nome)) nome++;
        for (int f = 0; f < F_TOTAL; f++) {
            if (mapa[f] < 0 && strcmp(nome, NOMES_CAMPOS[f]) == 0) {
                mapa[f] = col;
                encontrados++;
                break;
            }
        }
    }
    return encontrados;
}

/* ================= varredura com offsets ================= */

// varre o arquivo registro a registro e chama f(offset, campos) para cada registro válido
bool nasa_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx) {
    FILE *file = fopen(caminho, "r");
    if (!file) {
        perror("Erro ao abrir o arquivo de entrada");
        return false;
    }

    char linha[TAM_LINHA];
    if (!fgets(linha, sizeof(linha), file)) {
        fprintf(stderr, "Arquivo de entrada vazio\n");
        fclose(file);
        return false;
    }
    linha[strcspn(linha, "\r\n")] = '\0';

    char *cab = linha;
    if ((unsigned char)cab[0] == 0xEF && (unsigned char)cab[1] == 0xBB && (unsigned char)cab[2] == 0xBF)
        cab += 3;
    snprintf(g_cabecalho, sizeof g_cabecalho, "%s", cab);

    int n_pv = 0, n_vg = 0;
    for (const char *c = g_cabecalho; *c; c++) {
        if (*c == ';') n_pv++;
        else if (*c == ',') n_vg++;
    }
    g_delim = (n_pv > n_vg) ? ';' : ',';

    int mapa[F_TOTAL];
    char cab_copia[TAM_LINHA];
    snprintf(cab_copia, sizeof cab_copia, "%s", g_cabecalho);
    if (mapear_colunas(cab_copia, mapa) == 0) {
        for (int i = 0; i < F_TOTAL; i++) mapa[i] = i;
    }

    long lidos = 0;
    bool ok = true;
    for (;;) {
        if (limite > 0 && lidos >= limite) break;

        off_t offset = ftello(file);          // início do registro, antes de ler a linha
        if (!fgets(linha, sizeof(linha), file)) break;
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0') continue;

        char *valores[MAX_COLS];
        int n_cols = 0;
        char *ptr = linha;
        while (ptr != NULL && n_cols < MAX_COLS) {
            valores[n_cols] = extrair_campo_csv(&ptr, g_delim);
            n_cols++;
        }

        char *campos[F_TOTAL];
        for (int i = 0; i < F_TOTAL; i++)
            campos[i] = (mapa[i] >= 0 && mapa[i] < n_cols) ? valores[mapa[i]] : (char *)"";

        if (campos[F_DESIG][0] == '\0') continue;   // mesmo critério do carregamento do Projeto 1

        lidos++;
        if (!f(offset, campos, F_TOTAL, ctx)) { ok = false; break; }
    }

    fclose(file);
    return ok;
}

// lê a linha que começa em 'offset'
bool nasa_ler_registro(FILE *f, off_t offset, char *buf, size_t tam) {
    if (fseeko(f, offset, SEEK_SET) != 0) return false;
    if (!fgets(buf, (int)tam, f)) return false;
    buf[strcspn(buf, "\r\n")] = '\0';
    return buf[0] != '\0';
}
