#ifndef STAGE_H
#define STAGE_H

#include "raylib.h"

/* Limpa o quadro e desenha o sprite centralizado. */
void stage_draw(Texture2D sprite, int width, int height);

/* Fundo do palco: 0 escuro, 1 claro, 2 xadrez. Modo fora disso volta ao escuro. */
void stage_set_background(int modo);
int stage_get_background(void);

/* Alvo no centro do palco: 0 nenhum, 1 manequim (sprites/manequim.png), 2 caixa teste (sprites/teste.png). */
void stage_set_target(int modo);
int stage_get_target(void);
Texture2D stage_get_target_texture(void);

/* Espaço de cor do efeito (H1): 1 = o palco é desenhado em linear (o fundo e o sprite viram linear). */
void stage_set_linear(int linear);

#endif
