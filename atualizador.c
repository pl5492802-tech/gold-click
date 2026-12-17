/* Atualizador do Gold Clicker para Xbox 360 (RGH/JTAG).
   Manifesto e XEX chegam por HTTPS (libcurl + Mbed TLS). O XEX so e trocado
   depois de baixar, conferir tamanho e SHA-256 e receber o comando REABRIR. */
#include <curl/curl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xsdk/xam.h"
#include "atualizador.h"
#include "atualizador_config.h"

#define MANIFEST_MAX 8192
#define URL_MAX 512
#define VERSAO_MAX 32
#define SHA_HEX 65

static pthread_mutex_t mutex_atu = PTHREAD_MUTEX_INITIALIZER;
static int estado_atu = ATU_SEM_REDE;
static float progresso_atu = 0.0f;
static char versao_remota[VERSAO_MAX] = "";
static char url_xex[URL_MAX] = "";
static char sha_esperado[SHA_HEX] = "";
static unsigned long long tamanho_esperado = 0;
static int thread_check_ativa = 0;
static int thread_download_ativa = 0;
static int curl_pronto = 0;

int atualizador_estado(void)
{
    int r;
    pthread_mutex_lock(&mutex_atu);
    r = estado_atu;
    pthread_mutex_unlock(&mutex_atu);
    return r;
}

float atualizador_progresso(void)
{
    float r;
    pthread_mutex_lock(&mutex_atu);
    r = progresso_atu;
    pthread_mutex_unlock(&mutex_atu);
    return r;
}

const char *atualizador_versao(void)
{
    return versao_remota;
}

static int comparar_versoes(const char *a, const char *b)
{
    unsigned long av[3] = {0,0,0}, bv[3] = {0,0,0};
    const char *p = a;
    for (int i=0; i<3 && p && *p; i++) { char *fim; av[i] = strtoul(p, &fim, 10); p = (*fim == '.') ? fim+1 : NULL; }
    p = b;
    for (int i=0; i<3 && p && *p; i++) { char *fim; bv[i] = strtoul(p, &fim, 10); p = (*fim == '.') ? fim+1 : NULL; }
    for (int i=0; i<3; i++) { if (av[i] > bv[i]) return 1; if (av[i] < bv[i]) return -1; }
    return 0;
}

static int json_string(const char *json, const char *chave, char *saida, size_t cap)
{
    char busca[64];
    snprintf(busca, sizeof busca, "\"%s\"", chave);
    const char *p = strstr(json, busca);
    if (!p || !(p = strchr(p + strlen(busca), ':'))) return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p++ != '"') return 0;
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) {
        if (*p == '\\') return 0; /* manifesto gerado pelo workflow nao usa escapes */
        saida[n++] = *p++;
    }
    if (*p != '"') return 0;
    saida[n] = 0;
    return n > 0;
}

static int json_uint64(const char *json, const char *chave, unsigned long long *valor)
{
    char busca[64];
    snprintf(busca, sizeof busca, "\"%s\"", chave);
    const char *p = strstr(json, busca);
    if (!p || !(p = strchr(p + strlen(busca), ':'))) return 0;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p < '0' || *p > '9') return 0;
    *valor = strtoull(p, NULL, 10);
    return *valor > 0;
}

static size_t escrever_memoria(void *dados, size_t tam, size_t qtd, void *ctx)
{
    size_t n = tam * qtd;
    struct { char *p; size_t usado, cap; } *m = ctx;
    if (n > m->cap - m->usado - 1) return 0;
    memcpy(m->p + m->usado, dados, n);
    m->usado += n;
    m->p[m->usado] = 0;
    return n;
}

static CURL *curl_novo(void)
{
    CURL *c = curl_easy_init();
    if (!c) return NULL;
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 8L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 20L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 180L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "GoldClicker360-Updater/1.0");
    curl_easy_setopt(c, CURLOPT_CAINFO, GOLD_CERT_PATH);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    return c;
}

