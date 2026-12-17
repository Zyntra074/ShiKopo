"""Monta ShiKopo.lua na ordem declarada em src/manifest.txt."""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src"
OUTPUT = ROOT / "ShiKopo.lua"


def assemble(source: Path) -> bytes:
    names = (source / "manifest.txt").read_text(encoding="utf-8").splitlines()
    available = {p.relative_to(source).as_posix() for p in source.rglob("*.luau.inc")}
    if not names or len(set(names)) != len(names):
        raise ValueError("Manifesto vazio ou com caminhos repetidos.")
    if set(names) != available:
        raise ValueError(f"Confira o manifesto e os arquivos em src/: {sorted(set(names) ^ available)}")
    # A distribuição original usa CRLF, inclusive em builds fora do Windows.
    code = "".join((source / name).read_text(encoding="utf-8") for name in names)
    return code.replace("\n", "\r\n").encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compara sem gravar e falha se houver diferença.")
    args = parser.parse_args()
    try:
        data = assemble(SOURCE)
        if OUTPUT.is_file() and OUTPUT.read_bytes() == data:
            print("ShiKopo.lua corresponde aos fontes.")
            return
        if args.check:
            parser.error("ShiKopo.lua ausente ou divergente. Execute python tools/build.py.")
        with TemporaryDirectory(dir=ROOT) as directory:
            temp = Path(directory) / OUTPUT.name
            temp.write_bytes(data)
            temp.replace(OUTPUT)
        print(f"ShiKopo.lua atualizado ({len(data)} bytes).")
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
