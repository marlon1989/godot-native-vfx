# Correções de UX pré-Piloto Impacto 3D (Marco 2)

*   **Author:** Marlon Gabriel
*   **Status:** Proposed
*   **Date:** 2026-12-01

--------------------------------------------------------------------------------

## Overview

Este documento especifica cinco correções de interface e fluxo no editor web (`web/`) e na documentação do piloto (`docs/piloto-impacto.md`), identificadas durante a simulação cega de UX pré-Marco 2. O objetivo é eliminar erros operacionais evitáveis antes da coleta presencial ou assistida com artistas de VFX 3D — especificamente perda de edições sobre o arquivo errado ao criar variantes, exportação acidental para cena genérica em vez de pacote de jogo, baixa legibilidade no painel do comparador e perda de foco ao editar campos numéricos em sequência.

## The Problem

Durante a simulação exploratória do fluxo de criação de variantes e comparação em 3 posições do Marco 2, surgiram cinco pontos de atrito concretos:

1. **Risco de edição no arquivo errado após `Criar variante`:** Ao clicar em `Criar variante`, o editor grava o novo JSON em disco mas mantém o efeito anterior ativo em memória e no seletor. O artista passa a editar achando que trabalha na variante recém-criada, alterando o arquivo base; além disso, o aviso `"Variante salva: ..."` permanece visível mesmo após trocar manualmente de efeito.
2. **Ambiguidade entre ações do topo e ações do comparador de jogo:** Os botões fixos do topo (`Capturar tira` e `Exportar Godot`) competem visualmente e semanticamente com os botões do comparador (`Capturar na posição 1..3` e `Exportar para jogo`). Sem distinção clara, o artista pode exportar uma cena de prévia em vez do pacote com caminhos `res://` exigido pelo piloto.
3. **Baixo contraste no cabeçalho do comparador:** `<summary>Variantes e exportação para jogo</summary>` herda cor escura (`#111`) sobre fundo `#222`, tornando a entrada do fluxo principal do Marco 2 quase invisível.
4. **Campo `Pasta em res://` estreito:** O input de texto `#destinoImpacto` divide a grade de `145px` e não ocupa a largura disponível, truncando caminhos aninhados (como `vfx/impacto_v2`).
5. **Reconstrução do DOM entre cliques em inputs numéricos:** Clicar diretamente de um campo numérico 3D ou de `frames` para outro aciona reconstrução completa do painel de campos, descartando seleção e posição de cursor no input recém-clicado.

## Goals

*   Garantir que `Criar variante` abra automaticamente a variante recém-criada como efeito ativo, sem descartar edições pendentes em memória e limpando o aviso quando o artista mudar para outro efeito.
*   Distinguir claramente no topo do painel os botões de prévia/cena genérica (`Tira rápida` e `Exportar cena`) das ações de comparação e exportação para jogo do Marco 2, sem aumentar a altura da barra fixa.
*   Tornar `<summary>Variantes e exportação para jogo</summary>` legível sobre `#222` sem quebrar o contraste dos cabeçalhos das camadas 3D (`particles3d`, `trail3d`) e dar largura integral ao campo `Pasta em res://` dentro do comparador.
*   Preservar foco e seleção ao clicar diretamente entre inputs numéricos (`numero3d` e `frames`), mantendo a sincronização do runtime, histórico de desfazer/refazer e reversão em erro.
*   Atualizar `docs/piloto-impacto.md` com o novo commit de referência e o fluxo sem reabertura manual da variante, mantendo todos os portões de qualidade do repositório verdes.

## Non-Goals

*   Mover, ocultar ou reestruturar a barra `.topo-fixo` ou a seção `#compararImpacto`.
*   Alterar o layout de grade global de `#painel` (`380px` / `145px`) fora de `#compararImpacto`.
*   Alterar o comportamento de reconstrução de DOM de `duration`, `start` e `end` (cujo contrato de atualização da timeline e testes existentes permanece intacto).
*   Modificar fluxos de Marco 1 ou Marco 3 fora dos cinco pontos listados.

