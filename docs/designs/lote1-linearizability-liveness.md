# Lote 1 — Linearizability (`ETag`/`If-Match` no `PUT`) e Testes de Liveness/Deadlock

*   **Author:** Marlon Gabriel / Coordinator
*   **Status:** Reviewed (EGM Consolidated Report — Blockers & Majors Resolved)
*   **Date:** 2026-12-03

--------------------------------------------------------------------------------

## Overview

Este documento especifica o Lote 1 das pendências técnicas do `godot-vfx`:

1. **Fechar *lost update* em `salvar()` (`linearizability`):** emitir `ETag` forte baseado em conteúdo (SHA-256) nas respostas de `GET`, `HEAD` e `PUT /vfx/<nome>.json` em `server/serve.py`, validar `If-Match` / `If-None-Match: *` atomicamente sob `SAVE_LOCK`, propagar `etagSalvo` no ciclo de vida de documento no cliente (`web/abertura.js`, `web/app.js`) e oferecer recuperação acionável em `412 Precondition Failed` (inclusive quando o arquivo foi removido externamente do disco).
2. **Garantir `liveness` e `deadlock freedom` sob intercalação assíncrona:**
   - Impedir corrida entre `salvar()` e `criarVarianteImpacto()` (`varianteEmVoo > 0`) ou edição em voo (`vivasEmVoo !== null`), sincronizar SSE (`aoMudarEmDisco`) com `salvandoEmVoo`/`etagSalvo` e corrigir perda de `remontagemPendente` em `web/app_entrada.js` (`despacharRemontagem()`).
   - Adicionar testes determinísticos de servidor (`tests/test_serve.py`) e uma suíte dedicada de intercalação (`tests/test_intercalacao_liveness.js`) cobrindo `criarVarianteImpacto`, `salvar`, `abrir`, SSE (`aoMudarEmDisco`), falha de rede e `blur`/`pointercancel`.

## Contexto de Arquitetura e Símbolos Existentes

Os scripts em `web/` compartilham o escopo global na ordem de `<script>` de `web/shell.html`: `fila.js` → `abertura.js` → `app.js` → `marco_comparacao.js` → `marco_impacto.js` → `app_entrada.js`. Por isso `web/app.js` pode chamar helpers definidos em `web/abertura.js` diretamente, mas precisa checar `typeof varianteEmVoo === "number"` e `typeof vivasEmVoo !== "undefined"` para harnesses parciais que carregam apenas parte dos scripts.

- **`server/serve.py`:** `ThreadingHTTPServer` que serve `/vfx/*.json`, `/shaders/*.fs`, listagens JSON e eventos SSE (`/events` via `Watcher`). `SAVE_PATH` casa `/vfx/<nome>.json` e `RESERVED` rejeita nomes reservados do Windows (`con`, `nul`, `aux`, etc.). `save_atomically()` grava em arquivo temporário na mesma pasta e usa `os.link` (exclusivo) ou `os.replace` (atômico).
- **`web/fila.js`:** serializa edições do editor em `filaDeEdicoes` (cadeia de `Promise`) e mantém `vivasEmVoo` (array durante `mudarAgora()`, `null` fora). `mudar()` rejeita silenciosamente se `efeitoDoPainel && efeito !== efeitoDoPainel`.
- **`web/abertura.js`:** mantém `geracao`, `documento`, `aberturasEmVoo`, `emAbertura` e executa `abrir()` / `executarAbertura()` / `restaurarAbertura()`.
- **`web/app.js`:** mantém `efeito`, `salvo`, `ARQUIVO`, `efeitoDoPainel`, `trocasEmVoo`, `salvandoEmVoo`, `novosEmVoo`, `gravacaoFalhou`, além de `salvar()`, `novo()`, `importarGodot()`, `irPara()` e `aoMudarEmDisco()` (handler de SSE que recarrega o arquivo ativo se o JSON canônico em disco divergir de `salvo` e não houver edições locais).
- **`web/marco_comparacao.js` e `web/marco_impacto.js`:** mantêm `varianteEmVoo`, `acoesBloqueadas()` (bloqueia ações do comparador quando qualquer contador `*EmVoo > 0`, `vivasEmVoo !== null`, `emAbertura !== null` ou `gravacaoFalhou === true`) e `criarVarianteImpacto()` (drena `filaDeEdicoes`, faz `PUT` com `If-None-Match: *` e chama `abrir()`).
- **`web/app_entrada.js`:** gerencia `cliqueAtivo`, `tabAtivo` e `remontagemPendente` via `ligarMonitorCliques()` e `despacharRemontagem()`.

