#define MUSICA_TESTE
#include <stdio.h>
#include <stdlib.h>
#include "musica.c"
/* uso: teste_musica faixa voltas saida.raw  -> imprime o pico da ultima volta */
int main(int argc, char **argv)
{
    int f = atoi(argv[1]); int voltas = atoi(argv[2]);
    musica_iniciar(48000); musica_ligar(1); musica_faixa(f); musica_travada = 1;
    long por_volta = (long)(FAIXAS[f].passos * spp + 0.5);
    float frame[256]; FILE *o = fopen(argv[3], "wb"); float pico = 0;
    for (int v = 0; v < voltas; v++) {
        long feito = 0;
        while (feito < por_volta) {
            for (int i = 0; i < 256; i++) frame[i] = 0;
            musica_mixar(frame, 256); feito += 256;
            if (v == voltas - 1) { fwrite(frame, 4, 256, o); for (int i = 0; i < 256; i++) { float a = fabsf(frame[i]); if (a > pico) pico = a; } }
            if (v == 0) fade = 1;
        }
    }
    fclose(o);
    printf("%d %.5f\n", f, pico);
    return 0;
}
