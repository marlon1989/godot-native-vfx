/* Auxiliar de tests/test_web.js e tests/wasm_paridade.js (não é um teste): vfx_parse do arquivo dado.
 * 0 = aceito; 1 = recusado (a mensagem do parser vai para stdout); 2 = não leu o arquivo.
 * "--schema": imprime vfx_schema_json() e sai com 0. */
#include <stdio.h>
#include <string.h>
#include "vfx.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#define MAX_TEXT (1 << 20)

int main(int argc, char **argv)
{
    static char text[MAX_TEXT];
    static VfxEffect effect;
    char err[VFX_ERR_LEN];
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY); /* o schema é comparado byte a byte: sem \n -> \r\n */
#endif
    if (argc == 2 && strcmp(argv[1], "--schema") == 0) {
        fputs(vfx_schema_json(), stdout);
        return 0;
    }
    FILE *f = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (!f) return 2;
    size_t n = fread(text, 1, MAX_TEXT - 1, f);
    fclose(f);
    text[n] = '\0';
    if (!vfx_parse(text, &effect, err, sizeof err)) return 0;
    printf("%s\n", err);
    return 1;
}
