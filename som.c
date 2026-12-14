#include <math.h>
#include <stdint.h>
#include "som.h"
#include "musica.h"
#include "game.h"
#include "xsdk/audio.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/thread.h"

#define NVOZ 24
typedef struct { float fase, passo, vol, queda; int espera; } Voz;

static Voz vozes[NVOZ];               /* so a thread de audio mexe */
static volatile unsigned pedidos;     /* o jogo pede, a thread de audio atende */
static HANDLE alimentador;
static int pvoz;
static unsigned moedas;

static void nota(float hz, float vol, float duracao, float atraso)
{
    Voz *v = &vozes[pvoz++ % NVOZ];
    v->fase = 0;
    v->passo = 6.2831853f * hz / XSDK_AUDIO_RATE_HZ;
    v->vol = vol;
    v->queda = expf(-5.0f / (duracao * XSDK_AUDIO_RATE_HZ));
    v->espera = (int)(atraso * XSDK_AUDIO_RATE_HZ);
}

static void atender(unsigned ev)
{
    if (ev & EV_CLIQUE) {             /* moeda: duas parciais, com leve variacao de tom */
        float f = 659.0f * (1.0f + (float)(moedas++ % 5) * 0.02f);   /* grave, curto e macio */
        nota(f, 0.08f, 0.06f, 0);
        nota(f * 2.0f, 0.02f, 0.04f, 0.008f);
    }
    if (ev & EV_CRITICO) { nota(1047, 0.18f, 0.25f, 0); nota(2093, 0.14f, 0.35f, 0.05f); }
    if (ev & EV_COMPRA) { nota(784, 0.18f, 0.18f, 0); nota(1175, 0.18f, 0.28f, 0.07f); }
    if (ev & EV_NEGADO) { nota(196, 0.18f, 0.12f, 0); nota(165, 0.18f, 0.16f, 0.09f); }
    if (ev & EV_CONQUISTA) {
        nota(784, 0.16f, 0.3f, 0); nota(988, 0.16f, 0.3f, 0.1f);
        nota(1175, 0.16f, 0.3f, 0.2f); nota(1568, 0.18f, 0.6f, 0.3f);
    }
    if (ev & EV_MISSAO) { nota(1047, 0.14f, 0.25f, 0); nota(1397, 0.14f, 0.25f, 0.09f); nota(1760, 0.16f, 0.45f, 0.18f); }
    if (ev & EV_PEPITA_SURGIU) { nota(2093, 0.10f, 0.4f, 0); nota(2637, 0.10f, 0.5f, 0.12f); }
    if (ev & EV_PEPITA)
        for (int i = 0; i < 6; i++) nota(1047.0f + 262.0f * i, 0.13f, 0.3f, 0.05f * i);
    if (ev & EV_PRESTIGIO)
        for (int i = 0; i < 8; i++) nota(523.0f * (1.0f + i * 0.25f), 0.15f, 0.8f, 0.11f * i);
}

static uint32_t alimentar(void *contexto)
{
    (void)contexto;
    static float mono[XSDK_AUDIO_FRAME_SAMPLES];
    for (;;) {
        float *quadro;
        NTSTATUS st = xsdk_audio_next_frame(100, &quadro);
        if (st == STATUS_IO_TIMEOUT) continue;
        if (st != STATUS_SUCCESS) return 0;          /* audio fechado */
        atender(__atomic_exchange_n(&pedidos, 0, __ATOMIC_ACQ_REL));
        for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) mono[i] = 0;
        for (int k = 0; k < NVOZ; k++) {
            Voz *v = &vozes[k];
            if (v->vol < 0.001f) continue;
            for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) {
                if (v->espera > 0) { v->espera--; continue; }
                mono[i] += sinf(v->fase) * v->vol;
                v->fase += v->passo;
                if (v->fase > 6.2831853f) v->fase -= 6.2831853f;
                v->vol *= v->queda;
            }
        }
        musica_mixar(mono, XSDK_AUDIO_FRAME_SAMPLES);
        for (int c = 0; c < XSDK_AUDIO_CHANNELS; c++) {
            int frente = c == XSDK_AUDIO_FRONT_LEFT || c == XSDK_AUDIO_FRONT_RIGHT;
            for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) {
                float a = mono[i] > 1 ? 1 : mono[i] < -1 ? -1 : mono[i];
                quadro[c * XSDK_AUDIO_FRAME_SAMPLES + i] = frente ? a : 0.0f;
            }
        }
        xsdk_audio_queue_frame();
    }
}

void som_tocar(unsigned eventos)
{
    if (eventos) __atomic_fetch_or(&pedidos, eventos, __ATOMIC_ACQ_REL);
}

void som_abrir(void)
{
    if (!NT_SUCCESS(xsdk_audio_open(0))) {
        xsdk_log_write("som: nao abriu o audio");
        return;
    }
    musica_iniciar(XSDK_AUDIO_RATE_HZ);
    if (!NT_SUCCESS(xsdk_thread_create_on(&alimentador, 64 * 1024, alimentar, 0, 4))) {
        xsdk_log_write("som: nao criou a thread");
        alimentador = 0;
        (void)xsdk_audio_close();
    }
}

void som_musica(int ligada)
{
    musica_ligar(ligada);
}

void som_fechar(void)
{
    if (!alimentador) return;
    (void)xsdk_audio_close();
    const int64_t limite = -50000000;                /* 5 segundos */
    (void)NtWaitForSingleObjectEx(alimentador, USER_MODE, 0, &limite);
    (void)NtClose(alimentador);
    alimentador = 0;
}
