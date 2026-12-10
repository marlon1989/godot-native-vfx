# Execução e verificação com Codex

## Despacho

Use `-Worktree` para executar em um checkout vinculado existente. O Codex
desktop também pode preparar um worktree na abertura do chat. Use `-DryRun`
para conferir checkout, modelo, esforço e sandbox antes de despachar.

```powershell
pwsh -File tools/dispatch.ps1 'Corrigir o comparador' -Worktree 'C:\caminho\checkout' -DryRun
pwsh -File tools/dispatch.ps1 'Auditar o diff do comparador' -Worktree 'C:\caminho\checkout'
```

O despachante mantém as mesmas permissões no fallback de modelo. Escrita usa
`workspace-write`, com rede do shell desativada e aprovações não interativas.
Auditorias identificadas pelo papel ou pelo pedido usam `read-only`, assim
como `-ReadOnly`. O launcher headless deixa de carregar hooks e regras locais
de execução para manter o perfil de sandbox explícito nessas chamadas.
No Windows, ele prefere MXC e usa o sandbox `elevated` quando disponível
como alternativa. O ambiente precisa ter um desses sandboxes pronto.

Na ausência do advisor, Sol `medium` serve para tarefas rotineiras, Astra
para as críticas e revisões, Terra para inspeção visual e Luna para tarefas
mecânicas. `-Agent` e `-Effort` permitem fixar uma combinação ao comparar o
mesmo caso. Passe no pedido o comportamento a preservar e um caso que falhe
antes da correção. Para o fluxo visual, use o [piloto de impacto](piloto-impacto.md).

Para comparar Sol `medium` e `high`, use a revisão anterior a `5ff8771` como
caso histórico na seleção do quadro de impacto. Faça três réplicas por
esforço, com o mesmo pedido, toolchain e escopo de acesso, cada uma em um
checkout limpo. Use `-NoFallback` para manter o modelo e o esforço definidos.
Pontue se a tira inclui o flash do projétil no quadro 49 e se o portão passa.
Registre acertos na primeira entrega, tempo e tokens por réplica. O diff da
correção histórica e a sonda de pontuação ficam fora do contexto do agente.

## Portão local ou de CI

Rode `pwsh -NoProfile -File tools/verify.ps1` na máquina de desenvolvimento ou
no executor de CI preparado. Ele verifica o despachante, executa o workflow
desktop antes do web e valida o diff. Os testes gráficos nativos requerem um
ambiente com contexto OpenGL. O preset web usa o `parse_check` do desktop.

Em um checkout novo, configure as dependências via ambiente:

| Variável | Uso |
| --- | --- |
| `CC` | Compilador C desktop, como GCC ou Clang. |
| `VFX_RAYLIB_SOURCE_DIR` | Pasta com as fontes do raylib 6.2. |
| `EMSDK` | Instalação do Emscripten SDK. Ativar o SDK normalmente define esta variável. |
| `VFX_EMSCRIPTEN_TOOLCHAIN` | Caminho do `Emscripten.cmake` para instalações alternativas. Tem prioridade sobre `EMSDK`. |

O ambiente também precisa de CMake 3.25 ou superior, Ninja, Node, Python com
Pillow e PowerShell. Os presets reconhecem a instalação local em `C:/raylib`
quando os caminhos acima ficam por conta do ambiente padrão no Windows.
Use um build novo ao trocar de compilador ou toolchain.

## Hook Stop opcional

Em uma sessão interativa de edição, ative `VFX_VERIFY_ON_STOP=1` no ambiente
antes de iniciar o Codex e revise o hook local em `/hooks`. O portão grava
`build/verify.sha256` ao passar para o mesmo conteúdo de checkout verificado
no início. O hook consulta esse recibo e pede uma continuação se a evidência
estiver ausente ou desatualizada. Se a nova passagem continuar sem recibo,
ele informa a falha sem repetir o pedido.
