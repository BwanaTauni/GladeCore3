"""glade_bench — замер скорости ядра GladeCore для рубежа G4.

Гоняет corecli со сценарием «новый мир + 20 000 тиков» несколько раз
в прогретом процессе, считает медиану и максимум (мс) и дописывает строку
в тот же журнал, что читает стенд: detprof/reports/heat_history.tsv.
Только стандартная библиотека.
"""
from __future__ import annotations

import json
import statistics
import subprocess
import time
from pathlib import Path

from detprof import gladecfg

HISTORY = "detprof/reports/heat_history.tsv"
NODE = "glade_bench"
FUNC = "ticks"
TICKS = 20000
RUNS = 8


def _script() -> str:
    """Вход для corecli: новый мир, затем пачка тиков."""
    new_game = json.dumps({"op": "new", "seed": 1})
    ticks = json.dumps({"op": "tick", "n": TICKS, "mx": 0.3, "my": 0.2,
                        "chop": False})
    return new_game + "\n" + ticks + "\n"


def measure(root) -> dict:
    """Прогнать corecli RUNS раз -> медиана, максимум, число прогонов."""
    root = Path(root)
    cfg = gladecfg.load(root)
    cli = root / cfg.get("tests", {}).get("corecli", "build/linux/corecli")
    if not cli.is_file():
        raise FileNotFoundError(f"нет corecli: {cli}")
    data_dir = root / "data"
    stdin_text = _script()
    times = []
    for i in range(RUNS + 1):
        t0 = time.perf_counter()
        proc = subprocess.run([str(cli), "--data-dir", str(data_dir)],
                              input=stdin_text, capture_output=True,
                              text=True, timeout=120)
        dt = (time.perf_counter() - t0) * 1000.0
        if proc.returncode != 0:
            raise RuntimeError(f"corecli упал: код {proc.returncode}")
        if i > 0:  # первый прогон — прогрев, не считается
            times.append(dt)
    return {"med": statistics.median(times), "max": max(times),
            "n": len(times)}


def append_history(root, st: dict) -> Path:
    """Дописать строку замера в журнал стенда (формат как у bench)."""
    path = Path(root) / HISTORY
    path.parent.mkdir(parents=True, exist_ok=True)
    stamp = time.strftime("%Y-%m-%dT%H:%M:%S")
    line = (f"{stamp}\t{NODE}\t{FUNC}\tWARM\t{st['med']:.3f}\t"
            f"{st['max']:.3f}\t{st['n']}\n")
    with path.open("a", encoding="utf-8", newline="\n") as fh:
        fh.write(line)
    return path


def main() -> int:
    """Ручной замер: python -m detprof.glade_bench."""
    root = Path(__file__).resolve().parent.parent
    st = measure(root)
    append_history(root, st)
    print(f"замер ядра: медиана {st['med']:.2f} мс, максимум "
          f"{st['max']:.2f} мс, прогонов {st['n']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
