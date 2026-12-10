"""Registra o estado aprovado pelo portão e o consulta no hook Stop do Codex."""
import argparse
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path
from tempfile import NamedTemporaryFile

RAIZ = Path(__file__).resolve().parent.parent
RECIBO = Path("build/verify.sha256")


def assinatura(raiz):
    head = subprocess.run(["git", "rev-parse", "--verify", "--quiet", "HEAD"], cwd=raiz, capture_output=True)
    if head.returncode not in (0, 1):
        head.check_returncode()
    indice = subprocess.check_output(["git", "ls-files", "--stage", "-v", "-z"], cwd=raiz)
    lista = subprocess.check_output(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"], cwd=raiz,
    )
    resumo = hashlib.sha256()
    resumo.update(head.stdout + b"\0" + indice + b"\0")
    for nome in sorted(set(lista.split(b"\0")) - {b""}):
        caminho = raiz / os.fsdecode(nome)
        resumo.update(nome + b"\0")
        if caminho.is_symlink():
            resumo.update(b"link" + hashlib.sha256(os.fsencode(os.readlink(caminho))).digest())
        elif caminho.is_file():
            resumo.update(b"file" + hashlib.sha256(caminho.read_bytes()).digest())
        else:
            resumo.update(b"ausente")
    return resumo.hexdigest()


def iniciar(raiz):
    (raiz / RECIBO).unlink(missing_ok=True)
    return assinatura(raiz)


def registrar(raiz, esperada):
    if assinatura(raiz) != esperada:
        raise ValueError("O checkout mudou durante o portão. Rode tools/verify.ps1 novamente.")
    recibo = raiz / RECIBO
    recibo.parent.mkdir(parents=True, exist_ok=True)
    with NamedTemporaryFile(mode="w", encoding="ascii", dir=recibo.parent, delete=False) as arquivo:
        arquivo.write(esperada + "\n")
    temporario = Path(arquivo.name)
    try:
        temporario.replace(recibo)
    finally:
        temporario.unlink(missing_ok=True)


def resposta_stop(raiz, dados):
    try:
        aprovado = (raiz / RECIBO).read_text(encoding="ascii").strip() == assinatura(raiz)
    except (OSError, UnicodeError, subprocess.SubprocessError):
        aprovado = False
    if aprovado:
        return {}
    if dados.get("stop_hook_active"):
        return {"systemMessage": "O checkout ainda não tem um portão aprovado para este estado."}
    return {"decision": "block", "reason": "Rode pwsh -NoProfile -File tools/verify.ps1 e informe o resultado do portão."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modos = parser.add_mutually_exclusive_group()
    modos.add_argument("--begin", action="store_true")
    modos.add_argument("--record")
    args = parser.parse_args()
    try:
        if args.begin:
            print(iniciar(RAIZ))
        elif args.record is not None:
            registrar(RAIZ, args.record)
            print(f"Portão registrado em {RECIBO.as_posix()}")
        elif os.environ.get("VFX_VERIFY_ON_STOP") == "1":
            print(json.dumps(resposta_stop(RAIZ, json.load(sys.stdin))))
        else:
            print("{}")
    except (OSError, ValueError, subprocess.SubprocessError) as erro:
        parser.exit(1, f"Portão: {erro}\n")


if __name__ == "__main__":
    main()
