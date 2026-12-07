#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../include/indice.h"
#include "../include/binio.h"
#include "../include/utf8.h"
#include "../include/tempo.h"

//formato do arquivo de indice, binario, com os numeros gravados do byte menor para o maior, depois vem o tipo da arvore e o tipo da chave, depois o nome da coluna, o nome do reader e o nome do arquivo de dados, depois o tamanho e a impressao digital do arquivo de dados,depois quantos registros foram lidos, quantos foram indexados e quantos nos a arvore tem
//por fim os nos em pre-ordem, cada no tem a chave, a lista de offsets, a altura (so na AVL) ou a cor (so na rubro-negra) e um byte dizendo quais filhos existem como a forma da arvore, as alturas e as cores sao gravadas, o carregamento refaz a mesma arvore sem inserir de novo nenhum ponteiro de memoria e gravado
#define MAGIA "SCC202IX"
//versao do formato, serve para recusar arquivos de um formato antigo
#define VERSAO 1u
//quantidade de bytes lidos do comeco e do fim do arquivo para calcular a impressao digital
#define AMOSTRA (64 * 1024)

//transforma um texto em chave, para texto comum converte os acentos para UTF-8 e tira os espacos das pontas
bool indice_chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out) {
    //numeros e bool nao precisam de tratamento extra
    if (tipo != CHAVE_STRING) return chave_de_texto(tipo, texto, out);
    char buf[512], limpo[512];
    //converte de cp1252 para UTF-8 se for preciso
    utf8_normalizar(texto, buf, sizeof buf);
    //pula os espacos do comeco
    const char *ini = buf;
    while (*ini == ' ' || *ini == '\t' || *ini == '\r' || *ini == '\n') ini++;
    //desconta os espacos do final
    size_t n = strlen(ini);
    while (n > 0 && (ini[n - 1] == ' ' || ini[n - 1] == '\t' || ini[n - 1] == '\r' || ini[n - 1] == '\n')) n--;
    memcpy(limpo, ini, n);
    limpo[n] = '\0';
    return chave_de_texto(CHAVE_STRING, limpo, out);
}

//dados que a funcao chamada a cada registro precisa para montar a arvore
typedef struct {
    ARVORE *arv;
    int coluna;
    ChaveTipo tipo_chave;
    CONSTR_STATS *st;
    bool erro;
} CTX_CONSTR;

//chamada pelo leitor a cada registro, pega o valor da coluna escolhida e insere na arvore junto com o offset
static bool visita_registro(off_t offset, char *const *valores, int ncols, void *arg) {
    CTX_CONSTR *c = arg;
    c->st->registros_entrada++;
    //se o registro nao tem essa coluna, segue para o proximo
    if (c->coluna >= ncols) return true;

    CHAVE k;
    //valor ausente ou invalido, o registro nao e indexado
    if (!indice_chave_de_texto(c->tipo_chave, valores[c->coluna], &k))
        return true;

    //mede so o tempo gasto dentro da insercao na arvore
    double t0 = agora_ms();
    int r = arvore_inserir(c->arv, &k, offset);
    c->st->insert_ms += agora_ms() - t0;
    //a arvore guarda uma copia da chave, entao a original pode ser liberada
    chave_liberar(&k);
    if (r != 0) {
        fprintf(stderr, "Memoria insuficiente ao inserir no indice\n");
        c->erro = true;
        //devolver false faz o leitor parar
        return false;
    }
    c->st->registros_indexados++;
    return true;
}

// le o arquivo de dados um registro por vez e monta a arvore, devolve NULL se algo falhar
ARVORE *indice_construir(const DATASET *ds, const char *dados, int coluna, ArvTipo tipo,
                         long limite, CONSTR_STATS *st) {
    ARVORE *arv = arvore_criar(tipo);
    if (!arv) return NULL;
    //zera os contadores antes de comecar
    st->registros_entrada = 0;
    st->registros_indexados = 0;
    st->insert_ms = 0.0;
    CTX_CONSTR c = { arv, coluna, ds->tipos[coluna], st, false };
    //o leitor do dataset chama visita_registro para cada registro
    if (!ds->varrer(dados, limite, visita_registro, &c) || c.erro) {
        arvore_apagar(&arv);
        return NULL;
    }
    return arv;
}

//indentificacao

