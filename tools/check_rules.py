"""T3: confere os limites de .ai/_rules/coding-standards.md que dá para medir sem compilador.

Regras: func-len (função <= 30 linhas, da assinatura à chave/linha final, inclusive),
params (<= 4 parâmetros) e file-len (arquivo <= 500 linhas).
Escopo: os `paths` da regra (src, web, server, shaders, tests) em .c .h .js .py .fs .vs.
Python usa o ast; C, GLSL e JS usam casamento de chaves sobre o texto sem comentários e strings.

Exceções só no arquivo .vfx-check-waivers, escrito pelo usuário (esta ferramenta nunca o grava):
    <caminho>:<nome> <regra>  # motivo obrigatório     (file-len usa <caminho> sem :<nome>)
Uso: python tools/check_rules.py [--explain] [arquivos...]   exit 0 = sem violação, 1 = violações.
"""
import ast
import re
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
PASTAS = ["src", "web", "server", "shaders", "tests"]
EXTS = {".c", ".h", ".js", ".py", ".fs", ".vs"}
FORA = ["tests/fixtures/"]
LIMITES = {"func-len": 30, "params": 4, "file-len": 500}
WAIVERS = ".vfx-check-waivers"
EXPLICA = {
    "func-len": "Função com mais de 30 linhas. Extraia passos em funções com nome (early return, guardas); "
                "não junte linhas para burlar a contagem.",
    "params": "Mais de 4 parâmetros. Agrupe os que andam juntos numa struct/objeto ou divida a função.",
    "file-len": "Arquivo com mais de 500 linhas (extrair módulo ao chegar a 450). Separe por responsabilidade.",
}
CHAVE_NAO_FUNCAO = {"if", "for", "while", "switch", "catch", "with", "return", "sizeof", "do", "else"}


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
            # '(function () {' no nível 0 é o embrulho do módulo (IIFE), não uma função da regra.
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


def violacoes(rel, texto):
    out = []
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


def arquivos(args):
    if args:
        return [Path(a).resolve() for a in args]
    todos = (p for d in PASTAS for p in sorted((RAIZ / d).rglob("*")) if p.suffix in EXTS and p.is_file())
    return [p for p in todos if not any(p.relative_to(RAIZ).as_posix().startswith(f) for f in FORA)]


def main(argv):
    explicar = "--explain" in argv
    aceitos, erros = ler_waivers()
    usados, achadas = set(), []
    for p in arquivos([a for a in argv if a != "--explain"]):
        rel = p.relative_to(RAIZ).as_posix()
        for v in violacoes(rel, p.read_text(encoding="utf-8")):
            chave = (rel if v[1] is None else f"{rel}:{v[1]}", v[2])
            (usados.add(chave) if chave in aceitos else achadas.append(v))
    for rel, nome, regra, valor, linha in achadas:
        alvo = f" {nome}()" if nome else ""
        print(f"{rel}:{linha}:{alvo} {regra} {valor} > {LIMITES[regra]}")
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
