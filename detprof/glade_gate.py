"""glade_gate — единая точка входа расширенного стенда GladeCore.

Собирает стадии из detprof/config.json (раздел 6.2): лимиты и архитектура
C++ (g1), сборка (build), тесты (tests), превью-снимки (previews), отчёт
(report). Возвращает вердикт-словарь в формате рубежей DetProf:
{"status": "ok|fail|skip", "color": "GREEN|YELLOW|RED", "summary": str,
 "red": [...], "yellow": [...]}. Только стандартная библиотека.
"""
from __future__ import annotations

from pathlib import Path

from detprof import glade_build
from detprof import glade_limits
from detprof import glade_preview
from detprof import glade_report
from detprof import glade_tests

STAGES = [
    ("limits", glade_limits.stage),
    ("build", glade_build.stage),
    ("tests", glade_tests.stage),
    ("previews", glade_preview.stage),
]


def run_stages(root, only: str | None = None) -> dict:
    """Пройти стадии по порядку; собрать нарушения, замечания, отчёт."""
    root = Path(root)
    red: list[str] = []
    yellow: list[str] = []
    done: list[str] = []
    for name, fn in STAGES:
        if only and only != name:
            continue
        try:
            res = fn(root)
        except Exception as exc:  # стадия не должна ронять весь прогон
            red.append(f"{name}: ошибка стадии ({exc})")
            continue
        done.append(name)
        red += [f"{name}: {m}" for m in res.get("red", [])]
        yellow += [f"{name}: {m}" for m in res.get("yellow", [])]
    if only is None:
        rep = glade_report.build(root, red, yellow, done)
        yellow += rep.get("yellow", [])
        red += rep.get("red", [])
    color = "RED" if red else ("YELLOW" if yellow else "GREEN")
    status = "fail" if red else "ok"
    summary = (f"стадий {len(done)}, нарушений {len(red)}, замечаний "
               f"{len(yellow)}")
    if red:
        summary += " | первые: " + "; ".join(red[:3])
    return {"status": status, "color": color, "summary": summary,
            "red": red, "yellow": yellow, "stages": done}


def run_gate(root) -> dict:
    """Контракт run_gate для detprof.cli.run (на случай прямого вызова)."""
    res = run_stages(Path(root))
    return {k: res[k] for k in ("status", "color", "summary", "red", "yellow")}


def main(argv=None) -> int:
    """Ручной запуск: python -m detprof.glade_gate [стадия]."""
    import sys
    only = sys.argv[1] if len(sys.argv) > 1 else None
    res = run_stages(Path(__file__).resolve().parent.parent, only)
    print(res["color"], res["summary"])
    for m in res["red"][:12]:
        print("  R:", m)
    for m in res["yellow"][:12]:
        print("  Y:", m)
    return 0 if res["color"] == "GREEN" else (10 if res["color"] == "YELLOW"
                                              else 20)


if __name__ == "__main__":
    raise SystemExit(main())