## The Problem

1. ***Lost update* silencioso no `PUT` normal:** `salvar()` em `web/app.js` envia `PUT /vfx/<arquivo>` sem pré-condição. Alterações externas em disco entre `abrir()` e `Ctrl+S` são sobrescritas silenciosamente, e o primeiro `PUT` de um efeito criado via `novo()` ou `importarGodot()` pode sobrescrever um arquivo externo criado com o mesmo nome.
2. **Deadlocks e corridas sutis de `liveness`:**
   - `salvar()` não checa `varianteEmVoo > 0` nem `vivasEmVoo !== null`, podendo correr contra `criarVarianteImpacto()` ou persistir estado não validado durante rollback de `mudarAgora()`.
   - `aoMudarEmDisco()` (SSE) não checa `salvandoEmVoo > 0` (pode disparar aviso falso durante o próprio `PUT`) e ignora atualização de `etagSalvo` quando há reformatação em disco com mesmo JSON canônico (`disco === salvo`).
   - Em `web/app_entrada.js`, `despacharRemontagem()` zera `remontagemPendente = null` antes do `requestAnimationFrame`; se `cliqueAtivo || tabAtivo` voltar a `true` antes do callback rodar, a remontagem é perdida permanentemente, deixando `efeito !== efeitoDoPainel` e travando todas as chamadas futuras de `mudar()`.

## Goals

*   Emitir `ETag: "<sha256>"` consistente com os bytes lidos em `GET` e `HEAD /vfx/<nome>.json` (leitura única sob `SAVE_LOCK`, respeitando `RESERVED` → `404`) e em `PUT /vfx/<nome>.json` (`204`).
*   Validar `If-Match` e `If-None-Match: *` sob `SAVE_LOCK` em `server/serve.py` usando exceção dedicada `PreconditionError`, retornando `412 Precondition Failed` em divergência, arquivo ausente (`If-Match`) ou envio simultâneo de ambos os headers.
*   Preservar compatibilidade de servidor para clientes/testes que enviem `PUT` sem `If-Match` nem `If-None-Match`.
*   Centralizar estado e snapshot de documento (`etagSalvo`, `lerEtag`, `capturarEstadoDocumento`, `restaurarEstadoDocumento`, `cabecalhosDeSalvar`, `salvarBloqueado`) em `web/abertura.js`, mantendo `web/app.js` e todas as funções abaixo dos limites de `tools/check_rules.py`.
*   Garantir recuperação real na UI em `412` (com distinção entre conflito de arquivo aberto → oferta `confirm()` para `abrir(alvo)` — e colisão de arquivo novo `If-None-Match: *` → aviso `"já existe em disco"`) e em arquivo deletado externamente (`abrir(ARQUIVO)` com `404` sobre o próprio arquivo ativo limpa `etagSalvo`/`salvo`/`gravacaoFalhou`).
*   Corrigir `aoMudarEmDisco()` (ignorar durante `salvandoEmVoo > 0` e atualizar `etagSalvo` quando `disco === salvo`) e `despacharRemontagem()` (re-enfileirar `remontagemPendente` se `cliqueAtivo || tabAtivo` estiver ativo no callback).
*   Validar tudo com testes determinísticos em `tests/test_serve.py` e `tests/test_intercalacao_liveness.js` no portão completo.

## Non-Goals

*   Alterar código C/WASM (`src/`), shaders (`shaders/`), `task.md`, `PROJECT_MEMORY.md` ou layout HTML/CSS (`web/shell.html`).
*   Implementar merge/diff visual interativo na UI ou suportar `If-Match: *`, ETags fracos (`W/"..."`) ou listas separadas por vírgula.
*   Abordar os lotes seguintes (auditoria geral de `vacuously true`, amostragem de `impact frame` e aviso de `graceful degradation` na UI).

## Technical Architecture

