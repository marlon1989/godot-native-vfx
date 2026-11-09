---
type: Gotcha
title: "Escrita de estado depois do await sem reconferir a geração"
tier: semantic
applies_to: ["web/**/*.js"]
paths: ["web/abertura.js", "web/app.js", "web/fila.js", "web/carga_shaders.js"]
enforced_by: none
abstract: "Função async que escreve estado global depois de um await precisa reconferir geracao/documento; a chamada superada que termina por último sobrescreve a nova."
summary: "Quatro sessões acharam a mesma forma: o guard de geração existe na entrada ou em parte das linhas, mas não cobre toda a escrita após o await. Cada linha de escrita depois de um await é um ponto de corrida próprio."
evidence_count: 4
supporting_sessions: [2026-11-08-05, 2026-11-08-07, 2026-11-08-08, 2026-11-09-01]
valid_from: 2026-11-09T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: [_rules/test-policy.md, procedures/ciclo-lote-tdd-e-oraculo.md]
cited_by: [decisions/0002-rollback-de-abertura-encadeada.md]
---

# Escrita de estado depois do `await` sem reconferir a geração

## A forma
Toda função async de `web/` que escreve estado compartilhado (`ARQUIVO`, `salvo`, `emAbertura`, `efeito`, `selecionada`, a mensagem de erro e a pilha do histórico) tem um ponto de corrida por **linha de escrita**, não por função. O guard na entrada (`const minha = ++geracao`) não protege nada depois do `await`: a chamada superada volta do await e sobrescreve o que a chamada nova já gravou.

## Como cai na prática
- A escrita fica fora do `if (minha === geracao)` por uma linha só (`emAbertura = null` em `web/abertura.js:26`; o mutante sobreviveu em M1).
- O ramo de falha reaplica estado sem reconferir (`restaurarAbertura`).
- A chamada superada apaga a mensagem de erro da nova (404 de shader).
- A carga superada é descartada em silêncio, sem registro.

## Como verificar
1. Liste cada `await` da função e cada escrita depois dele.
2. Para cada escrita, aplique o mutante que remove o guard e rode o teste novo sozinho; se o teste passa, o caso tem só uma chamada em voo. Escreva o caso com duas, a superada terminando por último.
3. O guard tem de cobrir a escrita, não a função.