--------------------------------------------------------------------------------

## Technical Plan (Architecture)

A solução mantém a arquitetura atual de módulos ES/globais em `web/` e atua em quatro frentes isoladas, respeitando o limite de $\le 30$ linhas por função e $\le 500$ linhas por arquivo (`tools/check_rules.py`).

```mermaid
sequenceDiagram
    participant U as Artista
    participant MI as marco_impacto.js
    participant F as fila.js
    participant AB as abertura.js
    participant P as painel.js / painel3d.js

    U->>MI: Clica "Criar variante"
    MI->>MI: Bloqueia ações (varianteEmVoo)
    MI->>F: Drena filaDeEdicoes + fecharEdicaoViva()
    MI->>MI: PUT /vfx/<nome>.json (copia de efeito)
    MI->>AB: listarEfeitos() -> await abrir(arquivo)
    AB->>AB: Sincroniza #efeitos.value = ARQUIVO
    MI->>MI: Se ARQUIVO === arquivo, grava aviso vinculado {arquivo, nome}
    Note over MI: Em qualquer troca futura (abrir/novo/importar/SSE),<br/>atualizarMarcoImpacto() limpa aviso se ARQUIVO != status.arquivo

    U->>P: Clica de input numero3d A para B
    P->>F: mudar(mudanca, false, true)
    F->>F: vfx_load_json + atualiza efeitoDoPainel (sem limpar #campos)
    alt Erro de validação/runtime
        F->>P: restaurarPainel() -> aplicar(true) remonta DOM e reverte valor
    end
```

### 1. Troca automática de variante e ciclo de `#varianteCriada`

*   **Bloqueio de concorrência (`web/marco_comparacao.js`, `web/marco_impacto.js`):** Adicionar contador/flag de criação de variante em voo ao predicado `acoesBloqueadas()`, impedindo cliques duplos ou trocas concorrentes durante `PUT` -> `listarEfeitos()` -> `abrir(arquivo)`.
*   **Drenagem de edições pendentes:** Antes de clonar `efeito` em `criarVarianteImpacto()`, encerrar edição viva (`fecharEdicaoViva()`) e aguardar a fila `filaDeEdicoes` para que alterações recém-digitadas em um input numérico não sejam descartadas quando `abrir()` incrementar `documento`.
*   **Abertura e sincronização do `<select id="efeitos">` (`web/abertura.js`):** Chamar `await abrir(arquivo)` após `PUT` e `listarEfeitos()`. Em `executarAbertura()`, sincronizar `efeitos.value = ARQUIVO` (com guarda nula para harnesses de teste sem DOM completo) para que o seletor reflita o efeito aberto por código.
*   **Ciclo de vida de `#varianteCriada`:** Armazenar o estado `{ arquivo, nome }` da última variante criada. Em `criarVarianteImpacto()`, só exibir `"Variante salva: " + nome` se `await abrir(arquivo)` concluir com `ARQUIVO === arquivo`. Em `atualizarMarcoImpacto()`, limpar `#varianteCriada` sempre que `ARQUIVO` divergir do `arquivo` registrado — cobrindo troca manual em `#efeitos`, `novo()`, `importarGodot()` e recargas via SSE sem aumentar `novo()` (`30/30` linhas).

### 2. Rótulos do topo e CSS escopado (`web/shell.html`)

*   **Renomeação no topo:** Alterar apenas o texto visível de `#capturar` para `"Tira rápida"` (11 caracteres) e `#exportar` para `"Exportar cena"` (13 caracteres), preservando `id="capturar"`, `id="exportar"`, `#fecharTira`, `"Novo projétil 3D"` e a estrutura `.topo-fixo`.
*   **Contraste em `#compararImpacto > summary`:** Manter `#painel details > summary { color: #111; }` intacto para preservar `.particles3d` e `.trail3d`, adicionando uma regra explícita `#compararImpacto > summary { color: #eee; background: #333; }` (com todas as 8 regras `summary.<tipo>` preservadas).
*   **Largura de `#destinoImpacto`:** Adicionar `#compararImpacto label { grid-template-columns: 1fr; }` e `#destinoImpacto { width: 100%; }` para empilhar o rótulo `"Pasta em res://"` acima do campo em largura total, sem afetar `#painel label` (`145px minmax(0, 1fr)`).

