# Lote 1: Blindagem de `#erro`, Limpeza de `#tira`, Topo Fixo e Foco em `Tab`

## 1. Contexto e Evidência (Auditoria QA Edge `http://127.0.0.1:8765/`)
- **Workstream:** `qa-edge-ui-e-paridade-editor-v020`
- **Rota:** `js` (`standard_feature_coder`) — Maker `GPT-6.2 Sol (high)` via `tools/dispatch.ps1` (toca `> 2` arquivos: `web/shell.html`, `web/app.js`, `web/fila.js`, `web/abertura.js`, `web/painel.js`, `web/efeito.js` + testes); Checker `GPT-6.2 Astra (high)` (`gate_judge_auditor`, `-s read-only`, `-MakerEng 59`).
- **Problemas Observados no Edge (WebGL2):**
  1. **Banner `#erro` bloqueia a barra superior (`Novo`, `Salvar`, `#efeitos`):** Em `web/shell.html:14-15`, `#erro` usa `position: fixed; top: 0; left: 0; right: 0; z-index: 3`, cobrindo o topo de `#painel` (`y: 0..29` px) e interceptando cliques sem botão para fechar.
  2. **Tira `#tira` permanece obsoleta após trocar/importar efeito:** Após `Capturar tira` em `teste.json`, trocar para `aura.json` ou usar `Importar Godot` mantém a `<img>` antiga (`naturalW: 2560`) visível em `#painel` (~180 px).
  3. **Perda de foco e valor digitado no `Tab` (`duration` → `seed`):** Ao editar `duration` e teclar `Tab`, o `change` dispara `editar` → `aplicar(true)` → `remontarPainel()` (`web/app.js:38`) → `montarPainel()` (`web/painel.js:26-42`), destruindo `#campos` após `carregarShaders()` e perdendo o foco e o texto já digitado em `seed`.
  4. **Topo do `#painel` rola para fora da viewport e mensagens vazam detalhes internos:** Ao rolar efeitos longos ou com tira aberta, `#efeitos`/`Novo`/`Salvar`/`Importar Godot` somem da tela; erros exibem prefixos `linha N: ` ou `set_param(...)`.
  5. **Console `404` em `/favicon.ico`:** Todo carregamento/reload gera `404` no Edge.

## 2. Requisitos Técnicos e Contrato
1. **Banner `#erro` não-bloqueante, estado próprio e botão `#fecharErro` (`web/shell.html`, `web/app.js`, `web/fila.js`, `web/abertura.js`, `web/painel.js`, `web/efeito.js`):**
   - Tirar `#erro` de cima da barra de ações de `#painel` (ex.: faixa dedicada na grid fora de `position: fixed` sobre `#painel`), mantendo `display: none` quando vazio.
   - Estruturar `#erro` com nó dedicado de texto (`#erroTexto`) e botão explícito `#fecharErro` (`✕`) que limpa `mostrar("")` sem que `mostrar()` sobrescreva `barraDeErro.textContent`.
   - Guardar a mensagem bruta em `ultimoErro` (para `fila.js:38`, `abertura.js:41`, `irPara` em `app.js:99` e rollback de `novo()` em `app.js:163`, além de `campoDoErro(msg)` em `marcarCampo()`). Exibir em `#erroTexto` e no `title` do campo marcado (`web/painel.js:398`) a versão amigável (`formatarErroUI(msg)` sem `linha N: ` nem `set_(?:param|uniform)\([^)]+\): `).
   - Limpar `#erro` na troca/criação/importação aceita (preservando eventual aviso pós-`doisQuadros()` em `app.js:59`) e conservar o motivo bruto em caso de recusa.
2. **Topo fixo no `#painel` (`web/shell.html`):**
   - Agrupar as duas linhas `.topo` num único container `.topo-fixo` (`position: sticky; top: 0; background: #222; z-index: 2`) no topo de `#painel`.
