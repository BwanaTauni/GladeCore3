"""DetProf v3.1 — CLI: диспетчер команд стенда.

Команд ровно ВОСЕМЬ (v3.2: <11_COMMANDS> + mode, ab-report):
  brief <node> [type] | run | bench [node] | seal --approve | build | restore
  mode [1-4|ПРЕСЕТ] [--advanced] | ab-report [--tag ТЕГ]
Каждая команда:
  1) печатает вердикт цветом первым словом (протокол <14_CUSTOMER_PROTOCOL>);
  2) пишет <root>/detprof/reports/RESULT.json (машиночитаемый вердикт);
  3) возвращает код: 0 GREEN | 10 YELLOW | 20 RED | 30 стенд сломан.

Бэкенды достраиваются волнами. Пока бэкенд не собран, команда честно отвечает
status=PENDING (жёлтый) и называет волну-исполнителя — НЕ притворяется рабочей.
Контракт рубежей для run: модуль detprof.g1_integrity|g2_contracts|raid|bench|
g5_seams экспонирует run_gate(root: Path) -> {"status": "ok|fail|skip",
"summary": str, "color": "GREEN|YELLOW|RED"}; run вызывает собранные рубежи.
"""
from __future__ import annotations

import argparse
import importlib
import importlib.util
import json
import sys
import time
import traceback
from datetime import datetime, timezone
from pathlib import Path

from detprof import config
from detprof import seals as seals_mod

COLOR_WORD = {"GREEN": "ЗЕЛЁНЫЙ", "YELLOW": "ЖЁЛТЫЙ", "RED": "КРАСНЫЙ"}
EXIT_OF = {"GREEN": config.EXIT_GREEN,
           "YELLOW": config.EXIT_YELLOW,
           "RED": config.EXIT_RED}
WORST = {"GREEN": 0, "YELLOW": 1, "RED": 2}
PENDING_WAVE = {"brief": "W14", "bench": "W10", "build": "W13", "restore": "W14",
                "mode": "W17", "ab-report": "W18"}
GATE_MODULES = [("G1", "detprof.g1_integrity"), ("G2", "detprof.g2_contracts"),
                ("G3", "detprof.raid"), ("G4", "detprof.bench"),
                ("G5", "detprof.g5_seams")]


def now_iso() -> str:
    """Момент события в ISO-8601 (детерминизм формата, I-11)."""
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def verdict(color: str, status: str, summary: str, next_: str,
            warnings: list | None = None, gates: dict | None = None) -> dict:
    """Словарь вердикта команды — единая форма для RESULT.json и печати."""
    return {"color": color, "status": status, "summary": summary, "next": next_,
            "warnings": warnings or [], "gates": gates or {}}


def current_seal_id(root: Path) -> str:
    """Текущий SEAL-ID из SEALS.json; '-' — пломб ещё нет."""
    path = root / config.SEALS_FILE
    if not path.is_file():
        return "-"
    try:
        return str(seals_mod.load_manifest(path).get("seal_id", "-"))
    except ValueError:
        return "?"


def write_result(root: Path, cmd: str, v: dict, wall_ms: int) -> None:
    """Запись RESULT.json (I-7: пишут только команды стенда)."""
    payload = {"cmd": cmd, "ts": now_iso(), "seal_id": current_seal_id(root),
               "gates": v["gates"], "color": v["color"], "status": v["status"],
               "next": v["next"], "warnings": v["warnings"], "wall_ms": wall_ms}
    path = root / config.REPORTS_DIR / "RESULT.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n",
                    encoding="utf-8", newline="\n")


def ensure_status(root: Path) -> None:
    """Каркас STATUS.md: создаётся один раз, дальше журнал ведут команды (I-7)."""
    path = root / config.STATUS_FILE
    if path.is_file():
        return
    lines = [f"# STATUS | DetProf v3 | project={root.resolve().name}"
             f" | SEAL-ID={current_seal_id(root)}",
             "STATE=- | LAST=- | WAIT=«Дальше»",
             "GATES - | HEAT:- | MAP:-",
             "## LOG (append-only; строка = волна; правка руками запрещена I-7)",
             ""]
    path.write_text("\n".join(lines), encoding="utf-8", newline="\n")


def entry_diff(prev: dict, new: dict) -> list[str]:
    """Список изменений пломб для отчёта: добавлено/изменено/удалено."""
    lines = [f"+ {rel}" for rel in sorted(set(new) - set(prev))]
    lines += [f"- {rel}" for rel in sorted(set(prev) - set(new))]
    lines += [f"~ {rel}" for rel in sorted(set(prev) & set(new))
              if prev[rel] != new[rel]]
    return lines


def cmd_seal(root: Path, approve: bool) -> dict:
    """seal --approve: ЕДИНСТВЕННАЯ перепечатка пломб (только после «Одобряю»)."""
    if not approve:
        return verdict("RED", "OK",
                       "печать пломб требует флага --approve (после «Одобряю»)",
                       "«Одобряю пломбы» -> seal --approve")
    old = current_seal_id(root)
    path = root / config.SEALS_FILE
    prev: dict = {}
    if path.is_file():
        try:
            prev = seals_mod.load_manifest(path).get("entries", {})
        except ValueError:
            pass
    manifest = seals_mod.build_manifest(root, config.DEFAULT_INCLUDE,
                                        config.DEFAULT_EXCLUDE,
                                        project=root.resolve().name)
    seals_mod.save_manifest(path, manifest)
    diff = entry_diff(prev, manifest["entries"])
    new, n = manifest["seal_id"], len(manifest["entries"])
    return verdict("GREEN", "OK",
                   f"пломбы перепечатаны: {old} -> {new} (файлов: {n})",
                   "заказчик записывает SEAL-ID в журнал вне рабочей папки",
                   diff[:12] if diff else ["изменений нет"])


