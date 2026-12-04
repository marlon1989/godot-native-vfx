"""Confere os limites estruturais e as fontes de aleatoriedade e tempo do runtime.

Regras: func-len (<= 30 linhas), params (<= 4 parâmetros), file-len (<= 500 linhas) e no-comments (ratchet).
Escopo: os `paths` da regra (src, web, server, shaders, tests) em .c .h .js .py .fs .vs.
Python usa ast/tokenize; C, GLSL e JS usam casamento de chaves e varredura léxica sobre o texto.

Exceções estruturais só no arquivo .vfx-check-waivers; teto de comentários em .vfx-comment-baseline.json.
Uso: python tools/check_rules.py [--explain] [--init-comment-baseline | --update-comment-baseline] [arquivos...]
"""
import ast
import io
import json
import re
import sys
import tokenize
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
PASTAS = ["src", "web", "server", "shaders", "tests"]
EXTS = {".c", ".h", ".js", ".py", ".fs", ".vs"}
FORA = ["tests/fixtures/"]
LIMITES = {"func-len": 30, "params": 4, "file-len": 500, "runtime-nondeterminism": 0}
WAIVERS = ".vfx-check-waivers"
COMMENT_BASELINE = ".vfx-comment-baseline.json"
EXPLICA = {
    "func-len": "Função com mais de 30 linhas. Extraia passos em funções com nome (early return, guardas); "
                "não junte linhas para burlar a contagem.",
    "params": "Mais de 4 parâmetros. Agrupe os que andam juntos numa struct/objeto ou divida a função.",
    "file-len": "Arquivo com mais de 500 linhas (extrair módulo ao chegar a 450). Separe por responsabilidade.",
    "no-comments": "Comentário não permitido (use código claro, docstrings em .py ou @range/@color em uniform "
                   "de .fs/.vs).",
    "runtime-nondeterminism": "Use a seed e o frame do efeito para simular em vez do RNG global ou do relógio.",
}
CHAVE_NAO_FUNCAO = {"if", "for", "while", "switch", "catch", "with", "return", "sizeof", "do", "else"}
NOQA_RE = re.compile(r"^#\s*noqa\b", re.I)
GLSL_DIRECTIVE_RE = re.compile(
    r"^//\s*@(?:range\s+[-+]?\d+(?:\.\d+)?\s+[-+]?\d+(?:\.\d+)?|color)\s*$"
)
C_TOK_RE = re.compile(
    r'"(?:\\(?:\r\n|.)|[^"\\\n])*"|\'(?:\\(?:\r\n|.)|[^\'\\\n])*\'|(//[^\r\n]*|/\*.*?\*/)',
    re.S,
)
RUNTIME_SOURCES = r"(?:rand|srand|GetRandomValue|SetRandomSeed|LoadRandomSequence|GetTime|GetFrameTime|time|clock)"
RUNTIME_NONDETERMINISM = re.compile(
    rf"\b{RUNTIME_SOURCES}\s*\(|&[ \t]*{RUNTIME_SOURCES}\b|"
    rf"^[ \t]*#[ \t]*define[ \t]+\w+(?:\([^\n]*?\))?[ \t]+{RUNTIME_SOURCES}\b",
    re.M,
)
JS_REGEX_RE = re.compile(r"/(?:\\.|\[(?:\\.|[^\]\\\n])*\]|[^/\\\n\[])+/[a-z]*")
JS_BASE_RE = re.compile(
    r'(\s+)|(//[^\r\n]*|/\*.*?\*/)|(/)|([A-Za-z_$][\w$]*)'
    r'|\+\+|--|([=(,\[!:&|?;{}~+\-*%^<>])'
    r'|"(?:\\(?:\r\n|.)|[^"\\\n])*"|\'(?:\\(?:\r\n|.)|[^\'\\\n])*\'|`(?:\\.|[^`\\])*`',
    re.S,
)
JS_REGEX_KW = {"return", "case", "throw", "in", "of", "typeof", "void", "delete", "new", "else", "do"}