```mermaid
sequenceDiagram
    participant U as Cliente (web/)
    participant S as server/serve.py (SAVE_LOCK)
    participant D as Disco (vfx/*.json)

    U->>S: GET /vfx/a.json
    S->>S: acquire(SAVE_LOCK) -> read_bytes() -> release
    S-->>U: 200 OK + ETag: "<h1>"
    Note over U: salvo = canonico(texto), etagSalvo = "<h1>"

    Note over D: Edição externa grava "<h2>"
    U->>S: PUT /vfx/a.json (If-Match: "<h1>")
    S->>S: parse JSON fora do lock; acquire(SAVE_LOCK)
    S->>D: etag(read_bytes()) == "<h2>" != "<h1>" -> PreconditionError
    S-->>U: 412 Precondition Failed
    Note over U: gravacaoFalhou = true; oferece confirm() -> abrir("a.json")

    U->>S: GET /vfx/a.json
    alt Arquivo existe
        S-->>U: 200 OK + ETag: "<h2>"
        Note over U: gravacaoFalhou = false, etagSalvo = "<h2>"
    else Deletado externamente (404 no próprio ARQUIVO)
        S-->>U: 404 Not Found
        Note over U: etagSalvo = null, salvo = "", gravacaoFalhou = false
    end
```

### Invariantes de Concorrência

1. **Linearizabilidade no servidor (`SAVE_LOCK`):**
   - Leitura de corpo HTTP (`self.rfile.read`) e validação JSON (`json.loads`) acontecem **fora** de `SAVE_LOCK` para evitar retenção do lock em I/O de rede.
   - `GET`/`HEAD` em `SAVE_PATH` e o par checagem-de-pré-condição + `save_atomically()` em `PUT` executam sob `SAVE_LOCK`, garantindo leitura única sem *split-brain* entre `ETag` e corpo e linearizabilidade entre `PUT`s concorrentes.
   - Gramática de pré-condições: `If-Match` exige igualdade exata de string com `etag_bytes(data)` (`"<sha256>"`); enviar `If-Match` e `If-None-Match` juntos retorna `412`.
2. **Coerência de `etagSalvo` no cliente:**
   - `abrir()` bem-sucedido: `etagSalvo = lerEtag(resp)`.
   - `salvar()` bem-sucedido (`204`): `etagSalvo = lerEtag(resp)` (nunca mantém ETag anterior obsoleto via `|| etagSalvo`). Se `emAbertura` estiver ativo para o mesmo `alvo`, atualiza também `emAbertura.salvo` e `emAbertura.etagSalvo` para impedir rollback com ETag velho.
   - `novo()` / `importarGodot()`: `salvo = ""`, `etagSalvo = null` → primeiro `salvar()` envia `If-None-Match: *`.
   - `aoMudarEmDisco()` (SSE): ignora o arquivo ativo enquanto `salvandoEmVoo > 0`; quando `disco === salvo`, atualiza `etagSalvo = lerEtag(resp) || etagSalvo`.
   - Retrocompatibilidade: harnesses legados que inicializam `salvo !== ""` em memória sem HTTP `ETag` mantêm `etagSalvo = null` e enviam `{}` no `PUT`.
3. **Recuperação (`liveness`) e `deadlock freedom`:**
   - `salvarBloqueado()` recusa sincronamente (sem `await filaDeEdicoes`) quando `trocasEmVoo > 0 || aberturasEmVoo > 0 || novosEmVoo > 0 || salvandoEmVoo > 0 || varianteEmVoo > 0 || vivasEmVoo !== null`.
   - Em `412`: se era arquivo novo (`!salvo && !etagSalvo`), exibe `"vfx/" + alvo + " já existe em disco; salve com outro nome"` (sem `confirm` destrutivo); se era arquivo aberto (`etagSalvo !== null`), exibe aviso e (se `confirm` existir) oferece reabrir imediatamente via `abrir(alvo)`.
   - Se `abrir(nome)` receber `404` quando `nome === anterior.arquivo` (arquivo ativo deletado em disco), restaura o efeito em memória com `etagSalvo = null`, `salvo = ""` e `gravacaoFalhou = false`, desbloqueando `acoesBloqueadas()` e permitindo salvar novamente com `If-None-Match: *`.
   - Em `web/app_entrada.js`, `despacharRemontagem()` restaura `remontagemPendente = remontagemPendente || pend` se `cliqueAtivo || tabAtivo` estiver ativo quando o callback assíncrono rodar.

## Alternatives Considered

### Alternative A: ETag por `mtime_ns` + tamanho
*   **Pros:** Sem leitura de bytes para hash.
*   **Cons:** Colisões de resolução de relógio no Windows/NTFS em gravações rápidas; `MAX_BODY` é `1 MiB` e SHA-256 sobre poucos KB é imediato e determinístico.
*   **Reason for Rejection:** SHA-256 sobre bytes elimina falsos positivos/negativos de timestamp.

