"""glade_limits — стадия C++: лимиты 250/100/40, запреты архитектуры, цвета.

Читает detprof/config.json (раздел 6.2): корни сканирования, расширения,
архитектурные запреты (raylib вне разрешённых файлов, запрещённые вызовы в
ядре, файлы-ассеты, цветовые литералы только в palette.hpp).
"""
from __future__ import annotations

from pathlib import Path

from detprof import gladecfg

def _strip_comment(line: str) -> str:
    """Отрезать //-комментарий (строковые литералы не учитываются)."""
    pos = line.find("//")
    return line[:pos] if pos >= 0 else line


def _function_blocks(lines: list[str]) -> list[tuple[str, int, int]]:
    """Грубый поиск функций C++: имя, первая строка, число строк тела."""
    import re
    sig = re.compile(r"^[A-Za-z_][\w:<>, \*&]*\b([A-Za-z_]\w*)\s*\([^;]*\)\s*"
                     r"(const)?\s*\{?\s*$")
    out = []
    i, n = 0, len(lines)
    while i < n:
        raw = lines[i]
        if not raw.strip() or raw.lstrip().startswith(("//", "#", "*")):
            i += 1
            continue
        m = sig.match(raw.rstrip())
        if not m:
            i += 1
            continue
        depth = raw.count("{") - raw.count("}")
        started = "{" in raw
        k = i
        while k + 1 < n and (not started or depth > 0):
            k += 1
            depth += lines[k].count("{") - lines[k].count("}")
            if "{" in lines[k]:
                started = True
            if depth <= 0 and started:
                break
        if started and depth == 0:
            out.append((m.group(1), i + 1, k - i + 1))
            i = k + 1
            continue
        i += 1
    return out


def _path_hits(rel: str, patterns) -> bool:
    """Файл под запретом: точное имя или каталог-префикс из списка."""
    for pat in patterns:
        clean = str(pat).rstrip("/")
        if rel == clean or rel.startswith(clean + "/"):
            return True
    return False


def _check_limits(root: Path, cfg: dict, out: dict) -> None:
    """Строки <= 250, ширина <= 100, функция <= 40 для C++ и скриптов."""
    lim = cfg.get("limits", {})
    max_lines = int(lim.get("max_lines", 250))
    max_width = int(lim.get("max_line_width", 100))
    max_func = int(lim.get("max_func_lines", 40))
    for path in gladecfg.scanned_files(root):
        rel = gladecfg.rel_of(root, path)
        text = path.read_text(encoding="utf-8")
        lines = text.splitlines()
        if len(lines) > max_lines:
            out["red"].append(f"лимиты: {rel}: строк {len(lines)} > "
                              f"{max_lines}")
        for i, line in enumerate(lines, 1):
            if len(gladecfg.expand_ws(line)) > max_width:
                out["red"].append(f"лимиты: {rel}:{i}: ширина > {max_width}")
                break
        out["files"] += 1
        out["lines"] += len(lines)
        if path.suffix in (".cpp", ".hpp"):
            for name, at, size in _function_blocks(lines):
                if size > max_func:
                    out["red"].append(f"лимиты: {rel}:{at}: функция {name} "
                                      f"{size} строк > {max_func}")


def _check_arch(root: Path, cfg: dict, out: dict) -> None:
    """Архитектура: raylib, запреты ядра, ассеты, цветовые литералы."""
    arch = cfg.get("arch", {})
    no_raylib = arch.get("no_raylib_roots", [])
    core_banned = arch.get("core_banned", [])
    color_except = arch.get("color_literals_except", [])
    for path in gladecfg.scanned_files(root):
        rel = gladecfg.rel_of(root, path)
        if path.suffix not in (".cpp", ".hpp", ".py", ".sh"):
            continue
        text = path.read_text(encoding="utf-8")
        if _path_hits(rel, no_raylib):
            for i, line in enumerate(text.splitlines(), 1):
                low = line.strip()
                if low.startswith("//") or low.startswith("*"):
                    continue
                if "raylib" in low.lower() and "#include" in low:
                    out["red"].append(f"архитектура: {rel}:{i}: raylib в "
                                      f"запрещённой зоне")
        if _path_hits(rel, no_raylib) or rel.startswith("src/core"):
            for i, line in enumerate(text.splitlines(), 1):
                code = line.split("//", 1)[0]
                for bad in core_banned:
                    if bad in code:
                        out["red"].append(f"архитектура: {rel}:{i}: запрет "
                                          f"ядра «{bad}»")
        if path.suffix in (".cpp", ".hpp") and not _path_hits(
                rel, color_except):
            if _has_color_literal(text):
                out["red"].append(f"архитектура: {rel}: цвет вне палитры")


def _has_color_literal(text: str) -> bool:
    """Есть ли в файле цветовой литерал (rgb(...) или Col{число})."""
    import re
    pat = re.compile(r"rgb\(|\.rgb\(|Col\s*\{\s*[0-9]")
    for line in text.splitlines():
        code = _strip_comment(line)
        if pat.search(code):
            return True
    return False


def _check_assets(root: Path, cfg: dict, out: dict) -> None:
    """Запрещённые файлы-ассеты вне служебных зон (C03)."""
    arch = cfg.get("arch", {})
    banned = tuple(arch.get("forbidden_assets", []))
    excl = [str(e).rstrip("/") for e in arch.get("asset_exclude", [])]
    for top in ("src", "data", "tools", "tests", "scripts", "assets"):
        base = root / top
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file():
                continue
            rel = gladecfg.rel_of(root, path)
            if any(rel == e or rel.startswith(e + "/") for e in excl):
                continue
            if path.suffix.lower() in banned:
                out["red"].append(f"ассеты: {rel}: запрещённый файл-ассет")


def _check_data(root: Path, out: dict) -> None:
    """Новые данные — только JSON в data/; проверяем, что JSON читается."""
    import json
    ddir = root / "data"
    if not ddir.is_dir():
        out["red"].append("данные: нет папки data")
        return
    for path in sorted(ddir.rglob("*.json")):
        rel = gladecfg.rel_of(root, path)
        try:
            with path.open("r", encoding="utf-8") as fh:
                json.load(fh)
        except (OSError, ValueError) as exc:
            out["red"].append(f"данные: {rel}: JSON не читается ({exc})")
        out["json"] += 1


def stage(root) -> dict:
    """Стадия C++-лимитов и архитектуры -> красные и жёлтые пункты."""
    root = Path(root)
    cfg = gladecfg.load(root)
    out = {"red": [], "yellow": [], "files": 0, "lines": 0, "json": 0}
    _check_limits(root, cfg, out)
    _check_arch(root, cfg, out)
    _check_assets(root, cfg, out)
    _check_data(root, out)
    return out