static void *thread_verificar(void *arg)
{
    (void)arg;
    char manifesto[MANIFEST_MAX] = {0};
    struct { char *p; size_t usado, cap; } mem = { manifesto, 0, sizeof manifesto };
    CURL *c = curl_novo();
    int ok = 0;
    if (c) {
        curl_easy_setopt(c, CURLOPT_URL, GOLD_UPDATE_MANIFEST_URL);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, escrever_memoria);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &mem);
        CURLcode rc = curl_easy_perform(c);
        long http = 0;
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &http);
        ok = rc == CURLE_OK && http == 200 && mem.usado > 0;
        curl_easy_cleanup(c);
    }
    if (ok) {
        char url[URL_MAX] = "", versao[VERSAO_MAX] = "", sha[SHA_HEX] = "";
        unsigned long long tamanho = 0;
        ok = json_string(manifesto, "version", versao, sizeof versao) &&
             json_string(manifesto, "url", url, sizeof url) &&
             json_string(manifesto, "sha256", sha, sizeof sha) &&
             json_uint64(manifesto, "size", &tamanho) && strlen(sha) == 64 &&
             strncmp(url, "https://", 8) == 0;
        if (ok) {
            pthread_mutex_lock(&mutex_atu);
            snprintf(versao_remota, sizeof versao_remota, "%s", versao);
            snprintf(url_xex, sizeof url_xex, "%s", url);
            snprintf(sha_esperado, sizeof sha_esperado, "%s", sha);
            tamanho_esperado = tamanho;
            estado_atu = comparar_versoes(versao, GOLD_CLICKER_VERSION) > 0 ? ATU_DISPONIVEL : ATU_ATUALIZADO;
            thread_check_ativa = 0;
            pthread_mutex_unlock(&mutex_atu);
            return NULL;
        }
    }
    pthread_mutex_lock(&mutex_atu);
    estado_atu = ATU_SEM_REDE; /* sem conexao/manifesto: nao bloqueia o jogo */
    thread_check_ativa = 0;
    pthread_mutex_unlock(&mutex_atu);
    return NULL;
}

