/* Gold Clicker para Xbox 360 (RGH/JTAG), feito com o xsdk: controle, salvamento e laco principal. */
#include <stdio.h>
#include <time.h>
#include "app.h"
#include "gfx_xbox.h"
#include "som.h"
#include "rede.h"
#include "atualizador.h"
#include "xsdk/xam.h"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"

static const char *const caminhos[3][2] = {
    { "game:\\goldclicker_1.sav", "game:\\goldclicker_1.bak" },
    { "game:\\goldclicker_2.sav", "game:\\goldclicker_2.bak" },
    { "game:\\goldclicker_3.sav", "game:\\goldclicker_3.bak" }
};
/* save da versao antiga (um unico arquivo): vira o Save 1 se o Save 1 ainda nao existe */
static const char *const antigo[2] = { "game:\\goldclicker.sav", "game:\\goldclicker.bak" };
static App app;
static int slot_ativo = -1;

static int carregar_de(const char *const *lista, int slot, Jogo *saida)
{
    int achou = 0;
    for (int i = 0; i < 2; i++) {
        FILE *f = fopen(lista[i], "rb");
        if (!f) continue;
        uint8_t b[SAVE_TAM + 1];
        size_t n = fread(b, 1, sizeof b, f);
        fclose(f);
        Jogo lido;
        jogo_novo(&lido, (uint32_t)(slot + 1) * 0x12345u);
        if (jogo_carregar(&lido, b, (int)n) && (!achou || lido.segundos > saida->segundos)) {
            *saida = lido;
            achou = 1;
        }
    }
    return achou;
}

static int carregar(int slot, Jogo *saida)
{
    if (slot < 0 || slot >= 3) return 0;
    if (carregar_de(caminhos[slot], slot, saida)) return 1;
    return slot == 0 && carregar_de(antigo, slot, saida);   /* migra o save antigo para o Save 1 */
}

static int escrever(const char *caminho, const uint8_t b[SAVE_TAM])
{
    FILE *f = fopen(caminho, "wb");
    if (!f) return 0;
    size_t n = fwrite(b, 1, SAVE_TAM, f);
    return fclose(f) == 0 && n == SAVE_TAM;
}

static int64_t hora(void)
{
    time_t t = time(NULL);
    return t == (time_t)-1 ? 0 : (int64_t)t;
}

static int gravar(void)
{
    if (slot_ativo < 0 || slot_ativo >= 3) return 1;
    uint8_t b[SAVE_TAM];
    jogo_marcar_hora(&app.j, hora());
    jogo_serializar(&app.j, b);
    int ok = escrever(caminhos[slot_ativo][0], b);
    ok |= escrever(caminhos[slot_ativo][1], b);
    if (!ok) xsdk_log_write("gold: nao conseguiu salvar");
    app_slot_info(&app, slot_ativo, &app.j, 1);
    return ok;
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

/* tela preta limpa: o primeiro resolve limpa a EDRAM, o segundo copia o preto */
static void tela_preta(uint32_t largura, uint32_t altura)
{
    for (int i = 0; i < 2; i++) {
        uint32_t endereco;
        if (!NT_SUCCESS(xsdk_present_begin(&endereco, 5000))) return;
        xsdk_gpu_set_target(largura, altura);
        xsdk_gpu_resolve(endereco, largura, altura, 0xFF000000);
        xsdk_gpu_resolve(endereco, largura, altura, 0xFF000000);
        xsdk_present_end();
    }
    (void)xsdk_gpu_wait(xsdk_gpu_fence(), 1000);
}

int main(void)
{
    uint32_t largura = 0, altura = 0;
    if (!NT_SUCCESS(xsdk_gpu_open())) return 1;
    if (!NT_SUCCESS(xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &largura, &altura))) return 1;
    tela_preta(largura, altura);
    if (!gfx_abrir()) {
        xsdk_log_write("gold: falha ao carregar os graficos");
        return 1;
    }
    int acabou_de_atualizar = atualizador_limpar_pos_instalacao();
    app_iniciar(&app, (uint32_t)xsdk_gpu_clock() | 1u);
    if (acabou_de_atualizar) {
        app.intro_t = 0;          /* reabre direto no lobby, sem a abertura */
        app.lobby = 1;
        app.lobby_sel = 0;
        snprintf(app.aviso, sizeof app.aviso, "%s", "JOGO ATUALIZADO!");
        snprintf(app.aviso2, sizeof app.aviso2, "%s", "Voce esta usando a nova versao.");
        app.aviso_t = 5.0f;
    }
    atualizador_iniciar();
    for (int i = 0; i < 3; i++) {
        Jogo salvo;
        jogo_novo(&salvo, (uint32_t)(i + 1) * 0x12345u);
        int existe = carregar(i, &salvo);
        app_slot_info(&app, i, &salvo, existe);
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
        if (app.update_reabrir) {
            app.update_reabrir = 0;
            if (slot_ativo >= 0) gravar(); /* preserva o save antes de reiniciar */
            vibrar(0);
            som_fechar();             /* para o audio antes de trocar de XEX */
            tela_preta(largura, altura);
            if (!atualizador_reabrir()) {
                som_abrir();
                app.update_oculto = 0;
                xsdk_log_write("gold: falha ao trocar o XEX; backup preservado quando possivel");
            }
        }
        if (app.slot_pedido) {
            int escolhido = app.slot_pedido - 1;
            app.slot_pedido = 0;
            Jogo salvo;
            jogo_novo(&salvo, (uint32_t)(escolhido + 1) * 0x12345u);
            int existe = carregar(escolhido, &salvo);
            slot_ativo = escolhido;
            app_slot_ativar(&app, escolhido, &salvo, existe);
            if (existe) {
                Retorno volta;
                char dbg[160];
                int64_t agora_h = hora(), visto_h = app.j.visto;
                int pagou = jogo_retorno(&app.j, agora_h, &volta);
                snprintf(dbg, sizeof dbg, "gold: offline hora=%lld visto=%lld pagou=%d fora=%.0f ouro=%.0f",
                         (long long)agora_h, (long long)visto_h, pagou, volta.segundos, volta.ouro);
                xsdk_log_write(dbg);
                if (pagou) app_voltou(&app, &volta);
            }
        }

        /* ranking mundial: a rede trabalha numa thread, aqui so pede e recolhe */
        if (app.rank_pedir) {
            app.rank_pedir = 0;
            uint32_t u;
            char gt[XSDK_XAM_GAMERTAG_BYTES] = { 0 };
            if (xsdk_xam_signed_in_user(&u, gt) != ERROR_SUCCESS) gt[0] = 0;
            snprintf(app.rank_eu, sizeof app.rank_eu, "%s", gt);
            for (char *c = app.rank_eu; *c; c++) if (*c == ' ') *c = '_';
            rede_ranking_pedir(gt[0] ? gt : NULL, app.rank_todos, app.rank_mundo);
        }
        rede_ranking_pegar(&app);

        if (app.j.efeitos) som_tocar(app.eventos);
        som_musica(app.j.musica);
        if (app.eventos & (EV_CRITICO | EV_PEPITA | EV_PRESTIGIO)) vibrando = 0.18f;
        vibrando -= dt;
        vibrar(app.j.vibracao && vibrando > 0 && !app.pausa ? 26000 : 0);

        sem_gravar += dt;
        if (app.gravar || (slot_ativo >= 0 && sem_gravar >= 20.0f)) {
            if (slot_ativo >= 0) app_salvo(&app, gravar());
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
