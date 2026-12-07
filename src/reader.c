#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "../include/reader.h"

//tamanho maximo de uma linha lida do arquivo
#define TAM_LINHA  8192
//maximo de colunas que uma linha pode ter
#define MAX_COLS   64

//codigo de cada campo da base de asteroides, na mesma ordem do dataset.c
enum {
    F_DESIG, F_FULLNAME, F_DATE, F_YEAR, F_MONTH, F_DIST, F_VEL, F_MAG, F_DAYS,
    F_PAST, F_FUTURE, F_RISK, F_PANIC_LVL, F_THREAT, F_VERDICT, F_SENTRY,
    F_PROB, F_TORINO, F_PALERMO, F_DIAM, F_TOTAL
};

//nomes dos campos esperados no cabecalho do arquivo csv
static const char *const NOMES_CAMPOS[F_TOTAL] = {
    "asteroid_designation", "asteroid_fullname", "close_approach_date", "year", "month",
    "distance_au", "velocity_km_s", "absolute_magnitude", "days_until_approach",
    "is_past_event", "is_future_event", "risk_score", "panic_level", "threat_category",
    "panic_verdict", "on_sentry_list", "sentry_impact_prob", "sentry_torino_scale",
    "sentry_palermo_scale", "sentry_diameter_km"
};

//guarda o cabecalho lido e o separador do arquivo
static char g_cabecalho[TAM_LINHA] = "";
static char g_delim = ',';

//pega o proximo campo da linha, ignora o separador que esta dentro de aspas e corta a linha no separador
static char *extrair_campo_csv(char **linha_ptr, char delim) {
    if (!linha_ptr || !*linha_ptr) return NULL;

    char *p = *linha_ptr;
    char *inicio = p;
    bool dentro_aspas = false;

    //anda ate achar o separador, aspas ligam e desligam um interruptor
    while (*p != '\0') {
        if (*p == '"') {
            dentro_aspas = !dentro_aspas;
        } else if (*p == delim && !dentro_aspas) {
            //troca o separador por fim de texto e avisa onde comeca o proximo campo
            *p = '\0';
            *linha_ptr = p + 1;
            goto fim;
        }
        p++;
    }
    //nao achou separador, entao este e o ultimo campo da linha
    *linha_ptr = NULL;

fim:
    //tira as aspas que cercam o valor
    if (*inicio == '"') {
        inicio++;
        size_t len = strlen(inicio);
        if (len > 0 && inicio[len - 1] == '"')
            inicio[len - 1] = '\0';
    }
    return inicio;
}

//descobre em qual coluna do arquivo esta cada campo conhecido, devolve quantos foram encontrados
//assim o arquivo pode ter as colunas fora de ordem
static int mapear_colunas(char *cabecalho_copia, int mapa[F_TOTAL]) {
    //-1 significa que o campo ainda nao foi achado
    for (int i = 0; i < F_TOTAL; i++) mapa[i] = -1;

    int encontrados = 0;
    char *ptr = cabecalho_copia;
    for (int col = 0; ptr != NULL && col < MAX_COLS; col++) {
        char *nome = extrair_campo_csv(&ptr, g_delim);
        if (!nome) break;
        //pula espacos do comeco do nome
        while (isspace((unsigned char)*nome)) nome++;
        //compara com os nomes conhecidos e anota a posicao da coluna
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

//prcorre pelos offsets

//percorre o arquivo um registro por vez e chama a funcao f com o offset e os campos de cada registro valido
bool nasa_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx) {
    FILE *file = fopen(caminho, "r");
    if (!file) {
        perror("Erro ao abrir o arquivo de entrada");
        return false;
    }

    //le a primeira linha que e o cabecalho
    char linha[TAM_LINHA];
    if (!fgets(linha, sizeof(linha), file)) {
        fprintf(stderr, "Arquivo de entrada vazio\n");
        fclose(file);
        return false;
    }
    linha[strcspn(linha, "\r\n")] = '\0';

    //pula a marca invisivel que alguns programas colocam no inicio de arquivos UTF-8
    char *cab = linha;
    if ((unsigned char)cab[0] == 0xEF && (unsigned char)cab[1] == 0xBB && (unsigned char)cab[2] == 0xBF)
        cab += 3;
    snprintf(g_cabecalho, sizeof g_cabecalho, "%s", cab);

    //descobre o separador contando pontos e virgulas e virgulas no cabecalho
    int n_pv = 0, n_vg = 0;
    for (const char *c = g_cabecalho; *c; c++) {
        if (*c == ';') n_pv++;
        else if (*c == ',') n_vg++;
    }
    g_delim = (n_pv > n_vg) ? ';' : ',';

    //monta o mapa de colunas, se nenhum nome for reconhecido assume que as colunas ja estao na ordem esperada
    int mapa[F_TOTAL];
    char cab_copia[TAM_LINHA];
    snprintf(cab_copia, sizeof cab_copia, "%s", g_cabecalho);
    if (mapear_colunas(cab_copia, mapa) == 0) {
        for (int i = 0; i < F_TOTAL; i++) mapa[i] = i;
    }

    long lidos = 0;
    bool ok = true;
    for (;;) {
        //para quando atingir o limite pedido
        if (limite > 0 && lidos >= limite) break;

        //guarda a posicao onde o registro comeca, antes de le-lo
        off_t offset = ftello(file);
        if (!fgets(linha, sizeof(linha), file)) break;
        //tira o fim de linha e ignora linhas vazias
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0') continue;

        //separa a linha em campos
        char *valores[MAX_COLS];
        int n_cols = 0;
        char *ptr = linha;
        while (ptr != NULL && n_cols < MAX_COLS) {
            valores[n_cols] = extrair_campo_csv(&ptr, g_delim);
            n_cols++;
        }

        //coloca os campos na ordem padrao, se a coluna nao existir na linha o campo fica vazio
        char *campos[F_TOTAL];
        for (int i = 0; i < F_TOTAL; i++)
            campos[i] = (mapa[i] >= 0 && mapa[i] < n_cols) ? valores[mapa[i]] : (char *)"";

        //registro sem designacao do asteroide e ignorado, mesma regra do projeto 1
        if (campos[F_DESIG][0] == '\0') continue;

        lidos++;
        //entrega o registro para quem pediu, se ela devolver false a leitura para
        if (!f(offset, campos, F_TOTAL, ctx)) { ok = false; break; }
    }

    fclose(file);
    return ok;
}

//vai direto ao offset e le a linha que comeca ali
bool nasa_ler_registro(FILE *f, off_t offset, char *buf, size_t tam) {
    if (fseeko(f, offset, SEEK_SET) != 0) return false;
    if (!fgets(buf, (int)tam, f)) return false;
    //tira o fim de linha do final
    buf[strcspn(buf, "\r\n")] = '\0';
    return buf[0] != '\0';
}