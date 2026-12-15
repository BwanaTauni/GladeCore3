"""glade_report — стадия отчёта: last_run.json, summary.txt, история прогонов.

Пишет машиночитаемый отчёт последнего прогона и человекочитаемую сводку
простым русским языком (без жаргона), дописывает строку в историю.
"""
from __future__ import annotations

import json
import time
from pathlib import Path

from detprof import gladecfg

HISTORY = "detprof/reports/history.txt"


def _stamp() -> str:
    """Метка времени прогона для отчёта."""
    return time.strftime("%Y-%m-%d %H:%M:%S", time.localtime())


def plain_summary(red: list[str], yellow: list[str], done: list[str]) -> str:
    """Сводка простыми словами: что проверено и что не так."""
    lines = ["Отчёт проверки GladeCore (поляна)"]
    lines.append(f"Время: {_stamp()}")
    lines.append("Проверено стадий: " + ", ".join(done))
    if not red and not yellow:
        lines.append("Итог: всё в порядке — замечаний нет.")
    elif not red:
        lines.append(f"Итог: серьёзных проблем нет, мелких замечаний "
                     f"{len(yellow)}.")
    else:
        lines.append(f"Итог: есть проблемы — {len(red)}.")
    lines += [f"  Проблема {i}: {m}" for i, m in enumerate(red[:20], 1)]
    lines += [f"  Замечание {i}: {m}" for i, m in enumerate(yellow[:20], 1)]
    return "\n".join(lines) + "\n"


def build(root, red: list[str], yellow: list[str], done: list[str]) -> dict:
    """Записать last_run.json, summary.txt и дописать строку в историю."""
    root = Path(root)
    cfg = gladecfg.load(root)
    rdir = root / cfg.get("reports", {}).get("dir", "detprof/reports")
    rdir.mkdir(parents=True, exist_ok=True)
    last = cfg.get("reports", {}).get("last", "last_run.json")
    summ = cfg.get("reports", {}).get("summary", "summary.txt")
    color = "RED" if red else ("YELLOW" if yellow else "GREEN")
    payload = {"ts": _stamp(), "color": color, "stages": done,
               "red": red, "yellow": yellow}
    (rdir / last).write_text(
        json.dumps(payload, ensure_ascii=False, indent=1) + "\n",
        encoding="utf-8", newline="\n")
    (rdir / summ).write_text(plain_summary(red, yellow, done),
                             encoding="utf-8", newline="\n")
    hist = root / HISTORY
    with hist.open("a", encoding="utf-8", newline="\n") as fh:
        fh.write(f"{_stamp()}\t{color}\t{len(red)}\t{len(yellow)}\t"
                 f"{','.join(done)}\n")
    return {"red": [], "yellow": []}
