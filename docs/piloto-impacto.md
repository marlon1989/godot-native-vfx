# Marco 2 — Piloto de impacto 3D

Estado: coleta pendente. Referência do editor: `fab1933`. Validação técnica e
observações com artistas são registradas em seções distintas.

## Preparação

- O coordenador confirma os dois artistas, os horários, o brief real, a
  referência visual e os assets liberados. Registra aqui o brief e a lista de
  assets antes da primeira tentativa. Os participantes são identificados como
  A e B.
- Cada tentativa começa num projeto Godot 4.7.2 Forward+ limpo com
  `RunMarcoImpacto.tscn` e `RunMarcoImpacto.gd` na raiz. Cada tentativa no
  editor usa uma cópia local de `fab1933`, com `vfx/` e downloads próprios.
  O servidor é iniciado na raiz da cópia com `python server/serve.py --port
  8765` e aberto em `http://127.0.0.1:8765/`. Encerrar o servidor ao trocar
  de cópia. O preparo do ambiente acontece antes da medição.
- A entrega comum é um impacto 3D visível de aproximadamente um segundo,
  com duas alternativas que se distinguem em cor ou intensidade. O artista
  compara as duas no mesmo enquadramento e identifica a escolhida. No editor,
  vale o perfil do preset de 60 quadros, com câmera e seed fixas.
- No editor, `Criar variante` já abre a variante criada; ao alternar entre
  arquivos salvos, confirmar duas legendas distintas e atuais antes de
  capturar. Conferir o ID no ZIP e no `.tscn` e extrair no destino
  `res://` indicado. Abrir o projeto Godot para importar os recursos.
- Executar a cena hospedeira com
  `godot --path <projeto> res://RunMarcoImpacto.tscn -- res://<pasta>/<id>.tscn`.
  No Windows, usar o caminho do executável console de Godot 4.7.2. Pressionar
  Enter duas vezes, aguardando a dissipação entre disparos. O observador
  confirma que os dois disparos foram visíveis, a câmera e o ambiente foram
  preservados e o log está livre de erros referentes ao efeito.

## Coleta

O observador registra o tempo do início da edição ao segundo disparo válido,
com limite de 45 min por tentativa. Registra também o primeiro disparo, o
retrabalho, os bloqueios e as ajudas. Esclarecer o brief faz parte da sessão.
Orientação operacional torna a tentativa assistida. Se o prazo acabar antes
da entrega, registrar a tentativa como incompleta. Ao final, pedir ao artista
o motivo da escolha e o ponto de maior atrito.

| Artista | Ordem | Processo | Primeiro disparo | Segundo disparo | Resultado | Evidências e atritos |
| --- | --- | --- | --- | --- | --- | --- |
| A | 1 | Editor | — | — | Pendente | — |
| A | 2 | Habitual | — | — | Pendente | — |
| B | 1 | Habitual | — | — | Pendente | — |
| B | 2 | Editor | — | — | Pendente | — |

## Aceite e fechamento

O fluxo é aceito quando os dois artistas completam a tentativa no editor
sem ajuda operacional, na primeira execução ou em reteste completo. Os
tempos das quatro primeiras tentativas são descritivos. Registrar retestes
em separado. Se faltar participante ou ambiente, manter a coleta pendente
e preservar as tentativas válidas.

Priorizar bloqueios reproduzíveis por perda de trabalho e depois por
impedimento da entrega. Submeter cada lote de correção à aprovação, provar
a falha antes da mudança e aplicar a revisão exigida pelo repositório.
Depois da correção, o artista afetado repete em ambiente limpo.

## Validação técnica

### Cenário automatizado

Execute a partir da raiz com o build web atualizado, Python com `playwright`
e `Pillow`, Chromium do Playwright e Godot 4.7.2 oficial com GPU Forward+.
Instale o Chromium com `python -m playwright install chromium` se necessário.

```powershell
cmake --workflow --preset web
python -m tools.piloto_impacto --godot 'C:\caminho\Godot_v4.7.2-stable_win64_console.exe'
```

O servidor usa uma porta local livre e uma pasta descartável de efeitos.
O Chromium salva `piloto_a`, cria `piloto_b` pelo botão **Criar variante**,
altera o azul do clarão e captura as duas tiras. O teste confere câmera,
seed, duração, legendas e diferença de pixels. Em seguida, valida o ID, a
cor editada e os recursos de `piloto_b.zip`, importa a cena em um projeto
limpo e mede dois disparos separados por um retorno ao fundo no Godot.

O comando imprime a pasta de evidências e aceita `--saida` para escolher
um diretório novo. Confira `comparador.png`, `tiras.json`, as capturas
`godot-*.png`, os logs e `resultado.json`. Em caso de falha, as evidências já
geradas ficam disponíveis. A coleta com artistas continua seguindo a seção
**Coleta**.

### Validação manual registrada

Em 2026-11-27, com `bfd7b64` e dados descartáveis, o Chromium reabriu
`pf_a` e `pf_b` e gerou duas tiras distintas. A criação duplicada de
`pf_a` retornou HTTP 412 e preservou os bytes do arquivo. O ZIP
`pf_b.zip` continha a cena escolhida e a textura, referenciada em
`res://vfx/preflight/pf_b/Textures/Texture04.png`.

No Godot 4.7.2 oficial, Forward+, o ZIP importado no destino indicado
renderizou dois disparos, sem erros nos logs de importação e execução.
Dos 125 quadros gravados a 60 FPS, o primeiro e o quadro 63 mostraram só
o fundo. Os quadros 3 e 69 tiveram 9.787 pixels diferentes do fundo cada.
Esta validação fica fora da coleta com artistas.

O portão final inclui os workflows desktop e web,
`python tools/check_rules.py`, `python tests/test_git_check.py` e
`git diff --check`.
