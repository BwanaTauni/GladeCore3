"""glade_preview — стадия превью: 6 снимков FHD 1920x1080 через сценарии game.

Запускает бинарник из config.json (previews.binary) со сценариями
shot_glade..shot_night (без окна — программный путь), проверяет размер PNG
(expect_size) и строку SCENARIO_OK в выводе, сводку пишет в отчёт стадии.
"""
from __future__ import annotations

import os
import shlex
import shutil
import struct
import subprocess
from pathlib import Path

from detprof import gladecfg

SKIP_ENV = "GLADE_SKIP_PREVIEWS"


def png_size(path: Path) -> tuple[int, int]:
    """Ширина и высота PNG из блока IHDR (0,0 — не PNG)."""
    data = path.read_bytes()[:32]
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n":
        return (0, 0)
    w, h = struct.unpack_from(">II", data, 16)
    return (int(w), int(h))


def runner_prefix(cfg: dict) -> list[str]:
    """Префикс запуска из config.previews.runner, если он есть в системе."""
    runner = str(cfg.get("previews", {}).get("runner", "")).strip()
    if not runner:
        return []
    parts = shlex.split(runner)
    if parts and shutil.which(parts[0]) is not None:
        return parts
    return []


def _run_one(root: Path, cfg: dict, scen: str, out_dir: Path) -> dict:
    """Запустить один сценарий game и разобрать его строку SCENARIO_OK."""
    pcfg = cfg.get("previews", {})
    binary = root / pcfg.get("binary", "build/linux/game")
    data_dir = root / "data"
    cmd = runner_prefix(cfg) + [
        str(binary), "--scenario", scen, "--data-dir", str(data_dir),
        "--out-dir", str(out_dir), "--no-audio"]
    proc = subprocess.run(
        cmd, cwd=str(root), capture_output=True, text=True, timeout=180)
    line = ""
    for ln in proc.stdout.splitlines():
        if ln.startswith("SCENARIO_OK") or ln.startswith("SCENARIO_FAIL"):
            line = ln.strip()
    return {"rc": proc.returncode, "line": line,
            "stderr": (proc.stderr or "").strip()[-200:]}


def stage(root) -> dict:
    """Собрать шесть снимков и проверить их размер и отметку SCENARIO_OK."""
    root = Path(root)
    cfg = gladecfg.load(root)
    out = {"red": [], "yellow": [], "shots": []}
    if os.environ.get(SKIP_ENV) == "1":
        out["yellow"].append("превью пропущены по GLADE_SKIP_PREVIEWS=1")
        return out
    pcfg = cfg.get("previews", {})
    binary = root / pcfg.get("binary", "build/linux/game")
    if not binary.is_file():
        out["red"].append("превью: нет собранной игры "
                          f"{gladecfg.rel_of(root, binary)}")
        return out
    shots_dir = root / pcfg.get("shots_dir", "detprof/reports/previews")
    shots_dir.mkdir(parents=True, exist_ok=True)
    files = pcfg.get("files", {})
    expect = tuple(pcfg.get("expect_size", [1920, 1080]))
    for scen in pcfg.get("scenarios", []):
        fname = files.get(scen, scen + ".png")
        res = _run_one(root, cfg, scen, shots_dir)
        path = shots_dir / fname
        if res["rc"] != 0 or not res["line"].startswith("SCENARIO_OK"):
            out["red"].append(f"превью: {scen}: сценарий не отчитался "
                              f"({res['line'] or res['stderr'][:80]})")
            continue
        if not path.is_file():
            out["red"].append(f"превью: {scen}: нет файла {fname}")
            continue
        size = png_size(path)
        if size != expect:
            out["red"].append(f"превью: {fname}: размер {size[0]}x{size[1]}, "
                              f"нужен {expect[0]}x{expect[1]}")
            continue
        out["shots"].append({"scenario": scen, "file": fname, "size": size,
                             "line": res["line"]})
    gladecfg.write_json(root, "detprof/reports/previews.json",
                        {"shots": out["shots"], "red": out["red"]})
    return out
