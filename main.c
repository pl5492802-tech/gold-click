/* Gold Clicker para Xbox 360 (RGH/JTAG), feito com o xsdk: controle, salvamento e laco principal. */
#include <stdio.h>
#include "app.h"
#include "gfx_xbox.h"
#include "som.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

static const char *const caminhos[] = { "game:\\goldclicker.sav", "\\Device\\Harddisk0\\Partition1\\goldclicker.sav" };
static App app;

static void carregar(void)
{
    for (unsigned i = 0; i < 2; i++) {
        FILE *f = fopen(caminhos[i], "rb");
        if (!f) continue;
        uint8_t b[SAVE_TAM + 1];
        size_t n = fread(b, 1, sizeof b, f);
        fclose(f);
        if (jogo_carregar(&app.j, b, (int)n)) return;
    }
}

static void gravar(void)
{
    uint8_t b[SAVE_TAM];
    jogo_serializar(&app.j, b);
    for (unsigned i = 0; i < 2; i++) {
        FILE *f = fopen(caminhos[i], "wb");
        if (!f) continue;
        size_t n = fwrite(b, 1, sizeof b, f);
        if (fclose(f) == 0 && n == sizeof b) return;
    }
    xsdk_log_write("gold: nao conseguiu salvar");
}

/* botoes do controle 1 no formato do jogo; o direcional analogico vale como o digital */
static unsigned ler(int *gatilho)
{
    INPUT_STATE c = { 0 };
    if (XamInputGetState(0, 0, &c) != ERROR_SUCCESS) { *gatilho = 0; return 0; }
    static const struct { uint16_t de; unsigned para; } mapa[] = {
        { INPUT_GAMEPAD_A, C_A }, { INPUT_GAMEPAD_B, C_B }, { INPUT_GAMEPAD_X, C_X }, { INPUT_GAMEPAD_Y, C_Y },
        { INPUT_GAMEPAD_LEFT_SHOULDER, C_LB }, { INPUT_GAMEPAD_RIGHT_SHOULDER, C_RB },
        { INPUT_GAMEPAD_START, C_START }, { INPUT_GAMEPAD_DPAD_UP, C_CIMA }, { INPUT_GAMEPAD_DPAD_DOWN, C_BAIXO },
        { INPUT_GAMEPAD_DPAD_LEFT, C_ESQ }, { INPUT_GAMEPAD_DPAD_RIGHT, C_DIR } };
    unsigned b = 0;
    for (unsigned i = 0; i < sizeof mapa / sizeof *mapa; i++)
        if (c.gamepad.buttons & mapa[i].de) b |= mapa[i].para;
    int x = c.gamepad.thumb_lx, y = c.gamepad.thumb_ly;
    if (x * (x < 0 ? -1 : 1) > y * (y < 0 ? -1 : 1)) y = 0; else x = 0;
    if (y > 16000) b |= C_CIMA;
    if (y < -16000) b |= C_BAIXO;
    if (x > 16000) b |= C_DIR;
    if (x < -16000) b |= C_ESQ;
    /* gatilho com folga, para um clique por apertada */
    if (c.gamepad.right_trigger > 120) *gatilho = 1;
    else if (c.gamepad.right_trigger < 60) *gatilho = 0;
    if (*gatilho) b |= C_RT;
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
    carregar();
    som_abrir();

    unsigned antes = ~0u;
    int gatilho = 0;
    uint32_t vb_antes = 0;
    float vibrando = 0, sem_gravar = 0;
    while (!app.sair) {
        /* o tempo anda pelos vblanks: um quadro atrasado nao atrasa o ouro */
        XsdkPresentStats st;
        xsdk_present_stats(&st);
        uint32_t passados = st.vblanks - vb_antes;
        vb_antes = st.vblanks;
        float dt = (passados < 1 || passados > 300 ? 1 : passados) / 60.0f;

        unsigned agora = ler(&gatilho);
        unsigned novo = agora & ~antes;
        antes = agora;
        app_passo(&app, agora, novo, dt);

        if (app.j.efeitos) som_tocar(app.eventos);
        if (app.eventos & (EV_CRITICO | EV_PEPITA | EV_PRESTIGIO)) vibrando = 0.18f;
        vibrando -= dt;
        vibrar(app.j.vibracao && vibrando > 0 && !app.pausa ? 26000 : 0);

        sem_gravar += dt;
        if (app.gravar || sem_gravar >= 20.0f) {
            gravar();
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
