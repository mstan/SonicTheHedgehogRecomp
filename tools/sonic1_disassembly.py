"""Sonic 1 source identity and options for the engine's listing exporter."""
import argparse
import importlib.util
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]

if __name__ == "__main__":
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument("--engine", type=Path)
    known, rest = parser.parse_known_args()
    engine = known.engine or ROOT / "segagenesisrecomp"
    spec = importlib.util.spec_from_file_location("disassembly", engine / "tools/sonic_disassembly.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.ROOT = ROOT
    module.SOURCES = {"sonic1": (
        "game/s1disasm", "d343882f75b13646ba50ae06b1486f4bd05cb738",
        "build.lua", "s1built.bin", "sonic.lst", "game/sonic.bin")}
    module.FOLDERS = {"sonic1": "game"}
    module.SOURCE_OPTIONS = {"sonic1": {"Revision": 0}}
    module.SOURCE_EDITS = {"sonic1": [
        ("sonic.asm", r"(?m)^Revision = 1$", "Revision = 0")]}
    sys.argv = [sys.argv[0], *rest]
    module.main()
