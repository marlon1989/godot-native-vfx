# godot-native-vfx

Editor de VFX 2D/3D em **C99 + raylib 6.2** (desktop OpenGL 3.3 e web WebGL2 via WebAssembly) com **exportação 100% nativa para Godot 4** (`.tscn`, `GDScript`, `.gdshader`, `RibbonTrailMesh`) — **sem exigir .NET** — e **importação de prefabs `.tscn`** de volta para o editor.

## O que o projeto faz

- **Simulação determinística** por `seed` e `frame`, com paridade verificada entre o binário desktop e o build WebAssembly.
- **Pipeline HDR linear** (`R16G16B16A16`) com glow e pós-processamento comparados contra capturas do Godot 4.7.2.
- **Exportação nativa para Godot 4:** gera um `.zip` pronto com cena `.tscn`, scripts `GDScript`, shaders `.gdshader` e trilhas (`RibbonTrailMesh`), sem runtime C#.
- **Importação do Godot:** lê cenas e prefabs `.tscn` para editar e comparar no navegador.
- **Edição ao vivo no navegador:** servidor local leve em Python stdlib com salvamento seguro (`ETag`/`If-Match`) e recarga automática.

## Efeitos incluídos (`vfx/`)

- `impacto.json`
- `projetil.json`
- `aura.json`
- `fogos_artificio.json`
- `fogos_artificio_3d.json`
- `teste.json`

## Requisitos

- **CMake** 3.25+ e **Ninja**
- Compilador C99 (GCC ou Clang)
- **Python** 3.12+ com `pillow` e `numpy` (para o servidor local e os comparadores de paridade)
- **Node.js** 22+ (para os testes JS e paridade WASM)
- **Emscripten SDK** (`EMSDK`), para compilar o alvo web
- **Opcional:** `VFX_RAYLIB_SOURCE_DIR` apontando para uma cópia local do raylib 6.2. Se não for informado, o CMake baixa e verifica o **raylib 6.2** automaticamente via `FetchContent`.

## Como compilar e rodar

### Desktop (build + testes)

```bash
cmake --workflow --preset desktop
```

### Web (WebAssembly + paridade desktop × WASM)

```bash
cmake --workflow --preset web
python server/serve.py --port 8765
```

Abra `http://localhost:8765` no navegador.

### Portão completo (Windows / PowerShell)

```powershell
pwsh -NoProfile -File tools/verify.ps1
```

## Estrutura principal

| Pasta | Conteúdo |
| --- | --- |
| `src/` | Núcleo C99 (partículas 2D/3D, trilhas, glow HDR, shaders GLSL, JSON, câmera) |
| `web/` | Editor web em JS, painéis, timeline, importador e exportador Godot |
| `server/` | Servidor HTTP local com salvamento (`ETag`/`If-Match`) e SSE |
| `shaders/` | Shaders GLSL de efeito (`aura`, `aberracao`, `onda_choque`, `godot_scroll`, `godot_dissolve`) |
| `vfx/` | Efeitos de exemplo em JSON |
| `tests/` | Testes C, JS e Python, fixtures e comparadores contra o Godot 4.7.2 |
| `tools/` | Scripts de verificação (`verify.ps1`, `check_rules.py`, `verify_stop.py`) e probes do Godot |

## Integração Contínua

O workflow [`.github/workflows/ci.yml`](.github/workflows/ci.yml) compila e testa em clone limpo no Ubuntu:
- Baixa o raylib 6.2 via `FetchContent` com verificação `SHA256`.
- Executa os testes desktop portáveis e a paridade web (`wasm_paridade`, `wasm_estresse`).
- Executa `baseline6g`, `linear_post` e `material3d` como diagnóstico informativo sob Mesa `llvmpipe` (eles seguem obrigatórios no portão local com GPU real).

## Licenças e créditos

- O código deste repositório é distribuído sob a licença [MIT](LICENSE).
- `third_party/cJSON/` — licença MIT (veja [`third_party/cJSON/LICENSE`](third_party/cJSON/LICENSE)).
- `sprites/demo/GPUTrail-main/` — licença MIT, Copyright (c) 2023 celyk (veja [`sprites/demo/GPUTrail-main/LICENSE`](sprites/demo/GPUTrail-main/LICENSE)).
- Os demais assets de exemplo em `sprites/demo/` são mantidos apenas como referência/teste; revise a licença original de cada asset antes de redistribuir em projetos comerciais.