/* SHA-256 compacto para validar exatamente o arquivo publicado no manifesto. */
typedef struct { uint32_t h[8]; uint64_t bits; unsigned char bloco[64]; size_t usado; } Sha256;
static const uint32_t K256[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
static uint32_t rotr(uint32_t x, unsigned n) { return (x >> n) | (x << (32-n)); }
static void sha_bloco(Sha256 *s, const unsigned char *b)
{
    uint32_t w[64], a,bv,c,d,e,f,g,h;
    for (int i=0;i<16;i++) w[i]=(uint32_t)b[i*4]<<24|(uint32_t)b[i*4+1]<<16|(uint32_t)b[i*4+2]<<8|b[i*4+3];
    for (int i=16;i<64;i++) { uint32_t x=w[i-15], y=w[i-2]; w[i]=w[i-16]+(rotr(x,7)^rotr(x,18)^(x>>3))+w[i-7]+(rotr(y,17)^rotr(y,19)^(y>>10)); }
    a=s->h[0];bv=s->h[1];c=s->h[2];d=s->h[3];e=s->h[4];f=s->h[5];g=s->h[6];h=s->h[7];
    for (int i=0;i<64;i++) { uint32_t t1=h+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^(~e&g))+K256[i]+w[i]; uint32_t t2=(rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&bv)^(a&c)^(bv&c)); h=g;g=f;f=e;e=d+t1;d=c;c=bv;bv=a;a=t1+t2; }
    s->h[0]+=a;s->h[1]+=bv;s->h[2]+=c;s->h[3]+=d;s->h[4]+=e;s->h[5]+=f;s->h[6]+=g;s->h[7]+=h;
}
static void sha_init(Sha256 *s)
{
    static const uint32_t ini[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(s->h,ini,sizeof ini);s->bits=0;s->usado=0;
}
static void sha_add(Sha256 *s,const unsigned char *p,size_t n)
{
    s->bits+=(uint64_t)n*8;
    while(n){size_t k=64-s->usado;if(k>n)k=n;memcpy(s->bloco+s->usado,p,k);s->usado+=k;p+=k;n-=k;if(s->usado==64){sha_bloco(s,s->bloco);s->usado=0;}}
}
static void sha_final(Sha256 *s,unsigned char out[32])
{
    uint64_t bits=s->bits;s->bloco[s->usado++]=0x80;
    if(s->usado>56){while(s->usado<64)s->bloco[s->usado++]=0;sha_bloco(s,s->bloco);s->usado=0;}
    while(s->usado<56)s->bloco[s->usado++]=0;
    for(int i=7;i>=0;i--)s->bloco[s->usado++]=(unsigned char)(bits>>(i*8));
    sha_bloco(s,s->bloco);
    for(int i=0;i<8;i++){out[i*4]=(unsigned char)(s->h[i]>>24);out[i*4+1]=(unsigned char)(s->h[i]>>16);out[i*4+2]=(unsigned char)(s->h[i]>>8);out[i*4+3]=(unsigned char)s->h[i];}
}
static int sha_arquivo(const char *path,char hex[65])
{
    FILE *f=fopen(path,"rb");if(!f)return 0;Sha256 s;sha_init(&s);unsigned char b[4096],out[32];size_t n;
    while((n=fread(b,1,sizeof b,f))>0)sha_add(&s,b,n);
    int ok=!ferror(f);fclose(f);if(!ok)return 0;sha_final(&s,out);
    static const char dig[]="0123456789abcdef";for(int i=0;i<32;i++){hex[i*2]=dig[out[i]>>4];hex[i*2+1]=dig[out[i]&15];}hex[64]=0;return 1;
}

static size_t escrever_arquivo(void *dados,size_t tam,size_t qtd,void *ctx)
{
    FILE *f=ctx;return fwrite(dados,tam,qtd,f)*tam;
}
static int progresso_curl(void *ctx,curl_off_t total,curl_off_t feito,curl_off_t up_total,curl_off_t up_feito)
{
    (void)ctx;(void)up_total;(void)up_feito;
    if(total>0){float p=(float)feito/(float)total;if(p<0)p=0;if(p>1)p=1;pthread_mutex_lock(&mutex_atu);progresso_atu=p;pthread_mutex_unlock(&mutex_atu);}return 0;
}

static void *thread_baixar(void *arg)
{
    (void)arg;
    FILE *f=fopen(GOLD_UPDATE_XEX_PATH,"wb");
    CURL *c=f?curl_novo():NULL;
    int ok=0;
    if(c){
        curl_easy_setopt(c,CURLOPT_URL,url_xex);
        curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,escrever_arquivo);
        curl_easy_setopt(c,CURLOPT_WRITEDATA,f);
        curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
        curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,progresso_curl);
        CURLcode rc=curl_easy_perform(c);long http=0;curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&http);
        ok=rc==CURLE_OK&&http==200;curl_easy_cleanup(c);
    }
    if(f){if(fclose(f)!=0)ok=0;}else ok=0;
    if(ok){
        FILE *vf=fopen(GOLD_UPDATE_XEX_PATH,"rb");unsigned long long n=0;
        if(vf){if(fseek(vf,0,SEEK_END)==0){long z=ftell(vf);if(z>0)n=(unsigned long long)z;}fclose(vf);}
        char sha[SHA_HEX]="";
        ok=n==tamanho_esperado&&sha_arquivo(GOLD_UPDATE_XEX_PATH,sha)&&strcmp(sha,sha_esperado)==0;
    }
    if(!ok)remove(GOLD_UPDATE_XEX_PATH);
    pthread_mutex_lock(&mutex_atu);
    estado_atu=ok?ATU_PRONTO:ATU_ERRO_DOWNLOAD;
    progresso_atu=ok?1.0f:0.0f;
    thread_download_ativa=0;
    pthread_mutex_unlock(&mutex_atu);
    return NULL;
}

void atualizador_iniciar(void)
{
    if(!curl_pronto){curl_global_init(CURL_GLOBAL_DEFAULT);curl_pronto=1;}
    pthread_mutex_lock(&mutex_atu);
    if(thread_check_ativa){pthread_mutex_unlock(&mutex_atu);return;}
    thread_check_ativa=1;estado_atu=ATU_VERIFICANDO;
    pthread_mutex_unlock(&mutex_atu);
    pthread_t t;
    if(pthread_create(&t,NULL,thread_verificar,NULL)==0)pthread_detach(t);
    else{pthread_mutex_lock(&mutex_atu);thread_check_ativa=0;estado_atu=ATU_SEM_REDE;pthread_mutex_unlock(&mutex_atu);}
}

