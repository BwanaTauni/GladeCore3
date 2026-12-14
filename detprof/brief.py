"""W14: brief — печать билета волны (<=25 строк) + открытие билета-замка.

Команда brief <node> [type]: печатает билет (что можно править, что нельзя,
как откатиться) и открывает замок wave.json через wavelock (allow=[node,
MAP.md], snapshot дерева, backup копии). Приёмка: run без билета -> RED
«нет билета»; правка вне allow -> RED «вне билета»; restore байт-в-байт.
"""
from __future__ import annotations

import contextlib
import importlib
import importlib.util
import io
import sys
import tempfile
import types
from pathlib import Path

from detprof import config, seals, wavelock


def ticket_text(wave, type_, allow, snap_n, back_n, seal):
    """Строки билета: строго <= BRIEF_MAX_LINES (константа 25)."""
    return [f"БИЛЕТ-ЗАМОК | волна {wave} | тип {type_}",
            f"SEAL-ID: {seal} | снимок: {snap_n} файлов | backup: {back_n} копий",
            "МОЖНО править (только это):",
            *[f"  + {a}" for a in allow],
            "НЕЛЬЗЯ: всё остальное — «вне билета» -> КРАСНЫЙ в run (I-13)",
            "«Откат»: python -m detprof restore — всегда разрешён, без одобрения;",
            "возвращает файлы байт-в-байт; билет остаётся открытым.",
            "Каждая операция начинается с нового brief; правка -> run -> отчёт."]


def _seal(root):
    """SEAL-ID для билета; '-' — пломб ещё нет."""
    path = Path(root) / config.SEALS_FILE
    if not path.is_file():
        return "-"
    try:
        return str(seals.load_manifest(path).get("seal_id", "-"))
    except ValueError:
        return "?"


def cmd(root, ns):
    """brief <node> [type]: вердикт-словарь + печать билета (<=25 строк)."""
    root = Path(root)
    node = str(ns.node).replace("\\", "/").rstrip("/")
    type_ = getattr(ns, "type", None) or "CODE"
    allow = wavelock.norm_allow([node, "MAP.md"])
    t = wavelock.open_ticket(root, f"{type_}:{node}", allow)
    lines = ticket_text(t["wave"], type_, allow,
                        len(t["snapshot"]), len(t["backed"]), _seal(root))
    print("\n".join(lines))
    if len(lines) > config.BRIEF_MAX_LINES:
        return {"color": "RED", "status": "OK",
                "summary": f"билет длиннее лимита: {len(lines)} строк",
                "next": "волна REPAIR по detprof/brief.py", "warnings": [],
                "gates": {}}
    return {"color": "GREEN", "status": "OK",
            "summary": f"билет-замок открыт: {t['wave']} (allow: {', '.join(allow)})",
            "next": "правка только allow-файлов; «Откат» — restore",
            "warnings": [], "gates": {}}


def selftest():
    """Контрольные значения билета; возврат — пройденных (всего 6)."""
    results = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "demo").mkdir()
        (root / "demo" / "a.py").write_text("A\n", encoding="utf-8")
        ns = types.SimpleNamespace(node="demo", type="CODE")
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            v = cmd(root, ns)
        printed = buf.getvalue().splitlines()
        results.append(v["color"] == "GREEN" and v["gates"] == {})
        results.append(len(printed) <= config.BRIEF_MAX_LINES)
        results.append(any("+ demo" in ln for ln in printed)
                       and any("+ MAP.md" in ln for ln in printed))
        results.append(wavelock.load_ticket(root) is not None)
        (root / "demo" / "a.py").write_text("B\n", encoding="utf-8")
        viol, _ = wavelock.check_boundary(root)
        results.append(viol == [])          # правка в allow после brief — можно
        spec = importlib.util.find_spec("detprof.restore")
        mod = importlib.import_module("detprof.restore") if spec else None
        results.append(spec is not None and getattr(mod, "cmd", None)
                       is wavelock.cmd)     # служебный указатель «Отката»
    return sum(1 for r in results if r)


if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения билета: {ok}/6")
    sys.exit(0 if ok == 6 else 1)