### 3. Edição escalar sem reconstrução de DOM (`web/painel3d.js`, `web/painel.js`, `web/app.js`)

*   **Separação de caminho:** `numero3d` (`web/painel3d.js`) e `frames` (`web/painel.js`) passam a usar caminho sem reconstrução (`mudar(mudanca, false, true)`), preservando `pilha = true` (undo/redo) e `vfx_load_json`.
*   **Sincronização de `efeitoDoPainel` (`web/app.js`, `web/fila.js`):** Como `fila.js` bloqueia edições quando `efeito !== efeitoDoPainel`, `aplicar(false)` deve atualizar `efeitoDoPainel = efeito` após `vfx_load_json` bem-sucedido e chamar `atualizarMarcador()`. Em caso de erro, `restaurarPainel()` continua executando `aplicar(true, opcoes)` (`remontarPainel`), garantindo reversão visual no DOM.
*   **Preservação do contrato de timeline:** `duration`, `start` e `end` permanecem usando `editar()` (`completo = true`) para atualizar `#timeline` e manter intactos os testes de `tests/test_ui_navegacao.js`.

### 4. Documentação do piloto (`docs/piloto-impacto.md`)

*   Atualizar a referência de commit (`L3`, `L14`) para o hash resultante após o portão final e ajustar o roteiro (`L22-24`) para remover a instrução de reabrir manualmente a variante criada, mantendo o registro histórico da pré-validação de `bfd7b64` (`L64`).

--------------------------------------------------------------------------------

## Alternatives Considered

### Alternative A: Limpar `#varianteCriada` apenas em `#efeitos.onchange` ou em `irPara()`

*   **Pros:** Exige apenas uma linha no handler de troca do seletor (`web/app_entrada.js`) ou na função central de navegação (`web/app.js`).
*   **Cons:** Limpar apenas em `#efeitos.onchange` deixa o aviso antigo visível ao criar um efeito novo (`novo()`), importar do Godot (`importarGodot()`) ou recarregar por SSE. Limpar em `irPara()` apaga o aviso incorretamente durante undo/redo (`andarAgora`).
*   **Reason for Rejection:** Rejected by author: vincular o aviso ao par `{ arquivo, nome }` e limpar em `atualizarMarcoImpacto()` quando `ARQUIVO` divergir cobre todas as origens de troca de arquivo sem afetar undo/redo nem estourar o limite de 30 linhas de `novo()`.

### Alternative B: Corrigir o contraste do `<summary>` removendo `color: #111` de `#painel details > summary`

*   **Pros:** Reduz uma regra global de cor em `web/shell.html`.
*   **Cons:** O seletor `#painel summary.flipbook, ... { color: #111; }` omite `summary.particles3d` e `summary.trail3d`. Remover `color: #111` da regra pai deixaria os cabeçalhos de camadas 3D com texto claro sobre fundos claros (`--particles` e `--trail`).
*   **Reason for Rejection:** Rejected by author: isolar a correção em `#compararImpacto > summary { color: #eee; background: #333; }` resolve o contraste do comparador sem risco de regressão nos cabeçalhos 3D.

### Alternative C: Estender flags de adiamento em `cliqueAtivo`/`remontagemPendente` ou remover reconstrução também em `duration`