### Alternative B: Exigir `If-Match` obrigatório em todo `PUT` no servidor
*   **Pros:** Bloqueia escritas incondicionais externas.
*   **Cons:** Quebra `tests/test_serve.py`, `tests/test_salvar_em_voo.js` e chamadas simples de ferramenta/CLI.
*   **Reason for Rejection:** Validar estritamente quando o header está presente (e sempre enviá-lo no editor) fecha o *lost update* preservando retrocompatibilidade.

### Alternative C: Usar `PermissionError` em vez de `PreconditionError` em `server/serve.py`
*   **Pros:** Evita declarar uma classe de exceção de 1 linha.
*   **Cons:** No Windows, erros reais de sistema de arquivos (`os.replace`, arquivo somente leitura ou lock transitório) levantam `PermissionError` e seriam mascarados como `412` em vez de `500`.
*   **Reason for Rejection:** Exceção dedicada `PreconditionError` isola falhas de pré-condição HTTP de falhas de sistema operacional.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

Todas as alterações — incluindo `tests/test_serve.py` e `tests/test_intercalacao_liveness.js` — devem obedecer rigorosamente a `tools/check_rules.py` ($\le 30$ linhas por função/callback, $\le 500$ linhas por arquivo, $\le 4$ parâmetros por função e **zero comentários** em `.js`/`.py`, exceto docstrings Python já permitidas pelo linter).

### Target Files to Modify / Create

#### 1. `server/serve.py` (Modify — atualmente 197 linhas)
*   Importar `hashlib`; declarar `SAVE_LOCK = threading.Lock()` e `class PreconditionError(Exception): pass`.
*   Adicionar função pura `etag_bytes(data)` retornando `f'"{hashlib.sha256(data).hexdigest()}"'`.
*   Adicionar helper `Handler.send_vfx_file(self, name, send_body)`:
    *   Se `RESERVED.fullmatch(name)`, responde `404`.
    *   Sob `SAVE_LOCK`, lê `target = Path(self.folders["/vfx/"]) / (name + ".json")` via `target.read_bytes()` (capturando `OSError` → `404`).
    *   Responde `200`, `Content-Type: application/json`, `Content-Length`, `ETag: etag_bytes(data)`, `end_headers()`, e escreve `data` se `send_body`.
*   Em `Handler.do_GET()` e adicionar `Handler.do_HEAD()`: se `m = SAVE_PATH.fullmatch(self.path)`, chama `self.send_vfx_file(m.group(1), send_body=True/False)`; senão mantém o comportamento atual (`super().do_GET()` / `super().do_HEAD()`).
*   Adicionar `save_with_preconditions(target, body, if_match, exclusive)` (4 parâmetros, limite exato):
    *   Sob `SAVE_LOCK`:
        *   Se `if_match is not None and exclusive`: `raise PreconditionError("pré-condições conflitantes")`.
        *   Se `if_match is not None`: se `not target.is_file()` ou `etag_bytes(target.read_bytes()) != if_match`, `raise PreconditionError("efeito mudou em disco")`.
        *   Chama `save_atomically(target, body, exclusive)` e retorna `etag_bytes(body)`.
*   Em `Handler.do_PUT()` (extrair helper de validação de entrada se necessário para ficar $\le 30$ linhas):
    *   Manter leitura de corpo e `json.loads` fora de `SAVE_LOCK`.
    *   Chamar `new_etag = save_with_preconditions(target, body, self.headers.get("If-Match"), self.headers.get("If-None-Match") == "*")`.
    *   Capturar `FileExistsError` → `412 ("efeito já existe")` e `PreconditionError` → `412 (str(e))`.
    *   Responder `204` com header `ETag: new_etag`.

#### 2. `web/abertura.js` (Modify — atualmente 72 linhas)
*   Declarar `var etagSalvo = null;`.
*   Adicionar helpers puros/curtos (mantendo `web/app.js` enxuto):
    *   `lerEtag(resp)`: retorna `resp && resp.headers && typeof resp.headers.get === "function" ? resp.headers.get("ETag") : null`.
    *   `capturarEstadoDocumento()`: retorna `{ efeito, salvo, etagSalvo, arquivo: ARQUIVO, selecionada, documento, gravacaoFalhou: typeof gravacaoFalhou === "boolean" ? gravacaoFalhou : false }`.
    *   `restaurarEstadoDocumento(snap)`: restaura `efeito`, `salvo`, `etagSalvo = snap.etagSalvo || null`, `ARQUIVO = snap.arquivo`, `selecionada = snap.selecionada`, `documento = snap.documento`, `gravacaoFalhou = !!snap.gravacaoFalhou` e sincroniza `#efeitos.value`.
    *   `cabecalhosDeSalvar()`: se `etagSalvo` retorna `{ "If-Match": etagSalvo }`; se `!salvo` retorna `{ "If-None-Match": "*" }`; senão `{}`.
    *   `salvarBloqueado()`: retorna `trocasEmVoo > 0 || aberturasEmVoo > 0 || novosEmVoo > 0 || salvandoEmVoo > 0 || (typeof varianteEmVoo === "number" && varianteEmVoo > 0) || (typeof vivasEmVoo !== "undefined" && vivasEmVoo !== null)`.
