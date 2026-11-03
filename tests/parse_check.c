/* Auxiliar de tests/test_web.js (não é um teste): vfx_parse do arquivo dado.
 * 0 = aceito; 1 = recusado (a mensagem do parser vai para stdout); 2 = não leu o arquivo. */
#include <stdio.h>
#include "vfx.h"

#define MAX_TEXT (1 << 20)

int main(int argc, char **argv)
{
    static char text[MAX_TEXT];
    static VfxEffect effect;
    char err[VFX_ERR_LEN];
    FILE *f = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (!f) return 2;
    size_t n = fread(text, 1, MAX_TEXT - 1, f);
    fclose(f);
    text[n] = '\0';
    if (!vfx_parse(text, &effect, err, sizeof err)) return 0;
    printf("%s\n", err);
    return 1;
}
