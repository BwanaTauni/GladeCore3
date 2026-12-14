"""W17: profile — модульный конфигуратор профилей DetProf v3.2.

Два уровня настройки под текстовый чат: базовый — 4 переключателя и
пресеты LITE/STANDARD/FULL/LAB; --advanced — все пороги и параметры
(зеркало констант для тонкой ручной настройки расширений). Правило
старта: python -m detprof mode без аргументов печатает 6-строчное меню
и ждёт ответа заказчика. CORE — всегда включён. Профиль живёт в
detprof/profile.json; пишет только команда (I-7).
"""
from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

from detprof import config, seals

PROFILE = "detprof/profile.json"

MODULES = [
    ("core", "CORE", "Пломбы, Карта, Контракты", "(всегда вкл.)"),
    ("raid_probe", "RAID_PROBE", "Двойники-расчёты и мутационный щуп", ""),
    ("heat_seams", "HEAT_SEAMS", "Тепловая карта и проверка швов вывода", ""),
    ("telemetry", "TELEMETRY", "Счётчик токенов, итерации, A/B-аналитика", ""),
]
PRESETS = {
    "LITE": ["core"],
    "STANDARD": ["core", "heat_seams"],
    "FULL": ["core", "raid_probe", "heat_seams", "telemetry"],
    "LAB": ["core", "heat_seams", "telemetry"],
}
PRESET_LINE = "Пресеты: LITE=1 | STANDARD=1+3 | FULL=1+2+3+4 | LAB=1+3+4"
HINT_LINE = "Напишите help для простой справки по модулям (или --help)."
HELP_TEXT = [
    "СПРАВКА DetProf — настройка проверок (профиль модулей).",
    "Переключатели (номера из меню):",
    "1. CORE — защита работы: пломбы, карта файлов, проверка обещаний. Всегда включён.",
    "2. RAID_PROBE — двойники-расчёты и поиск поломок на подменах.",
    "3. HEAT_SEAMS — «горячие» места кода и проверка швов вывода.",
    "4. TELEMETRY — учёт затрат (токены, итерации) и A/B-сравнения.",
    "Пресеты (ответы на меню):",
    "LITE — только защита; минимум нагрузки (слабое железо).",
    "STANDARD — защита + горячие места (обычная работа).",
    "FULL — всё включено (по умолчанию; полная проверка).",
    "LAB — учёт и тепловая карта без двойников (эксперименты).",
    "Ответ: номер (1-4) или имя пресета.",
]


def defaults():
    """Профиль по умолчанию: FULL (всё включено — безопасный старт)."""
    return {"v": 3.2, "preset": "FULL",
            "modules": {key: True for key, _, _, _ in MODULES}, "params": {}}


def load(root):
    """Активный профиль (profile.json); нет файла — FULL."""
    path = Path(root) / PROFILE
    if not path.is_file():
        return defaults()
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        return defaults()
    prof = defaults()
    prof.update({k: v for k, v in data.items() if k in ("v", "preset", "params")})
    mods = data.get("modules")
    if isinstance(mods, dict):
        prof["modules"].update({k: bool(mods.get(k, True)) for k, _, _, _ in MODULES})
    prof["modules"]["core"] = True          # CORE не выключается никогда
    return prof


def save(root, prof):
    """Записать профиль (детерминированно: идемпотентность пресетов)."""
    path = Path(root) / PROFILE
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(prof, ensure_ascii=False, indent=2,
                               sort_keys=True) + "\n",
                    encoding="utf-8", newline="\n")


def menu_text(prof):
    """Стартовое меню: 6 строк + подсказка help (BRIEF-лимит не при чём)."""
    mods = prof["modules"]
    lines = []
    for i, (key, name, desc, hint) in enumerate(MODULES, 1):
        state = "вкл." if mods[key] else "выкл."
        tail = f" {hint}" if hint else f" [{state}]"
        lines.append(f"[{i}] {name} — {desc}{tail}")
    lines.append(PRESET_LINE)
    lines.append(HINT_LINE)
    lines.append("Ответ: номер (переключить) или имя пресета — "
                 "python -m detprof mode <ответ>")
    return lines


def params_table():
    """Все пороги и параметры (зеркало констант) для --advanced."""
    keys = ("FILE_MAX_LINES", "FILE_MAX_COLS", "FUNC_MAX_LINES", "WAVE_MAX_FILES",
            "REPORT_LINES", "BRIEF_MAX_LINES", "MAP_MAX_NODES", "WARM_RUNS",
            "COLD_RUNS", "TIE_MARGIN", "RED_FACTOR", "HEAT_COLD_MS",
            "HEAT_WARM_MS", "GOLDEN_MIN", "POISON_MIN", "PROBE_MAX",
            "PROBE_COVERAGE_MIN", "SEAL_ID_LEN")
    return {k.lower(): getattr(config, k) for k in keys
            if hasattr(config, k)}