3. **Ciclo de vida da `#tira` com guarda de geração (`web/shell.html`, `web/painel.js`, `web/app.js`, `web/abertura.js`):**
   - Extrair `limparTira()` em `web/painel.js` (revoga `blob:` via `URL.revokeObjectURL` e executa `img.removeAttribute("src")`) e adicionar botão `#fecharTira` ("Fechar tira") visível apenas quando `#tira[src]` existir.
   - Chamar `limparTira()` **somente após aceite na geração vigente**: em `abrir()` (`abertura.js:26`, `minha === geracao` após `aplicarTroca()`), em `novo()` (conferindo geração antes de limpar ou fazer rollback após `aplicar(true)` / `doisQuadros()`), e em `importarGodot()` (após `irPara()` retornar `true` na geração vigente). Operação recusada conserva a tira e mostra motivo; operação superada não limpa a tira nem sobrescreve o banner da vencedora.
4. **Preservação de foco e valor pendente em `montarPainel()` (`web/app.js`, `web/painel.js`):**
   - Passar intenção explícita de preservar foco apenas em remontagem intra-documento (`aplicar(true, { preservarFoco: true })` vindo de `editar`/`mudarAgora`, nunca em `abrir()`, `novo()` ou `irPara()`/`importarGodot()`).
   - Quando `preservarFoco` for verdadeiro e o foco estiver dentro de `#campos`, capturar `{ camada, campo, valorPendente, selectionStart, selectionEnd }` antes de `campos.innerHTML = ""` e restaurar `.focus()`, valor pendente e seleção no novo controle equivalente sem disparar `change` prematuro (e sem copiar texto pendente para outro documento na importação/troca).
5. **Favicon neutro (`web/shell.html`):**
   - Adicionar `<link rel="icon" href="data:,">` em `<head>` de `web/shell.html`.

## 3. Testes e Prova de Mutante (TDD Red-Green-Revert)
- **`tests/test_exports.py`:**
  - Verificar `<link rel="icon"`, `#fecharErro`, `#erroTexto`, `#fecharTira`, ambas as barras `.topo` dentro de `.topo-fixo` sticky, e ausência de `#erro` com `position: fixed` sobrepondo `#painel`.
- **`tests/test_palco_tira.js`:**
  - Testar `#fecharTira`, `abrir()` aceito (limpa tira), `abrir()` recusado (conserva tira e mostra erro), `abrir()` superado (banner e tira ficam sob controle da vencedora), `novo()` aceito e recusado, e `importarGodot()` aceito (preservando aviso de shader pós-`doisQuadros()`).
- **Novo `tests/test_ui_navegacao.js` (Node `vm`):**
  - Erro → rollback (`novo()` recusado e `editar` recusado) → segundo erro → `#fecharErro`, verificando permanência de `#fecharErro`, marcação do campo via `ultimoErro`, `title` amigável e limpeza total ao fechar;
  - `Tab` `duration` → `seed` com `carregarShaders` atrasado: digitar novo valor em `seed` antes de `montarPainel()` concluir e verificar foco, valor pendente preservado e gravação no modelo após `change`; testar também importação com `seed` pendente no efeito anterior garantindo que **não** copia o valor para o efeito importado.
- **Mutantes obrigatórios (mortos pelos testes novos sozinhos):**
  - Mutar remoção de `limparTira()` em `importarGodot()` (`web/app.js`);
  - Mutar remoção da preservação de valor pendente em `montarPainel()` (`web/painel.js`);
  - Mutar remoção da guarda de geração antes de `limparTira()` em `novo()`/`abrir()` ou sobreescrita direta de `barraDeErro.textContent` em `mostrar()`.

## 4. Limites e Portão Verde
- `tools/check_rules.py`: funções `<= 30L` (`novo()` já tem `30L` — extrair helper antes de adicionar linha!), arquivos `<= 500L` (`web/painel.js` hoje em `415L`), `<= 4` parâmetros.
- `tests/test_exports.py`: todo `<script>` em `web/` carregado em `web/shell.html`.
- Portão: `cmake --workflow --preset desktop && cmake --workflow --preset web` + `python tools/check_rules.py` + `python tests/test_git_check.py` (`exit 0`).
