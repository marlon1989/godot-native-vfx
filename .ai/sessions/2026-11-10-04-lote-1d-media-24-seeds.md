---
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote 1.d em 83b75ca: subitem d do AoE pela média de 24 seeds (critério trocado por decisão do usuário após ver 12 seeds); aprovado (2,94, 2,92, 2,25); portão desktop 80/80, web 1/1, check_rules 0."
summary: "Sessão 2026-11-10-04. Subitem d (AoE01 q45, cor média, tolerância 6, luma >= fundo+20) passa de seed 1 para média de 24 seeds (100000k+7, k=1..24) dos dois lados. Motivo: variação entre seeds do Godot (vermelho 73,7 a 89,0) maior que a tolerância. Maker e checker em Fable 5.2. Checker BLOCK só por registro (LEIAME: recaptura era seed 100007, não seed 1); corrigido. Commit 83b75ca. Não verificado depois da correção: comparador ponta a ponta (revisão automática bloqueou), RunRef ALL no Godot. Seed 1 pelo critério antigo segue FALHA, não remedida."
keep_tokens: "83b75ca, lote 1.d, subitem d, 24 seeds, 100000k+7, TOL_COR 6, LIMIAR_COR 20, 2,94 2,92 2,25, seed 100007, RunRef ALL"
redaction_gate: clean [measured] (grep de fallback sobre task.md, PROJECT_MEMORY.md e este snapshot, gitleaks ausente; saída vazia, exit 1)
---

# Sessão 2026-11-10-04: lote 1.d (subitem d pela média de 24 seeds)

## Decisão
- Critério trocado por decisão do usuário, após ver a variação entre seeds (12 seeds medidas antes da troca).
- Tolerância 6 e limiar 20 mantidos; `src/` intacto.

## Medição
- [measured] 24 seeds: nossa (84,15, 119,58, 156,23), Godot (81,22, 116,66, 153,98), diferença (2,94, 2,92, 2,25): aprovado.
- [measured] Seed a seed, 11 das 24 passam de 6 em algum canal.
- [reported] Pelo critério antigo (seed 1 só): FALHA (10,14, 11,21, 10,77), não remedida neste lote.

## Auditoria
- Checker Fable 5.2: BLOCK por registro. LEIAME dizia "seed k = 1" para a recaptura; era seed 100007. Corrigido.
- LOWs não corrigidos: cabeçalho de `comparar_aoe.py` ainda diz que nenhum parâmetro mudou depois de medir; posição de linha em `RunRef.gd`.

## Portão antes do commit
- [measured] desktop exit 0, 100% of 80; web exit 0, 100% of 1; `python tools/check_rules.py` 0 violações, 0 exceções.
- [measured] `python tests/test_comparar_aoe.py` OK, 28 testes.

## Não verificado
- Comparador de ponta a ponta depois da correção (revisão automática bloqueou a chamada).
- `RunRef.gd` com `ALL` rodando no Godot (sem teste automatizado; evidência são as capturas).

## Commit
- `83b75ca` Medicao: subitem d do AoE pela media de 24 seeds (lote 1.d).