*   Em `executarAbertura()` (refatorar para ficar $\le 28$ linhas):
    *   Se `resp.status === 404 && nome === anterior.arquivo`: restaurar estado com `salvo = ""`, `etagSalvo = null`, `gravacaoFalhou = false`, `emAbertura = null`, exibir aviso `"vfx/" + nome + " foi removido em disco; salve novamente para recriar"` e retornar (recuperação de arquivo deletado sem deadlock).
    *   No sucesso, gravar `etagSalvo = lerEtag(resp);` junto com `salvo = canonico(texto);`.
*   Em `abrir()` e `restaurarAbertura()`: usar `capturarEstadoDocumento()` e `restaurarEstadoDocumento(anterior)`.

#### 3. `web/app.js` (Modify — atualmente 462 linhas; manter $\le 480$ linhas e todas as funções $\le 30$ linhas)
*   Adicionar helper curto `tratarConflitoSalvar(alvo, novoArquivo)`:
    *   Se `novoArquivo`: `mostrar("salvar vfx/" + alvo + ": já existe em disco; salve com outro nome")`.
    *   Senão: `mostrar("salvar vfx/" + alvo + ": mudou em disco; reabra antes de salvar")`; se `typeof confirm === "function" && confirm("vfx/" + alvo + " mudou em disco. Reabrir a versão do disco?")`, chama `abrir(alvo)`.
*   Em `salvar()` ($\le 28$ linhas):
    *   Usar `if (salvarBloqueado()) return mostrar("salvar: aguarde a operação em andamento terminar");`.
    *   Capturar `novoArquivo = !salvo && !etagSalvo` e enviar `headers: cabecalhosDeSalvar()`.
    *   Se `resp.status === 412`: setar `gravacaoFalhou = true` (se contexto ainda for o mesmo) e chamar `tratarConflitoSalvar(alvo, novoArquivo)` antes de retornar.
    *   Se `resp.ok`: ler `novoEtag = lerEtag(resp)`; se `emAbertura && emAbertura.arquivo === alvo`, atualizar `emAbertura.salvo = texto; emAbertura.etagSalvo = novoEtag;`; se mesmo contexto, atualizar `salvo = texto; etagSalvo = novoEtag; gravacaoFalhou = false; await listarEfeitos();`.
*   Em `prepararImportacao()`, `irPara()` (ramo `ok && abrindo`), `novo()` (usar `capturarEstadoDocumento()` para reduzir linhas abaixo de 28/30), `restaurarNovo()` (usar `restaurarEstadoDocumento(antes)`) e `importarGodot()`:
    *   Zerar `etagSalvo = null` em `novo()` e `importarGodot()`; propagar `etagSalvo = abrindo.etagSalvo || null` no ramo `ok && abrindo` de `irPara()`.
*   Em `aoMudarEmDisco()`:
    *   Se `salvandoEmVoo > 0`, retornar sem interferir no `PUT` em voo.
    *   Quando `disco === salvo`, atualizar `etagSalvo = lerEtag(resp) || etagSalvo;` antes de retornar.

#### 4. `web/app_entrada.js` (Modify — atualmente 226 linhas)
*   Em `despacharRemontagem()` (linhas 8–13): dentro do callback agendado, se `cliqueAtivo || tabAtivo` voltar a ser `true`, restaurar `remontagemPendente = remontagemPendente || pend;` antes de retornar, impedindo descarte silencioso da remontagem e travamento permanente de `mudar()`.

