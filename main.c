/* Gold Clicker para Xbox 360 (RGH/JTAG), feito com o xsdk: controle, salvamento e laco principal. */
#include <stdio.h>
#include <time.h>
#include "app.h"
#include "gfx_xbox.h"
#include "som.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

static const char *const caminhos[] = {
    "game:\\goldclicker.sav", "game:\\goldclicker.bak",
    "\\Device\\Harddisk0\\Partition1\\goldclicker.sav", "\\Device\\Harddisk0\\Partition1\\goldclicker.bak" };
#define NCAMINHOS (sizeof caminhos / sizeof *caminhos)
static App app;

/* le todos os arquivos validos e fica com o mais recente (mais tempo de jogo) */
static int carregar(void)
{
    int achou = 0;
    for (unsigned i = 0; i < NCAMINHOS; i++) {
        FILE *f = fopen(caminhos[i], "rb");
        if (!f) continue;
        uint8_t b[SAVE_TAM + 1];
        size_t n = fread(b, 1, sizeof b, f);
        fclose(f);
        Jogo lido = app.j;
        if (jogo_carregar(&lido, b, (int)n) && (!achou || lido.segundos > app.j.segundos)) {
            app.j = lido;
            achou = 1;
        }
    }
    return achou;
}

static int escrever(const char *caminho, const uint8_t b[SAVE_TAM])
{
    FILE *f = fopen(caminho, "wb");
    if (!f) return 0;
    size_t n = fwrite(b, 1, SAVE_TAM, f);
    return fclose(f) == 0 && n == SAVE_TAM;
}

/* hora do console em segundos UTC (0 se nao der para saber) */
static int64_t hora(void)
{
    time_t t = time(NULL);
    return t == (time_t)-1 ? 0 : (int64_t)t;
}

/* grava o arquivo e a copia reserva; se a pasta do jogo nao aceitar, tenta o HD */
static int gravar(void)
{
    uint8_t b[SAVE_TAM];
    jogo_marcar_hora(&app.j, hora());
    jogo_serializar(&app.j, b);
    for (unsigned i = 0; i < NCAMINHOS; i += 2) {
        int ok = escrever(caminhos[i], b);
        ok |= escrever(caminhos[i + 1], b);
        if (ok) return 1;
    }
    xsdk_log_write("gold: nao conseguiu salvar");
    return 0;
}

/* botoes do controle 1 no formato do jogo; o direcional analogico vale como o digital */
static unsigned ler(int gatilho[2])   /* [0] = RT, [1] = LT */
{
    INPUT_STATE c = { 0 };
    if (XamInputGetState(0, 0, &c) != ERROR_SUCCESS) { gatilho[0] = gatilho[1] = 0; return 0; }
    static const struct { uint16_t de; unsigned para; } mapa[] = {
        { INPUT_GAMEPAD_A, C_A }, { INPUT_GAMEPAD_B, C_B }, { INPUT_GAMEPAD_X, C_X }, { INPUT_GAMEPAD_Y, C_Y },
        { INPUT_GAMEPAD_LEFT_SHOULDER, C_LB }, { INPUT_GAMEPAD_RIGHT_SHOULDER, C_RB },
        { INPUT_GAMEPAD_START, C_START }, { INPUT_GAMEPAD_DPAD_UP, C_CIMA }, { INPUT_GAMEPAD_DPAD_DOWN, C_BAIXO },
        { INPUT_GAMEPAD_DPAD_LEFT, C_ESQ }, { INPUT_GAMEPAD_DPAD_RIGHT, C_DIR } };
    unsigned b = 0;
    for (unsigned i = 0; i < sizeof mapa / sizeof *mapa; i++)
        if (c.gamepad.buttons & mapa[i].de) b |= mapa[i].para;
    if (c.gamepad.buttons & 0x0020) b |= C_BACK;   /* BACK: trocar de mundo */
    int x = c.gamepad.thumb_lx, y = c.gamepad.thumb_ly;
    if (x * (x < 0 ? -1 : 1) > y * (y < 0 ? -1 : 1)) y = 0; else x = 0;
    if (y > 16000) b |= C_CIMA;
    if (y < -16000) b |= C_BAIXO;
    if (x > 16000) b |= C_DIR;
    if (x < -16000) b |= C_ESQ;
    /* gatilho com folga, para um clique por apertada */
    if (c.gamepad.right_trigger > 120) gatilho[0] = 1;
    else if (c.gamepad.right_trigger < 60) gatilho[0] = 0;
    if (c.gamepad.left_trigger > 120) gatilho[1] = 1;
    else if (c.gamepad.left_trigger < 60) gatilho[1] = 0;
    if (gatilho[0]) b |= C_RT;
    if (gatilho[1]) b |= C_LT;
    return b;
}

static void vibrar(uint16_t forca)
{
    INPUT_VIBRATION v = { forca, forca };
    XamInputSetState(0, 0, &v);
}

int main(void)
{
    uint32_t largura = 0, altura = 0;
    if (!NT_SUCCESS(xsdk_gpu_open())) return 1;
    if (!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &largura, &altura))) return 1;
    if (!gfx_abrir()) {
        xsdk_log_write("gold: falha ao carregar os graficos");
        return 1;
    }
    app_iniciar(&app, (uint32_t)xsdk_gpu_clock() | 1u);
    if (carregar()) app_carregado(&app);
    {   /* paga o que as maquinas renderam com o console desligado */
        Retorno volta;
        if (jogo_retorno(&app.j, hora(), &volta)) app_voltou(&app, &volta);
    }
    som_abrir();

    unsigned antes = ~0u;
    int gatilho[2] = { 0, 0 };
    XsdkPresentStats inicio;
    xsdk_present_stats(&inicio);
    uint32_t vb_antes = inicio.vblanks;
    float vibrando = 0, sem_gravar = 0;
    while (!app.sair) {
        /* o tempo anda pelos vblanks: um quadro atrasado nao atrasa o ouro */
        XsdkPresentStats st;
        xsdk_present_stats(&st);
        uint32_t passados = st.vblanks - vb_antes;
        vb_antes = st.vblanks;
        float dt = (passados < 1 || passados > 300 ? 1 : passados) / 60.0f;
        if (app.intro_t > 0 && dt > 0.05f) dt = 0.05f;

        unsigned agora = ler(gatilho);
        unsigned novo = agora & ~antes;
        antes = agora;
        app_passo(&app, agora, novo, dt);

        if (app.j.efeitos) som_tocar(app.eventos);
        som_musica(app.j.musica);
        if (app.eventos & (EV_CRITICO | EV_PEPITA | EV_PRESTIGIO)) vibrando = 0.18f;
        vibrando -= dt;
        vibrar(app.j.vibracao && vibrando > 0 && !app.pausa ? 26000 : 0);

        sem_gravar += dt;
        if (app.gravar || sem_gravar >= 20.0f) {
            app_salvo(&app, gravar());
            app.gravar = 0;
            sem_gravar = 0;
        }

        uint32_t endereco;
        if (!NT_SUCCESS(xsdk_present_begin(&endereco, 5000))) break;
        xsdk_gpu_set_target(largura, altura);
        gfx_quadro(largura, altura);
        app_desenhar(&app);
        xsdk_gpu_resolve(endereco, largura, altura, 0xFF000000);
        xsdk_present_end();
    }
    gravar();
    vibrar(0);
    som_fechar();
    xsdk_present_close();
    xsdk_gpu_close();
    return 0;
}