int atualizador_baixar(void)
{
    pthread_mutex_lock(&mutex_atu);
    if(estado_atu!=ATU_DISPONIVEL||thread_download_ativa){pthread_mutex_unlock(&mutex_atu);return 0;}
    thread_download_ativa=1;estado_atu=ATU_BAIXANDO;progresso_atu=0;
    pthread_mutex_unlock(&mutex_atu);
    pthread_t t;
    if(pthread_create(&t,NULL,thread_baixar,NULL)==0){pthread_detach(t);return 1;}
    pthread_mutex_lock(&mutex_atu);thread_download_ativa=0;estado_atu=ATU_ERRO_DOWNLOAD;pthread_mutex_unlock(&mutex_atu);return 0;
}

static int copiar_arquivo(const char *origem, const char *destino)
{
    FILE *a=fopen(origem,"rb");
    if(!a)return 0;
    FILE *b=fopen(destino,"wb");
    if(!b){fclose(a);return 0;}
    static unsigned char bloco[256 * 1024];size_t n;int ok=1;
    while((n=fread(bloco,1,sizeof bloco,a))>0)if(fwrite(bloco,1,n,b)!=n){ok=0;break;}
    if(ferror(a))ok=0;
    if(fclose(a)!=0)ok=0;
    if(fclose(b)!=0)ok=0;
    return ok;
}

static void restaurar_backup(void)
{
    remove(GOLD_GAME_XEX_PATH);
    rename(GOLD_OLD_XEX_PATH,GOLD_GAME_XEX_PATH);
}

int atualizador_reabrir(void)
{
    FILE *f;
    remove(GOLD_OLD_XEX_PATH);
    remove(GOLD_PENDING_PATH);
    /* Copia o atual para backup, sem mover o arquivo que ainda esta em execucao. */
    if(!copiar_arquivo(GOLD_GAME_XEX_PATH,GOLD_OLD_XEX_PATH))goto falhou;
    /* O SDK permite substituir o XEX em execucao; se rename nao substituir no
       filesystem usado, tenta remover o destino depois que o backup esta seguro. */
    if(rename(GOLD_UPDATE_XEX_PATH,GOLD_GAME_XEX_PATH)!=0){
        if(remove(GOLD_GAME_XEX_PATH)!=0 || rename(GOLD_UPDATE_XEX_PATH,GOLD_GAME_XEX_PATH)!=0)goto restaurar;
    }
    f=fopen(GOLD_PENDING_PATH,"wb");
    if(!f)goto restaurar;
    fprintf(f,"%s\n",versao_remota);
    if(fclose(f)!=0){remove(GOLD_PENDING_PATH);goto restaurar;}
    /* O XEX novo inicia pelo caminho fixo. O processo novo apaga o backup no boot. */
    if(xsdk_launch(GOLD_GAME_XEX_PATH,NULL,0)<0){remove(GOLD_PENDING_PATH);goto restaurar;}
    return 1;
restaurar:
    restaurar_backup();
falhou:
    pthread_mutex_lock(&mutex_atu);estado_atu=ATU_ERRO_DOWNLOAD;pthread_mutex_unlock(&mutex_atu);
    return 0;
}

int atualizador_limpar_pos_instalacao(void)
{
    FILE *f=fopen(GOLD_PENDING_PATH,"rb");
    if(!f)return 0;
    char versao_instalada[VERSAO_MAX]="";
    if(!fgets(versao_instalada,sizeof versao_instalada,f)){fclose(f);return 0;}
    fclose(f);
    versao_instalada[strcspn(versao_instalada,"\r\n")]=0;
    if(strcmp(versao_instalada,GOLD_CLICKER_VERSION)!=0){
        /* O arquivo iniciado nao bate com a versao esperada: volta ao backup. */
        remove(GOLD_GAME_XEX_PATH);
        if(rename(GOLD_OLD_XEX_PATH,GOLD_GAME_XEX_PATH)==0){
            remove(GOLD_PENDING_PATH);
            xsdk_launch(GOLD_GAME_XEX_PATH,NULL,0);
        }
        return 0;
    }
    /* Chegamos aqui executando a versao nova: agora e seguro apagar o antigo. */
    if(remove(GOLD_OLD_XEX_PATH)!=0)return 0;
    remove(GOLD_UPDATE_XEX_PATH);
    remove(GOLD_PENDING_PATH);
    return 1;
}