*   **Pros:** Remover `remontarPainel()` em `duration` ou adicionar novas flags de adiamento unificaria todos os campos numéricos sob um único comportamento visual.
*   **Cons:** Novas flags sobre `cliqueAtivo` e `remontagemPendente` permanecem frágeis diante de `await carregarShaders()` assíncrono e `mouseup` prematuro. Já remover a reconstrução de DOM em `duration` quebra três testes existentes em `tests/test_ui_navegacao.js` que verificam a substituição do nó após edição de `duration` e a atualização da `#timeline`.
*   **Reason for Rejection:** Rejected by author: isolar `mudar(mudanca, false, true)` em `numero3d` e `frames` (com sincronização de `efeitoDoPainel` e rollback completo via `restaurarPainel()`) resolve os cliques em inputs 3D mantendo `duration` e os testes de navegação intactos.

### Alternative D: Mover ou ocultar os botões `#capturar` e `#exportar` no topo

*   **Pros:** Eliminaria completamente a presença de dois botões de captura e dois de exportação na mesma tela.
*   **Cons:** Altera o layout existente fora do escopo do piloto e pode impactar fluxos de Marco 1 e Marco 3 que dependem da barra `.topo-fixo`.
*   **Reason for Rejection:** Rejected by author: a ambiguidade deve ser resolvida apenas renomeando os rótulos do topo (`"Tira rápida"` e `"Exportar cena"`), mantendo estrutura e posição inalteradas.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

Todas as alterações de código devem respeitar os limites de `tools/check_rules.py` ($\le 30$ linhas por função, $\le 500$ linhas por arquivo, $\le 4$ parâmetros e zero comentários) e manter `git diff --check` limpo.

### Target Files to Modify

#### 1. `web/shell.html` (Modify)

*   **Type / Scope:** HTML / CSS da interface do editor web.
*   **Changes & Rationale:**
    *   Renomear o texto do botão `#capturar` de `"Capturar tira"` para `"Tira rápida"` e de `#exportar` de `"Exportar Godot"` para `"Exportar cena"`, preservando os `id`s, `<button id="fecharTira">Fechar tira</button>`, `"Novo projétil 3D"` e a estrutura `.topo-fixo` (`380px`).
    *   Adicionar regra explícita `#compararImpacto > summary { color: #eee; background: #333; }` sem remover `color: #111` de `#painel details > summary`, mantendo o contraste dos cabeçalhos `.particles3d` e `.trail3d` e preservando todas as 8 regras `summary.<tipo>`.
    *   Adicionar `#compararImpacto label { grid-template-columns: 1fr; }` e `#destinoImpacto { width: 100%; }` para exibir caminhos `res://` completos sem alterar `#painel label` (`145px minmax(0, 1fr)`).

#### 2. `web/marco_comparacao.js` (Modify)

*   **Type / Scope:** Módulo JS de estado do comparador.
*   **Changes & Rationale:**
    *   Adicionar flag/contador de criação de variante em voo (`varianteEmVoo`) e incluí-lo em `acoesBloqueadas()`, impedindo cliques duplos ou trocas de arquivo concorrentes durante o ciclo assíncrono de `criarVarianteImpacto()`.

#### 3. `web/abertura.js` (Modify)

*   **Type / Scope:** Módulo JS de abertura de arquivos.
*   **Changes & Rationale:**
    *   Em `executarAbertura()` (atualmente `28/30` linhas), chamar um helper curto (ou atualizar de forma enxuta com guarda nula) para sincronizar `document.getElementById("efeitos").value = ARQUIVO`, garantindo que chamadas programáticas a `abrir(arquivo)` após `listarEfeitos()` atualizem o seletor visual.

#### 4. `web/marco_impacto.js` (Modify)

*   **Type / Scope:** Módulo JS do fluxo Impacto 3D.
*   **Changes & Rationale:**
    *   Refatorar `criarVarianteImpacto()` (`22/30` linhas) extraindo helpers curtos para: (a) bloquear via `varianteEmVoo`, fechar edição viva (`fecharEdicaoViva()`) e drenar `filaDeEdicoes` antes de clonar `efeito`; (b) executar `PUT /vfx/<arquivo>` -> `listarEfeitos()` -> `await abrir(arquivo)`; (c) registrar estado `{ arquivo, nome }` e preencher `#varianteCriada` apenas quando `ARQUIVO === arquivo`.
    *   Em `atualizarMarcoImpacto()`, limpar `#varianteCriada` e zerar o estado registrado sempre que `ARQUIVO` divergir do arquivo salvo (com guarda nula para harnesses sem `#varianteCriada`), cobrindo `abrir()`, `novo()`, `importarGodot()` e SSE sem editar `novo()` (`30/30` linhas).

