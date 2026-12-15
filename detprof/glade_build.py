"""glade_build — стадия сборки: corecli + game (linux) и проверка PE32+ (windows).

Читает detprof/config.json (build): out_linux, targets, windows_cmd.
Проверяет заголовок PE32+ (MZ, PE\\0\\0, машина 0x8664, магия 0x20b).
"""
from __future__ import annotations

import os
import shutil
import struct
import subprocess
from pathlib import Path

from detprof import gladecfg

SKIP_ENV = "GLADE_SKIP_BUILD"
DIST_WIN = "dist/windows"


def pe_info(path: Path) -> dict:
    """Разобрать заголовок PE: сигнатура, машина, магия (PE32/PE32+)."""
    data = path.read_bytes()[:4096]
    info = {"mz": data[:2] == b"MZ", "pe": False, "machine": 0,
            "magic": 0}
    if not info["mz"] or len(data) < 0x40:
        return info
    off = struct.unpack_from("<I", data, 0x3C)[0]
    if off + 24 > len(data):
        return info
    info["pe"] = data[off:off + 4] == b"PE\x00\x00"
    if info["pe"]:
        info["machine"] = struct.unpack_from("<H", data, off + 4)[0]
        info["magic"] = struct.unpack_from("<H", data, off + 24)[0]
    return info


def _run_linux_build(root: Path, out: dict) -> None:
    """Собрать corecli и game через scripts/build.sh linux."""
    if os.environ.get(SKIP_ENV) == "1":
        out["yellow"].append("сборка пропущена по GLADE_SKIP_BUILD=1")
        return
    script = root / "scripts" / "build.sh"
    if not script.is_file():
        out["red"].append("сборка: нет scripts/build.sh")
        return
    if shutil.which("g++") is None and shutil.which("c++") is None:
        out["yellow"].append("сборка: компилятор g++ не найден")
        return
    proc = subprocess.run(["bash", str(script), "linux"], cwd=str(root),
                          capture_output=True, text=True, timeout=600)
    if proc.returncode != 0:
        tail = (proc.stderr or proc.stdout or "").strip().splitlines()[-3:]
        out["red"].append("сборка: ошибка " + " | ".join(tail))
        return
    out["built"] = True


def _check_binaries(root: Path, cfg: dict, out: dict) -> None:
    """Проверить наличие собранных файлов по целям из конфигурации."""
    out_dir = root / cfg.get("build", {}).get("out_linux", "build/linux")
    for target in cfg.get("build", {}).get("targets", []):
        path = out_dir / target
        if not path.is_file():
            out["red"].append(f"сборка: нет файла {gladecfg.rel_of(root, path)}")
        elif path.stat().st_size < 1024:
            out["red"].append(f"сборка: пустой файл "
                              f"{gladecfg.rel_of(root, path)}")
        else:
            out["binaries"].append(gladecfg.rel_of(root, path))


def _check_windows(root: Path, out: dict) -> None:
    """Проверить Windows-дистрибутив dist/windows: exe PE32+ и данные."""
    dwin = root / DIST_WIN
    if not dwin.is_dir():
        out["yellow"].append("windows: сборка dist/windows ещё не сделана")
        return
    exes = sorted(dwin.glob("*.exe"))
    if not exes:
        out["red"].append("windows: в dist/windows нет .exe")
        return
    exe = exes[0]
    info = pe_info(exe)
    rel = gladecfg.rel_of(root, exe)
    if not (info["mz"] and info["pe"]):
        out["red"].append(f"windows: {rel}: не PE-файл")
    elif info["machine"] != 0x8664:
        out["red"].append(f"windows: {rel}: машина 0x{info['machine']:x}, "
                          f"нужна x86_64 (0x8664)")
    elif info["magic"] != 0x20B:
        out["red"].append(f"windows: {rel}: магия 0x{info['magic']:x}, нужен "
                          f"PE32+ (0x20b)")
    else:
        out["windows"] = rel
    data_dir = dwin / "data"
    if not data_dir.is_dir() or not list(data_dir.glob("*.json")):
        out["red"].append("windows: в dist/windows нет данных data/*.json")
    if not (dwin / "README.txt").is_file():
        out["yellow"].append("windows: в dist/windows нет README.txt")


def stage(root) -> dict:
    """Стадия сборки -> красные, жёлтые пункты и список собранного."""
    root = Path(root)
    cfg = gladecfg.load(root)
    out = {"red": [], "yellow": [], "built": False, "binaries": [],
           "windows": ""}
    _run_linux_build(root, out)
    _check_binaries(root, cfg, out)
    _check_windows(root, out)
    return out