def limpar(texto, js):
    """Troca comentários, strings e diretivas por espaços, mantendo as quebras de linha."""
    padrao = r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\''
    padrao += r"|`(?:\\.|[^`\\])*`" if js else r"|^[ \t]*#[^\n]*(?:\\\n[^\n]*)*"
    return re.sub(padrao, lambda m: re.sub(r"[^\n]", " ", m.group(0)), texto, flags=re.S | re.M)


def fecha(t, i, abre, fim):
    """Índice do delimitador que fecha o aberto em t[i]."""
    nivel = 0
    for j in range(i, len(t)):
        nivel += (t[j] == abre) - (t[j] == fim)
        if nivel == 0:
            return j
    return len(t) - 1


def abre_par(t, i):
    """Índice do '(' que casa com o ')' em t[i]."""
    nivel = 0
    for j in range(i, -1, -1):
        nivel += (t[j] == ")") - (t[j] == "(")
        if nivel == 0:
            return j
    return 0


def contar_params(lista):
    lista = lista.strip()
    if lista in ("", "void"):
        return 0
    nivel, n = 0, 1
    for ch in lista:
        nivel += ch in "([{" and 1 or (ch in ")]}" and -1 or 0)
        n += ch == "," and nivel == 0
    return n


def cabecalho(t, i, js):
    """(nome, params) se a '{' em t[i] abre uma função; senão None."""
    antes = t[:i].rstrip()
    if js and antes.endswith("=>"):
        return arrow(antes[:-2].rstrip())
    if not antes.endswith(")"):
        return None
    p = abre_par(antes, len(antes) - 1)
    m = re.search(r"([A-Za-z_$][\w$]*)\s*$", antes[:p])
    if not m or m.group(1) in CHAVE_NAO_FUNCAO:
        return None
    return m.group(1), contar_params(antes[p + 1:-1]), m.start(1)


def arrow(antes):
    """(nome, params, início) de 'x =>' ou '(a, b) =>'; o nome vem de 'nome =' ou 'nome:' antes."""
    if antes.endswith(")"):
        p = abre_par(antes, len(antes) - 1)
        lista, resto = antes[p + 1:-1], antes[:p]
    else:
        m = re.search(r"([A-Za-z_$][\w$]*)\s*$", antes)
        lista, resto = (m.group(1), antes[:m.start()]) if m else ("", antes)
    m = re.search(r"([A-Za-z_$][\w$]*)\s*[:=]\s*(?:async\s*)?$", resto)
    return (m.group(1) if m else "<arrow>"), contar_params(lista), len(resto)


def funcoes_chaves(texto, js):
    t = limpar(texto, js)
    nivel_c, achadas = 0, []
    for i, ch in enumerate(t):
        if ch == "}":
            nivel_c -= 1
        if ch != "{":
            continue
        cab = cabecalho(t, i, js) if (js or nivel_c == 0) else None
        if cab and cab[0] == "function":
            cab = None if nivel_c == 0 and t[:cab[2]].rstrip().endswith("(") else ("<anon>",) + cab[1:]
        nivel_c += 1
        if cab:
            ini = t.count("\n", 0, cab[2]) + 1
            achadas.append((cab[0], ini, t.count("\n", 0, fecha(t, i, "{", "}")) + 1, cab[1]))
    return achadas


def funcoes_py(texto):
    achadas = []
    for no in ast.walk(ast.parse(texto)):
        if isinstance(no, (ast.FunctionDef, ast.AsyncFunctionDef, ast.Lambda)) and hasattr(no, "name"):
            a = no.args
            n = len(a.posonlyargs) + len(a.args) + len(a.kwonlyargs) + bool(a.vararg) + bool(a.kwarg)
            n -= bool(a.args) and a.args[0].arg in ("self", "cls")
            ini = min([no.lineno] + [d.lineno for d in no.decorator_list])
            achadas.append((no.name, ini, no.end_lineno, n))
    return achadas


