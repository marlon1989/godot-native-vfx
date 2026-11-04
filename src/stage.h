#ifndef STAGE_H
#define STAGE_H

#include "raylib.h"

/* Limpa o quadro e desenha o sprite centralizado. */
void stage_draw(Texture2D sprite, int width, int height);

/* Fundo do palco: 0 escuro, 1 claro, 2 xadrez. Modo fora disso volta ao escuro. */
void stage_set_background(int modo);
int stage_get_background(void);

/* Espaço de cor do efeito (H1): 1 = o palco é desenhado em linear (o fundo e o sprite viram linear). */
void stage_set_linear(int linear);

#endif
