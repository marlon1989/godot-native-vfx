# Lote 3: Paridade de `color_ramp` HDR (`use_hdr = true`) em `trail3d`

## 1. Contexto e Objetivo
- **Workstream:** `paridade-trail3d-hdr-v020`
- **Rota:** `gpu-cor` / `critico` — Maker `GPT-6.2 Astra (xhigh)` (`systems_critical_coder`); Checker `GPT-6.2 Astra (xhigh)` (`gate_judge_auditor`, `-s read-only`, `-MakerEng 65`) via `tools/dispatch.ps1`.
- **Oráculo de Referência:** Godot `4.7.2-stable` sem cenário (`RunProjFly.gd`, `640×360`, 60 fps, fundo `(24, 24, 32)`), mais prova controlada `ProbeHDRQuad.gd`.
- **Aferição do Modelo do Godot `4.7.2` (`ProbeHDRQuad.gd`, `Gradient(0.25, 0.5, 0.25, 1)` + `source_color`):**
  - `use_hdr = false` (`FORMAT_RGBA8`): shader recebe `s2l(rgba)` -> framebuffer sRGB `[64, 128, 64]`.
  - `use_hdr = true` (`FORMAT_RGBAF`): textura float ignora decodificação sRGB do `source_color`; shader recebe floats lineares diretos `(0.25, 0.5, 0.25)` sem `s2l` -> framebuffer sRGB `[137, 188, 137]`.
- **Falha Red Medida (HEAD `bd4c446`, seed `100007` isolado e 3 seeds composto):**
  - `p1_TrailBright` (`(6, 3, 1)`): Godot `meanRGB = [185.5, 152.9, 102.8]`; runtime atual `[111.3, 111.3, 113.3]`, razão `flux_b` **`0.490..0.626`** (`q15..q45`).
  - `p2_TrailBright` (`(7, 7, 7) -> (0.8, 3.4, 7)`): Godot `meanRGB = [92.0, 134.7, 156.9]`; runtime atual `[104.7, 127.4, 129.4]`, razão `b15` **`0.561..0.724`** e `flux_b` **`0.431..0.592`** (`q15..q45`).
  - Composto `vfx_Projectile02`: `q25 b15 = 0.677` (`flux_b 0.714`), `q45 b15 = 0.589` (`flux_b 0.701`), `rgb20 d = (17.43, 19.74, 18.73)`.

## 2. Requisitos Técnicos e Contrato
1. **Importador JS (`web/godot_import.js`):**
   - Em `gradiente(props, hdr)` / `gradienteDaTextura(ref, r, allowHdr)`, quando chamado por `camadaTrilha` (`trail3d`) e `t.props.use_hdr === true`, emitir paradas `[t, [r, g, b, a]]` sem clamar `[0, 1]`.
   - Manter `#rrggbbaa` quando `use_hdr !== true` ou fora de `trail3d` (`tests/fixtures/6g` e `6h` inalteradas; `regen_fixtures.js` 0 diferenças).
2. **Parser e Struct C99 (`src/vfx.h`, `src/vfx_json3d.c`):**
   - Adicionar `int is_hdr; float hdr_scale[3];` em `VfxTrail3d` (`sizeof(VfxEffect) <= 217100` preservado sem crescimento).
   - Em `src/vfx_json3d.c`, aceitar em `trail3d.color_ramp` tanto `[t, "#rrggbb[aa]"]` (`gradient_from`, `is_hdr = 0`) quanto `[t, [r, g, b, a]]` (`r,g,b in [0, VFX_LIMIT]`, `a in [0, 1]`, sem misturar tipos na mesma rampa; rejeitar inválidos via `bad_field(..., "color_ramp")`).
   - Amostrar a rampa float em `VFX_CURVE_SAMPLES` (64), calcular `hdr_scale[c]` por canal (`max > 0 ? max : 1.0f`) e normalizar os bytes RGB de `color_ramp.samples` em `[0, 255]` (`is_hdr = 1`).
3. **Shader e Desenho `trail3d` (`src/vfx_trail3d.c`):**
   - Atualizar `TRAIL_LIN_SRC` (`__vfx_trail_lin`) com `uniform vec3 u_hdr;` e `uniform float u_hdr_ramp;`.
   - Se `u_hdr_ramp > 0.5`, multiplicar `fragColor.rgb * u_hdr` direto em linear (sem `s2l`); se `<= 0.5`, manter `s2l(fragColor.rgb)` com `u_hdr = [1, 1, 1]`.
   - Atualizar `draw_strip` para receber `const VfxTrail3d *t` (mantendo <= 4 parâmetros).
4. **Testes, Prova de Mutante e Oráculo:**
   - JS (`tests/test_godot_import.js`, `tests/test_godot_arquivos.js`): verificar `TrailBright` HDR em `vfx_Projectile01.tscn` e `vfx_Projectile02.tscn` e preservação de `#rrggbbaa` com `use_hdr = false`.
   - C parser (`tests/test_vfx_json3d.c`): testar carga de rampa `[t, [r, g, b, a]]` e rejeição de rampa inválida/mista.
   - GPU (`tests/test_draw_trail3d.c`): testar rampa linear `[0.25, 0.5, 0.25, 1]` -> `[137, 188, 137]` (sem `s2l`) e emissão HDR > 1 (com glow), matando mutante isolado (`is_hdr` / `u_hdr` desligado).
   - Reexportar `vfx_Projectile01.json` / `vfx_Projectile02.json` e medir `p1_TrailBright`, `p2_TrailBright` e compostos contra o Godot `4.7.2-stable` em `q15..q45`.

## 3. Padrões de Código e Portão
- **Limites (`tools/check_rules.py`):** funções <= 30 linhas, arquivos <= 500 linhas (`src/vfx_json.c` intocado em 492), parâmetros <= 4.
- **Portão Verde obrigatório (`exit 0`):**
  - `cmake --workflow --preset desktop && cmake --workflow --preset web`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
  - Revisão estática 1 turno (`-s read-only`) pelo `@checker` `GPT-6.2 Astra (xhigh)`.