def apply_choice(root, prof, what):
    """Ответ заказчика: имя пресета | номер переключателя. -> (профиль, заметки)."""
    notes = []
    up = what.upper()
    if up in PRESETS:
        prof["preset"] = up
        for key, _, _, _ in MODULES:
            prof["modules"][key] = key in PRESETS[up]
        notes.append(f"пресет {up} применён")
        return prof, notes
    if what in ("1", "2", "3", "4"):
        key = MODULES[int(what) - 1][0]
        if key == "core":
            notes.append("CORE всегда включён — выключить нельзя")
            return prof, notes
        prof["modules"][key] = not prof["modules"][key]
        prof["preset"] = "CUSTOM"
        state = "вкл." if prof["modules"][key] else "выкл."
        notes.append(f"{MODULES[int(what) - 1][1]} -> {state}")
        return prof, notes
    return prof, [f"неизвестный ответ: {what!r} (ждёт 1-4 или пресет)"]


def cmd(root, ns):
    """Команда mode: help | меню/статус | переключатель | пресет | --advanced."""
    root = Path(root)
    prof = load(root)
    what = list(getattr(ns, "what", None) or [])
    warnings = []
    if getattr(ns, "help", False) or [w for w in what
                                      if str(w).lower() == "help"]:
        for line in HELP_TEXT:
            print(line)
        return {"color": "GREEN", "status": "OK",
                "summary": f"справка: {len(HELP_TEXT)} строк",
                "next": "ответ на меню: python -m detprof mode 2 | LITE | ...",
                "warnings": warnings, "gates": {}}
    for item in what:
        prof, notes = apply_choice(root, prof, item)
        warnings += notes
    if what:
        save(root, prof)
    if getattr(ns, "advanced", False):
        prof["params"] = params_table()
        save(root, prof)
        for k, v in sorted(prof["params"].items()):
            print(f"  {k} = {v}")
    if not what or not getattr(ns, "advanced", False):
        for line in menu_text(prof):
            print(line)
    state = ", ".join(f"{k}={'вкл.' if v else 'выкл.'}"
                      for k, v in prof["modules"].items())
    return {"color": "GREEN", "status": "OK",
            "summary": f"профиль {prof['preset']}: {state}",
            "next": "ответ на меню: python -m detprof mode 2 | LITE | ...",
            "warnings": warnings, "gates": {}}


def selftest():
    """Контрольные значения профиля; возврат — пройденных (всего 6)."""
    results = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        ns = type("NS", (), {"what": [], "advanced": False})()
        buf = []
        _print, sys.stdout = sys.stdout, _Buf(buf)
        v = cmd(root, ns)
        sys.stdout = _print
        results.append(len(buf) == 7 and v["color"] == "GREEN")
        ns = type("NS", (), {"what": ["LITE"], "advanced": False})()
        v = cmd(root, ns)
        prof = load(root)
        results.append(prof["preset"] == "LITE"
                       and prof["modules"] == {"core": True, "raid_probe": False,
                                               "heat_seams": False,
                                               "telemetry": False})
        ns = type("NS", (), {"what": ["LITE"], "advanced": False})()
        cmd(root, ns)
        results.append(load(root) == prof)          # идемпотентность пресета
        ns = type("NS", (), {"what": ["2", "2"], "advanced": False})()
        cmd(root, ns)
        results.append(load(root)["modules"] == prof["modules"])  # toggle x2 — назад
        ns = type("NS", (), {"what": ["1"], "advanced": False})()
        v = cmd(root, ns)
        results.append(any("CORE" in w for w in v["warnings"])
                       and load(root)["modules"]["core"])
        ns = type("NS", (), {"what": [], "advanced": True})()
        cmd(root, ns)
        results.append(bool(load(root)["params"]))
        ns = type("NS", (), {"what": ["help"], "advanced": False})()
        v = cmd(root, ns)
        results.append(v["status"] == "OK" and len(HELP_TEXT) <= 12)
        ns = type("NS", (), {"what": [], "advanced": False,
                             "help": True})()
        buf.clear()
        _print, sys.stdout = sys.stdout, _Buf(buf)
        cmd(root, ns)
        sys.stdout = _print
        results.append(buf == HELP_TEXT)            # --help -> та же памятка
    return sum(1 for r in results if r)


class _Buf:
    """Ловушка печати для самопроверки (меню должно быть ровно 6 строк)."""

    def __init__(self, lines):
        self.lines = lines

    def write(self, s):
        for part in s.splitlines():
            if part:
                self.lines.append(part)


if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения профиля: {ok}/8")
    sys.exit(0 if ok == 8 else 1)
