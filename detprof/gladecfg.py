"""gladecfg — общие помощники расширенного стенда GladeCore (detprof/config.json).

Читает нормативную конфигурацию 6.2, даёт обход файлов по корням сканирования
и запись отчётов стадий в detprof/reports/. Только стандартная библиотека.
"""
from __future__ import annotations

import json
from pathlib import Path

CONFIG_PATH = "detprof/config.json"
_CACHE: dict = {}


def load(root) -> dict:
    """Конфигурация стенда (кэшируется по корню)."""
    root = Path(root)
    key = str(root.resolve())
    if key not in _CACHE:
        path = root / CONFIG_PATH
        with path.open("r", encoding="utf-8") as fh:
            _CACHE[key] = json.load(fh)
    return _CACHE[key]


def scanned_files(root) -> list[Path]:
    """Файлы под лимитами: корни сканирования, нужные расширения, без исключений."""
    root = Path(root)
    cfg = load(root)
    exts = tuple(cfg["scan"]["ext"])
    exclude = [e.rstrip("/") for e in cfg["scan"]["exclude"]]
    out = []
    for top in cfg["scan"]["roots"]:
        base = root / top
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix not in exts:
                continue
            rel = path.relative_to(root).as_posix()
            if any(rel == e or rel.startswith(e + "/") for e in exclude):
                continue
            out.append(path)
    return out


def rel_of(root, path) -> str:
    """Путь файла относительно корня в стиле POSIX."""
    return Path(path).relative_to(Path(root)).as_posix()


def write_json(root, rel: str, data) -> None:
    """Записать JSON-отчёт стадии (utf-8, LF)."""
    path = Path(root) / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=1) + "\n",
                    encoding="utf-8", newline="\n")


def read_json(path, default=None):
    """Прочитать JSON; при ошибке вернуть default."""
    try:
        with Path(path).open("r", encoding="utf-8") as fh:
            return json.load(fh)
    except (OSError, ValueError):
        return default


def expand_ws(line: str) -> str:
    """Раскрыть табуляцию в 4 пробела (правило ширины 6.3)."""
    return line.replace("\t", "    ")