def worst(colors: list[str]) -> str:
    """Худший цвет побеждает (агрегация вердиктов рубежей)."""
    return max(colors, key=lambda c: WORST[c]) if colors else "GREEN"


def cmd_run(root: Path) -> dict:
    """run: прогон собранных рубежей G1..G5 (контракт run_gate — см. докстринг)."""
    gates, colors, notes, built = {}, [], [], 0
    for gid, mod in GATE_MODULES:
        if importlib.util.find_spec(mod) is None:
            gates[gid] = "skip:not-built"
            continue
        built += 1
        fn = getattr(importlib.import_module(mod), "run_gate", None)
        if fn is None:
            gates[gid] = "skip:no-run_gate"
            continue
        res = fn(root)
        gates[gid] = res.get("status", "?")
        colors.append(res.get("color", "YELLOW"))
        notes.append(f"{gid} {res.get('status', '?')}: {res.get('summary', '')}")
    if built == 0:
        return verdict("YELLOW", "PENDING",
                       "рубежи ещё не собраны (0/5); первый — G1 в волне W04",
                       "«Дальше» -> W04", ["собрано рубежей: 0/5"], gates)
    return verdict(worst(colors), "OK",
                   "; ".join(notes) or "нет отклика рубежей",
                   "см. статусы рубежей в gates", [], gates)


def cmd_pending(cmd: str) -> dict:
    """Честный ответ команды, чей бэкенд ещё не собран."""
    wave = PENDING_WAVE[cmd]
    return verdict("YELLOW", "PENDING", f"бэкенд '{cmd}' ещё не собран",
                   f"волна {wave} соберёт его", [f"исполнитель: {wave}"])


def build_parser() -> argparse.ArgumentParser:
    """Разбор командной строки: ровно 6 команд, у каждой — свои аргументы."""
    ap = argparse.ArgumentParser(prog="python -m detprof",
                                 description="DetProf v3.1 — стенд верификации")
    ap.add_argument("--root", default=".", help="корень проекта (по умолчанию .)")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("brief", help="билет волны + открытие билета-замка")
    p.add_argument("node")
    p.add_argument("type", nargs="?", default="CODE")
    sub.add_parser("run", help="рубежи G1..G5 + RESULT.json + STATUS")
    p = sub.add_parser("bench", help="замеры COLD/WARM, обновляет HEATMAP")
    p.add_argument("node", nargs="?", default=None)
    p = sub.add_parser("seal", help="перепечатка пломб (после «Одобряю»)")
    p.add_argument("--approve", action="store_true")
    sub.add_parser("build", help="сборка dist/ + дымовой прогон")
    sub.add_parser("restore", help="«Откат»: возврат файлов билета к snapshot")
    p = sub.add_parser("mode", help="профиль модулей: меню, пресеты, пороги",
                       add_help=False)
    p.add_argument("what", nargs="*", default=[])
    p.add_argument("--advanced", action="store_true")
    p.add_argument("--help", action="store_true", dest="help",
                   help="простая справка по модулям (12 строк)")
    p = sub.add_parser("ab-report", help="A/B-сравнение прогонов по тегам (W18)")
    p.add_argument("--tag", default=None)
    return ap


def dispatch(ns: argparse.Namespace, root: Path) -> dict:
    """Маршрутизация: seal/run — здесь; прочие команды — авто-подключение.

    Контракт бэкенда detprof.<cmd>.cmd(root, ns) -> вердикт-словарь.
    Модуль ещё не собран -> честный PENDING с номером волны.
    """
    if ns.cmd == "seal":
        return cmd_seal(root, ns.approve)
    if ns.cmd == "run":
        return cmd_run(root)
    mod_name = {"mode": "detprof.profile",
                "ab-report": "detprof.telemetry"}.get(ns.cmd, f"detprof.{ns.cmd}")
    if importlib.util.find_spec(mod_name) is None:
        return cmd_pending(ns.cmd)
    fn = getattr(importlib.import_module(mod_name), "cmd", None)
    if fn is None:
        return verdict("YELLOW", "PENDING",
                       f"бэкенд '{ns.cmd}' без точки входа cmd(root, ns)",
                       "волна REPAIR по detprof")
    return fn(root, ns)


def main(argv: list[str] | None = None) -> int:
    """Точка входа CLI: вердикт -> печать + RESULT.json + код выхода."""
    t0 = time.perf_counter()
    ns = build_parser().parse_args(argv)
    root = Path(ns.root)
    ensure_status(root)
    try:
        v = dispatch(ns, root)
    except Exception:
        v = verdict("RED", "BROKEN", "внутренняя ошибка стенда",
                    "волна REPAIR по detprof")
        traceback.print_exc()
    wall = int((time.perf_counter() - t0) * 1000)
    write_result(root, ns.cmd, v, wall)
    print(f"{COLOR_WORD[v['color']]}. {v['summary']} | следующее: {v['next']}")
    if v["warnings"]:
        print("предупреждения: " + "; ".join(v["warnings"]))
    if v["status"] == "BROKEN":
        return config.EXIT_STAND
    return EXIT_OF[v["color"]]


if __name__ == "__main__":
    sys.exit(main())
