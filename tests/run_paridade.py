"""Paridade Godot no portão: roda o medidor runtime e entrega o CSV ao comparador.

Uso: python tests/run_paridade.py <runtime_exe> <k_inicio> <k_fim> <comparar_py> <ref_json>
Exit: o do medidor se ele falhar (o comparador nem roda); senão, exatamente o do comparador.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
USO = "uso: run_paridade.py <runtime_exe> <k_inicio> <k_fim> <comparar_py> <ref_json>"


def medir(runtime_exe, k_inicio, k_fim):
    return subprocess.run([runtime_exe, k_inicio, k_fim], cwd=RAIZ,
                          capture_output=True, text=True, encoding="utf-8")


def comparar(comparar_py, ref_json, csv_texto):
    with tempfile.TemporaryDirectory() as pasta:
        csv_path = Path(pasta) / "runtime.csv"
        with csv_path.open("w", encoding="utf-8", newline="") as saida:
            saida.write(csv_texto)
        r = subprocess.run([sys.executable, comparar_py, ref_json, str(csv_path)], cwd=RAIZ,
                           capture_output=True, text=True, encoding="utf-8")
    print(r.stdout + r.stderr, end="")
    return r.returncode


def main(argv):
    if len(argv) != 5:
        print(USO)
        return 2
    runtime_exe, k_inicio, k_fim, comparar_py, ref_json = argv
    medida = medir(runtime_exe, k_inicio, k_fim)
    if medida.returncode != 0:
        print(f"FAIL {Path(runtime_exe).name} exit {medida.returncode}")
        print((medida.stdout + medida.stderr)[-2000:])
        return medida.returncode
    return comparar(comparar_py, ref_json, medida.stdout)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