def violacoes_runtime(rel, texto):
    if not re.fullmatch(r"src/vfx\w*\.[ch]", rel):
        return []
    codigo = C_TOK_RE.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), texto)
    return [(rel, None, "runtime-nondeterminism", 1, codigo.count("\n", 0, m.start()) + 1)
            for m in RUNTIME_NONDETERMINISM.finditer(codigo)]


def violacoes(rel, texto):
    out = violacoes_runtime(rel, texto)
    linhas = texto.count("\n") + (not texto.endswith("\n"))
    if linhas > LIMITES["file-len"]:
        out.append((rel, None, "file-len", linhas, 1))
    sufixo = Path(rel).suffix
    funcs = funcoes_py(texto) if sufixo == ".py" else funcoes_chaves(texto, sufixo == ".js")
    for nome, ini, fim, n in funcs:
        if fim - ini + 1 > LIMITES["func-len"]:
            out.append((rel, nome, "func-len", fim - ini + 1, ini))
        if n > LIMITES["params"]:
            out.append((rel, nome, "params", n, ini))
    return out


def contar_py(texto):
    total, primeira = 0, 0
    for t in tokenize.generate_tokens(io.StringIO(texto).readline):
        if t.type != tokenize.COMMENT:
            continue
        if (t.start == (1, 0) and t.string.startswith("#!")) or NOQA_RE.match(t.string):
            continue
        total += 1
        primeira = primeira or t.start[0]
    return total, primeira


def glsl_permitido(texto, pos, com):
    if not GLSL_DIRECTIVE_RE.match(com):
        return False
    ini = texto.rfind("\n", 0, pos) + 1
    return texto[ini:pos].lstrip().startswith("uniform ")


def contar_c(texto, glsl):
    total, primeira = 0, 0
    for m in C_TOK_RE.finditer(texto):
        com = m.group(1)
        if not com or (glsl and glsl_permitido(texto, m.start(1), com)):
            continue
        total += 1
        primeira = primeira or texto.count("\n", 0, m.start(1)) + 1
    return total, primeira


def contar_js(texto):
    total, primeira, pos, pode_regex, n = 0, 0, 0, True, len(texto)
    while pos < n:
        m = JS_BASE_RE.match(texto, pos)
        if not m:
            pos, pode_regex = pos + 1, False
            continue
        pos, g = m.end(), m.lastindex
        if g == 2:
            total += 1
            primeira = primeira or texto.count("\n", 0, m.start(2)) + 1
        elif g == 3:
            mr = JS_REGEX_RE.match(texto, m.start(3)) if pode_regex else None
            pos, pode_regex = (mr.end(), False) if mr else (pos, True)
        elif g == 4:
            pode_regex = m.group(4) in JS_REGEX_KW
        elif g == 5:
            pode_regex = True
        elif g is None:
            pode_regex = False
    return total, primeira


def contar_comentarios(rel, texto):
    """Retorna (total_proibidos, primeira_linha) de comentários no arquivo."""
    sufixo = Path(rel).suffix
    if sufixo == ".py":
        return contar_py(texto)
    if sufixo in (".c", ".h", ".fs", ".vs"):
        return contar_c(texto, sufixo in (".fs", ".vs"))
    if sufixo == ".js":
        return contar_js(texto)
    return 0, 0


def ler_waivers():
    arq = RAIZ / WAIVERS
    if not arq.exists():
        return set(), []
    aceitos, erros = set(), []
    for k, linha in enumerate(arq.read_text(encoding="utf-8").splitlines(), 1):
        corpo, _, motivo = linha.partition("#")
        if not corpo.strip():
            continue
        partes = corpo.split()
        if len(partes) != 2 or partes[1] not in LIMITES or not motivo.strip():
            erros.append(f"{WAIVERS}:{k}: formato '<caminho>[:<nome>] <regra>  # motivo' inválido")
            continue
        aceitos.add((partes[0], partes[1]))
    return aceitos, erros