#### 5. `web/app.js` (Modify)

*   **Type / Scope:** Módulo JS principal do editor (`457/500` linhas).
*   **Changes & Rationale:**
    *   No ramo `!completo` de `aplicar(completo, opcoes)`, atualizar `efeitoDoPainel = efeito` após `vfx_load_json` bem-sucedido e chamar `atualizarMarcador()`. Isso evita que `fila.js` (`efeito !== efeitoDoPainel`) bloqueie edições futuras após atualizações escalares sem reconstrução de DOM, mantendo `restaurarPainel()` (`aplicar(true, opcoes)`) intacto para rollback em erro.

#### 6. `web/painel3d.js` (Modify)

*   **Type / Scope:** Módulo JS do inspetor 3D.
*   **Changes & Rationale:**
    *   Em `numero3d()`, substituir `editar(...)` por `mudar(aplicarValor, false, true)` para que alterações em campos numéricos 3D atualizem o JSON no runtime e entrem no histórico de undo/redo sem reconstruir `#campos` (`campos.innerHTML = ""`).

#### 7. `web/painel.js` (Modify)

*   **Type / Scope:** Módulo JS do inspetor geral e 2D.
*   **Changes & Rationale:**
    *   Direcionar o input numérico `frames` para `mudar(..., false, true)`, evitando perda de foco/seleção ao clicar entre campos escalares, enquanto `duration`, `start` e `end` permanecem em `editar()` (`completo = true`) para atualizar `#timeline` e preservar `tests/test_ui_navegacao.js`.

#### 8. `docs/piloto-impacto.md` (Modify)

*   **Type / Scope:** Documentação operacional do piloto Marco 2.
*   **Changes & Rationale:**
    *   Atualizar a referência de commit nas linhas `3` e `14` para o hash pós-portão e ajustar o passo do roteiro (`L22-24`) removendo a instrução de reabrir manualmente a variante criada, mantendo o registro histórico da pré-validação de `bfd7b64` na linha `64`.

#### 9. `tests/test_marco_projetil.js`, `tests/test_ui_3d.js` e `tests/test_exports.py` (Modify)

*   **Type / Scope:** Suítes de teste Node e Python.
*   **Changes & Rationale:**
    *   `tests/test_marco_projetil.js`: adicionar cobertura do caminho de sucesso de `criarVarianteImpacto()` validando `PUT` -> `GET /vfx/` -> `abrir(arquivo)`, sincronização de `#efeitos.value`, exibição de `#varianteCriada` e limpeza ao trocar para outro efeito (`abrir`/`novo`).
    *   `tests/test_ui_3d.js`: adicionar asserção verificando que editar um campo `numero3d` mantém a identidade dos nós DOM em `#campos` (sem reconstrução entre cliques numéricos), preservando undo/redo e rollback.
    *   `tests/test_exports.py`: verificar a presença dos novos rótulos `#capturar` (`"Tira rápida"`) e `#exportar` (`"Exportar cena"`) e da regra de contraste `#compararImpacto > summary` em `web/shell.html`.

### Verification Gate

1.  `cmake --workflow --preset desktop && cmake --workflow --preset web`
2.  `python tools/check_rules.py`
3.  `python tests/test_git_check.py` e `git diff --check`
4.  Suítes Node (`tests/test_marco_projetil.js`, `tests/test_ui_3d.js`, `tests/test_ui_navegacao.js`, `tests/test_marco_impacto.js`, `tests/test_ux_lote2.js`) e Python (`tests/test_exports.py`).
