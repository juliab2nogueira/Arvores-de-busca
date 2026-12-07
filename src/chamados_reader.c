#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "../include/reader.h"

//tamanho maximo de uma linha lida do arquivo
#define TAM_LINHA   8192
//maximo de campos que uma linha pode ter
#define MAX_CAMPOS  64
//quantidade de campos que a base de chamados usa
#define N_CAMPOS    8
//linhas extras aceitas quando um campo entre aspas tem quebra de linha dentro
#define MAX_CONT    5

//guarda o cabecalho do arquivo de chamados
static char g_cabecalho_chamados[TAM_LINHA] = "";

//conta quantas aspas existem no texto
static int contar_aspas(const char *s) {
    int n = 0;
    for (; *s; s++)
        if (*s == '"') n++;
    return n;
}

//le um registro, se houver aspas abertas junta as proximas linhas ate fechar
static bool ler_registro(FILE *f, char *buf, size_t tam) {
    if (!fgets(buf, (int)tam, f)) return false;
    //numero par de aspas significa que o registro esta completo
    if (contar_aspas(buf) % 2 == 0) return true;

    //numero impar de aspas, o campo continua na linha de baixo
    long pos = ftell(f);
    size_t len = strlen(buf);
    for (int i = 0; i < MAX_CONT && len + 1 < tam; i++) {
        if (!fgets(buf + len, (int)(tam - len), f)) break;
        len = strlen(buf);
        if (contar_aspas(buf) % 2 == 0) return true;
    }
    //aspas sozinha, desiste de juntar e fica so com a primeira linha
    if (pos >= 0) {
        fseek(f, pos, SEEK_SET);
        size_t k = 0;
        while (buf[k] && buf[k] != '\n') k++;
        if (buf[k] == '\n') buf[k + 1] = '\0';
    }
    return true;
}

//limpa um campo tirando espacos das pontas e as aspas que o envolvem
static char *limpar_campo(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    //se o campo comeca e termina com aspas, remove as duas
    if (n >= 2 && s[0] == '"' && s[n - 1] == '"') {
        s[n - 1] = '\0';
        s++;
        while (*s && isspace((unsigned char)*s)) s++;
        n = strlen(s);
        while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    }
    return s;
}

//divide a linha em campos pelo separador, ignora o separador que esta dentro de aspas e mantem os campos vazios
static int dividir_campos(char *linha, char delim, char *campos[], int max) {
    int n = 0;
    char *p = linha;
    for (;;) {
        char *ini = p;
        bool aspas = false;
        //anda ate o proximo separador, aspas viram um interruptor que liga e desliga
        while (*p && (aspas || *p != delim)) {
            if (*p == '"') aspas = !aspas;
            p++;
        }
        if (n < max) campos[n++] = ini;
        if (*p == '\0') break;
        //troca o separador por fim de texto para cortar o campo
        *p++ = '\0';
    }
    for (int i = 0; i < n; i++) campos[i] = limpar_campo(campos[i]);
    return n;
}

//percussão do arquivo com offsets

//percorre o arquivo um registro por vez e chama a funcao f com o offset e os campos de cada registro valido
bool chamados_varrer_registros(const char *caminho, long limite, REG_VISITOR f, void *ctx) {
    FILE *file = fopen(caminho, "r");
    if (!file) {
        perror("Erro ao abrir arquivo de chamados");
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
    snprintf(g_cabecalho_chamados, sizeof(g_cabecalho_chamados), "%s", cab);

    //descobre o separador do arquivo contando virgulas e pontos e virgulas no cabecalho
    int n_pv = 0, n_vg = 0;
    for (const char *c = g_cabecalho_chamados; *c; c++) {
        if (*c == ';') n_pv++;
        else if (*c == ',') n_vg++;
    }
    char delim = (n_vg > n_pv) ? ',' : ';';

    long lidos = 0;
    bool ok = true;
    for (;;) {
        //para quando atingir o limite pedido
        if (limite > 0 && lidos >= limite) break;

        //guarda a posicao onde o registro comeca, antes de ler
        off_t offset = ftello(file);
        if (!ler_registro(file, linha, sizeof(linha))) break;

        //tira o fim de linha e ignora linhas vazias
        size_t len = strlen(linha);
        while (len > 0 && (linha[len - 1] == '\n' || linha[len - 1] == '\r')) linha[--len] = '\0';
        if (len == 0) continue;

        //quebras de linha que sobraram dentro de campos viram espaco
        for (char *c = linha; *c; c++)
            if (*c == '\n' || *c == '\r') *c = ' ';

        //divide a linha em campos e ignora registros sem o primeiro campo
        char *campos[MAX_CAMPOS];
        int n = dividir_campos(linha, delim, campos, MAX_CAMPOS);
        if (n < 1 || campos[0][0] == '\0') continue;

        //os 8 campos em ordem sao solicitacao, atividade, abertura, sla, fechamento, grupo, situacao e unidade
        char *v[N_CAMPOS];
        char atividade_junta[512];
        //campos que faltarem ficam vazios
        for (int i = 0; i < N_CAMPOS; i++) v[i] = (char *)"";

        if (n <= N_CAMPOS) {
            for (int i = 0; i < n; i++) v[i] = campos[i];
        } else {
            //campos demais, a atividade tinha separador sem aspas, entao junta os do meio e os 6 ultimos sao fixos
            v[0] = campos[0];
            atividade_junta[0] = '\0';
            for (int i = 1; i <= n - 7; i++) {
                size_t usado = strlen(atividade_junta);
                snprintf(atividade_junta + usado, sizeof atividade_junta - usado, "%s%s",
                         i > 1 ? ";" : "", campos[i]);
            }
            v[1] = atividade_junta;
            for (int i = 0; i < 6; i++) v[2 + i] = campos[n - 6 + i];
        }

        lidos++;
        //entrega o registro para quem pediu, se ela devolver false a leitura para
        if (!f(offset, v, N_CAMPOS, ctx)) { ok = false; break; }
    }

    fclose(file);
    return ok;
}

//vai direto ao offset e le o registro que comeca ali, mesmo que ele tenha quebra de linha dentro de aspas
bool chamados_ler_registro(FILE *f, off_t offset, char *buf, size_t tam) {
    if (fseeko(f, offset, SEEK_SET) != 0) return false;
    if (!ler_registro(f, buf, tam)) return false;
    //tira o fim de linha do final
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) buf[--len] = '\0';
    return len > 0;
}