def ler_baseline_comentarios():
    arq = RAIZ / COMMENT_BASELINE
    if not arq.exists():
        return {}
    dados = json.loads(arq.read_text(encoding="utf-8"))
    return {str(k): int(v) for k, v in dados.items()}


def gravar_baseline_comentarios(dados):
    texto = json.dumps(dados, indent=2, sort_keys=True) + "\n"
    (RAIZ / COMMENT_BASELINE).write_text(texto, encoding="utf-8")


def cmd_baseline(atualizar):
    anterior = ler_baseline_comentarios() if atualizar else {}
    novo, erros = {}, []
    for p in arquivos([]):
        rel = p.relative_to(RAIZ).as_posix()
        n, _ = contar_comentarios(rel, p.read_text(encoding="utf-8"))
        if atualizar and n > anterior.get(rel, 0):
            erros.append(f"{rel}: comentários aumentaram ({n} > {anterior.get(rel, 0)})")
        elif n > 0:
            novo[rel] = n
    if erros:
        for e in erros:
            print(e)
        return 1
    gravar_baseline_comentarios(novo)
    print(f"{COMMENT_BASELINE}: {len(novo)} arquivos")
    return 0


def checar_arquivo(p, aceitos, baseline, full_tree):
    rel = p.relative_to(RAIZ).as_posix()
    texto = p.read_text(encoding="utf-8")
    usados, achadas, erros = set(), [], []
    for v in violacoes(rel, texto):
        chave = (rel if v[1] is None else f"{rel}:{v[1]}", v[2])
        (usados.add(chave) if chave in aceitos else achadas.append(v))
    n, linha = contar_comentarios(rel, texto)
    teto = baseline.get(rel, 0)
    if n > teto:
        achadas.append((rel, None, "no-comments", n, linha))
    elif full_tree and rel in baseline and n < teto:
        erros.append(f"{COMMENT_BASELINE}: teto folgado para {rel} ({n} < {teto}); rode --update-comment-baseline")
    return usados, achadas, erros


def erros_baseline(baseline, vistos):
    erros = []
    for rel, teto in sorted(baseline.items()):
        if teto <= 0:
            erros.append(f"{COMMENT_BASELINE}: remova entrada <= 0 para {rel} ({teto})")
        elif rel not in vistos:
            erros.append(f"{COMMENT_BASELINE}: arquivo ausente {rel}; rode --update-comment-baseline")
    return erros


def arquivos(args):
    if args:
        return [Path(a).resolve() for a in args]
    todos = (p for d in PASTAS for p in sorted((RAIZ / d).rglob("*")) if p.suffix in EXTS and p.is_file())
    return [p for p in todos if not any(p.relative_to(RAIZ).as_posix().startswith(f) for f in FORA)]


def main(argv):
    if "--init-comment-baseline" in argv:
        return cmd_baseline(False)
    if "--update-comment-baseline" in argv:
        return cmd_baseline(True)
    explicar = "--explain" in argv
    args = [a for a in argv if a != "--explain"]
    aceitos, erros = ler_waivers()
    baseline = ler_baseline_comentarios()
    usados, achadas, vistos = set(), [], set()
    for p in arquivos(args):
        vistos.add(p.relative_to(RAIZ).as_posix())
        u, a, e = checar_arquivo(p, aceitos, baseline, not args)
        usados |= u
        achadas += a
        erros += e
    if not args:
        erros += erros_baseline(baseline, vistos)
    for rel, nome, regra, valor, linha in achadas:
        alvo = f" {nome}()" if nome else ""
        teto = baseline.get(rel, 0) if regra == "no-comments" else LIMITES[regra]
        print(f"{rel}:{linha}:{alvo} {regra} {valor} > {teto}")
        if explicar:
            print(f"    {EXPLICA[regra]}")
    erros += [f"{WAIVERS}: exceção sem violação (remova): {a} {r}" for a, r in sorted(aceitos - usados)]
    for e in erros:
        print(e)
    print(f"{len(achadas)} violações, {len(usados)} exceções usadas")
    return 1 if achadas or erros else 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main(sys.argv[1:]))