//calcula um numero que resume uma sequencia de bytes, bytes diferentes dao numeros diferentes
static uint64_t fnv1a(uint64_t h, const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

//calcula o tamanho do arquivo e a impressao digital feita com os primeiros e os ultimos 64 KB
//assim nao precisa ler o arquivo inteiro e ainda percebe se ele foi alterado
bool indice_id_arquivo(const char *dados, uint64_t *tam, uint64_t *hash) {
    FILE *f = fopen(dados, "rb");
    if (!f) return false;
    //vai ate o fim do arquivo para descobrir o tamanho
    if (fseeko(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    off_t fim = ftello(f);
    if (fim < 0) { fclose(f); return false; }

    unsigned char buf[AMOSTRA];
    uint64_t h = 1469598103934665603ull;
    size_t n = (size_t)(fim < AMOSTRA ? fim : AMOSTRA);
    //le o comeco do arquivo
    rewind(f);
    size_t lidos = fread(buf, 1, n, f);
    h = fnv1a(h, buf, lidos);
    //se o arquivo e maior que a amostra, le tambem o final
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

//cria cada pasta do caminho que ainda nao existe
void criar_diretorios_do_caminho(const char *caminho) {
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", caminho);
    //a cada barra, corta o texto ali e cria a pasta ate esse ponto
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            //ignora o erro caso a pasta ja exista
            mkdir(tmp, 0777);
            *p = '/';
        }
    }
}

//grava o indice no arquivo, primeiro o cabecalho com as informacoes e depois os nos da arvore
bool indice_salvar(const char *caminho, const INDICE_META *m, const ARVORE *arv) {
    criar_diretorios_do_caminho(caminho);
    FILE *f = fopen(caminho, "wb");
    if (!f) {
        perror("Erro ao criar arquivo de indice");
        return false;
    }
    //cada gravacao so acontece se a anterior deu certo
    bool ok = fwrite(MAGIA, 1, 8, f) == 8
        && bin_w_u32(f, VERSAO)
        && bin_w_u8(f, (unsigned)m->tipo) && bin_w_u8(f, (unsigned)m->tipo_chave)
        && bin_w_str(f, m->coluna) && bin_w_str(f, m->reader) && bin_w_str(f, m->arquivo_dados)
        && bin_w_u64(f, m->tam_dados) && bin_w_u64(f, m->hash_dados)
        && bin_w_u64(f, m->registros_entrada) && bin_w_u64(f, m->registros_indexados)
        && bin_w_u64(f, (uint64_t)arvore_num_chaves(arv))
        && arvore_salvar(arv, f);
    //o fclose tambem pode falhar
    if (fclose(f) != 0) ok = false;
    if (!ok) fprintf(stderr, "Erro ao gravar o indice '%s'\n", caminho);
    return ok;
}

//copia um texto para dentro de um vetor de tamanho fixo, sem passar do limite
static void copiar(char *dst, size_t tam, const char *src) {
    snprintf(dst, tam, "%s", src);
}

//le o indice do arquivo, devolve NULL se o arquivo nao existir, estiver errado ou corrompido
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

    //le o cabecalho conferindo cada item, a magia e a versao precisam bater e os tipos precisam ser validos
    ok = ok && fread(magia, 1, 8, f) == 8 && memcmp(magia, MAGIA, 8) == 0
        && bin_r_u32(f, &versao) && versao == VERSAO
        && bin_r_u8(f, &tipo) && tipo <= ARV_RUBRO_NEGRA
        && bin_r_u8(f, &tchave) && tchave <= CHAVE_STRING
        && bin_r_str(f, &coluna) && bin_r_str(f, &reader) && bin_r_str(f, &arq)
        && bin_r_u64(f, &ind->meta.tam_dados) && bin_r_u64(f, &ind->meta.hash_dados)
        && bin_r_u64(f, &ind->meta.registros_entrada) && bin_r_u64(f, &ind->meta.registros_indexados)
        && bin_r_u64(f, &n_nos);
    if (ok) {
        //guarda as informacoes lidas e depois reconstroi a arvore com os nos que vem a seguir
        ind->meta.tipo = (ArvTipo)tipo;
        ind->meta.tipo_chave = (ChaveTipo)tchave;
        copiar(ind->meta.coluna, sizeof ind->meta.coluna, coluna);
        copiar(ind->meta.reader, sizeof ind->meta.reader, reader);
        copiar(ind->meta.arquivo_dados, sizeof ind->meta.arquivo_dados, arq);
        ind->arv = arvore_carregar(ind->meta.tipo, ind->meta.tipo_chave, f, n_nos);
        ok = ind->arv != NULL;
    }
    //os textos lidos foram alocados pela leitura e precisam ser liberados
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

//libera o indice da memoria, a arvore e depois a estrutura
void indice_apagar(INDICE **ind) {
    if (!ind || !*ind) return;
    arvore_apagar(&(*ind)->arv);
    free(*ind);
    *ind = NULL;
}

//confere se o indice serve para o reader e o arquivo de dados informados
bool indice_validar(const INDICE *ind, const DATASET *ds, const char *dados) {
    //o indice precisa ter sido criado para a mesma base de dados
    if (strcmp(ind->meta.reader, ds->nome) != 0) {
        fprintf(stderr, "Indice da coluna '%s' foi criado para o reader '%s', nao '%s'\n",
                ind->meta.coluna, ind->meta.reader, ds->nome);
        return false;
    }
    //a coluna precisa existir nessa base e ter o mesmo tipo de chave
    int col = dataset_coluna(ds, ind->meta.coluna);
    if (col < 0 || ds->tipos[col] != ind->meta.tipo_chave) {
        fprintf(stderr, "Indice incompativel com a coluna '%s' do reader '%s'\n", ind->meta.coluna, ds->nome);
        return false;
    }
    //calcula de novo o tamanho e a impressao digital do arquivo de dados
    uint64_t tam, hash;
    if (!indice_id_arquivo(dados, &tam, &hash)) {
        fprintf(stderr, "Nao foi possivel ler o arquivo de dados '%s'\n", dados);
        return false;
    }
    //se forem diferentes dos gravados, o arquivo mudou e os offsets do indice nao valem mais
    if (tam != ind->meta.tam_dados || hash != ind->meta.hash_dados) {
        fprintf(stderr, "Indice da coluna '%s' nao corresponde ao arquivo '%s' (arquivo alterado?): reconstrua o indice\n",
                ind->meta.coluna, dados);
        return false;
    }
    return true;
}