#### 5. `tests/test_serve.py` (Modify — atualmente 185 linhas)
*   Adicionar helper curto `request_meta(method, path, body=None, headers=None)` (ou usar `http.client.HTTPConnection` em helper de $\le 4$ parâmetros) retornando `(status, headers, body)`.
*   Adicionar casos:
    *   `GET` e `HEAD /vfx/teste.json` retornam `ETag` forte (`"..."`) igual ao SHA-256 do conteúdo e mudam após `PUT`; nome reservado (`GET /vfx/con.json`) retorna `404`.
    *   `PUT` com `If-Match` válido retorna `204` + novo `ETag` e grava atomicamente.
    *   `PUT` com `If-Match` obsoleto retorna `412` sem alterar o disco; `PUT` com `If-Match` em arquivo inexistente retorna `412` sem criar arquivo; `PUT` com `If-Match` e `If-None-Match: *` juntos retorna `412`.
    *   Dois `PUT` concorrentes em threads com o mesmo `If-Match` inicial: exatamente um retorna `204` e o outro retorna `412` (validando linearizabilidade de `SAVE_LOCK`).

#### 6. `tests/test_intercalacao_liveness.js` (Create — descoberto por `CMakeLists.txt` como `js_test_intercalacao_liveness`)
*   Harness `vm` carregando scripts de `web/shell.html`, com `prompt`, `confirm`, `ligarMonitorCliques()`, registro real de listeners em `window` e `#campos`, `document.activeElement` distinto do alvo do `mousedown`, `efeito` inicializado com `layers: []`, espião em `montarPainel`, e servidor fake em memória que valida `If-Match` / `If-None-Match: *` e retorna `ETag`.
*   Funções/testes todos $\le 30$ linhas e zero comentários (`check_rules.py`).
*   Casos obrigatórios (cada um asserta explicitamente pré-condição, estado intermediário em voo e estado final — zero asserções *vacuously true*):
    1. **Lost update (`412`) + recuperação via `confirm()` → `abrir(ARQUIVO)`:** `abrir("a.json")` captura `etagSalvo`; disco muda externamente; `salvar()` envia `If-Match` antigo, recebe `412`, preserva disco, marca `gravacaoFalhou = true` (`acoesBloqueadas() === true`), aciona `confirm` → `abrir("a.json")` atualiza `etagSalvo`, zera `gravacaoFalhou` (`acoesBloqueadas() === false`) e permite `salvar()` subsequente com `204`.
    2. **Arquivo deletado externamente (`412` → `404` no próprio `ARQUIVO`):** `salvar()` recebe `412`; `abrir("a.json")` recebe `404`; cliente limpa `etagSalvo = null`, `salvo = ""`, `gravacaoFalhou = false` (`acoesBloqueadas() === false`), permitindo recriar em disco no próximo `salvar()` (`If-None-Match: *` → `204`).
    3. **Primeiro salvamento de `novo()` envia `If-None-Match: *`:** colisão externa retorna `412` sem sobrescrever e sem oferecer reopen destrutivo; sem colisão grava (`204`), recebe `ETag` e o segundo `salvar()` envia `If-Match` com esse `ETag`.
    4. **`salvar()` durante `criarVarianteImpacto()` em voo (`deadlock freedom`):** com `varianteEmVoo === 1`, `salvar()` recusa sincronamente sem disparar `PUT` nem aguardar `filaDeEdicoes`; ao concluir a variante, `varianteEmVoo === 0`, `acoesBloqueadas() === false` e `salvar()` funciona normalmente.
    5. **Falha de rede em `criarVarianteImpacto()` e `salvar()`, mais SSE (`aoMudarEmDisco`) + `abrir()` + `filaDeEdicoes`:** garante `varianteEmVoo === 0`, `salvandoEmVoo === 0`, `aberturasEmVoo === 0`, `vivasEmVoo === null`, SSE ignorado durante `salvandoEmVoo > 0`, `etagSalvo` atualizado em reformatação canônica e `filaDeEdicoes` livre para próxima edição `mudar()`.
    6. **Liberação de `cliqueAtivo` por `blur` e `pointercancel` + re-enfileiramento de `remontagemPendente`:** prova que `blur`/`pointercancel` sem `mouseup` drenam `remontagemPendente`, e que novo `mousedown` antes do rAF não descarta `remontagemPendente` (mantendo `mudar()` vivo depois do segundo `mouseup`).

### Verification Gate

1.  `cmake --workflow --preset desktop && cmake --workflow --preset web`
2.  `python tools/check_rules.py`
3.  `python tests/test_git_check.py` (verifica ausência de lixo/arquivos não rastreados indevidos e `git diff --check`)
4.  Execução isolada dos testes novos (`python tests/test_serve.py` e `node --test tests/test_intercalacao_liveness.js`) + verificação de morte de mutante cirúrgico (regra Red-Green-Revert de `.ai/_rules/test-policy.md`).
