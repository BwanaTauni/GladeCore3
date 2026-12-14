"""DetProf v3.1 — ПЛОМБЫ (SEALS): хэши неприкосновенных файлов.

Алгоритм SEALS_ALGO="sha256-lf" (детерминированный):
  1. файл читается как байты; нормализация CRLF -> LF;
  2. sha256(нормализованные байты) -> hex в нижнем регистре;
  3. entries сортируются по пути;
  4. digest = sha256(конкатенации строк "path=digest\\n") в hex.

SEAL-ID = EVE-позывной (W19, без random):
  первые 8 hex digest (ВЕРХНИЙ регистр) - система - корпус;
  система = systems[int(digest[8:16], 16) % len(systems)],
  корпус  = ships[int(digest[16:24], 16) % len(ships)],
  словарь — detprof/eve_lexicon.json (в области пломб).

Нарушения при сверке (вердикт RED, рубеж G1):
  MODIFIED  — хэш файла не совпал;
  DELETED   — файл из реестра исчез;
  UNTRACKED — новый файл в области пломб (не учтён).
Пломбы пишет ТОЛЬКО команда seal --approve (W02+); модуль даёт лишь механизм.
"""
from __future__ import annotations

import argparse
import fnmatch
import hashlib
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

from detprof import config

VIOLATION_KINDS = ("MODIFIED", "DELETED", "UNTRACKED")


def normalize(data: bytes) -> bytes:
    """Нормализация перевода строк: CRLF -> LF (детерминизм пломб)."""
    return data.replace(b"\r\n", b"\n")


def file_digest(path: Path) -> str:
    """Пломба файла: sha256-hex нормализованного содержимого (нижний регистр)."""
    return hashlib.sha256(normalize(path.read_bytes())).hexdigest()


_LEXICON: tuple[list[str], list[str]] | None = None


def load_lexicon() -> tuple[list[str], list[str]]:
    """Лексикон позывных: (системы, корпуса) из eve_lexicon.json (W19)."""
    global _LEXICON
    if _LEXICON is None:
        path = Path(__file__).resolve().parent / "eve_lexicon.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        _LEXICON = (list(data["systems"]), list(data["ships"]))
    return _LEXICON


def is_excluded(rel: str, patterns: list[str]) -> bool:
    """Исключение: glob по пути/имени/сегменту или префикс каталога."""
    parts = rel.split("/")
    name = parts[-1]
    for pat in patterns:
        clean = pat.rstrip("/")
        if fnmatch.fnmatch(rel, clean) or fnmatch.fnmatch(name, clean):
            return True
        if any(fnmatch.fnmatch(seg, clean) for seg in parts):
            return True
        if rel.startswith(clean + "/"):
            return True
    return False


def iter_files(root: Path, include: list[str], exclude: list[str]):
    """Файлы области пломб (include минус exclude): пути POSIX, от корня."""
    seen: set[str] = set()
    for item in sorted(include):
        base = root / item
        if base.is_file():
            candidates = [base]
        elif base.is_dir():
            candidates = sorted(p for p in base.rglob("*") if p.is_file())
        else:
            continue
        for path in candidates:
            rel = path.relative_to(root).as_posix()
            if rel in seen or is_excluded(rel, exclude):
                continue
            seen.add(rel)
            yield rel


def compute_entries(root: Path, include: list[str],
                    exclude: list[str]) -> dict[str, str]:
    """Словарь путь -> пломба для всех файлов области пломб."""
    return {rel: file_digest(root / rel) for rel in iter_files(root, include, exclude)}


def seal_digest(entries: dict[str, str]) -> str:
    """Полный отпечаток реестра: sha256 канона в hex (нижний регистр)."""
    blob = "".join(f"{p}={entries[p]}\n" for p in sorted(entries))
    return hashlib.sha256(blob.encode("utf-8")).hexdigest()


def callsign(digest: str) -> str:
    """EVE-позывной из digest (W19, без random): XXXXXXXX - Система - Корабль."""
    systems, ships = load_lexicon()
    short = digest[: config.SEAL_ID_LEN].upper()
    system = systems[int(digest[8:16], 16) % len(systems)]
    ship = ships[int(digest[16:24], 16) % len(ships)]
    return f"{short} - {system} - {ship}"


def seal_id(entries: dict[str, str]) -> str:
    """SEAL-ID = EVE-позывной пломбы: короткий хэш + система + корпус."""
    return callsign(seal_digest(entries))


def build_manifest(root: Path, include: list[str], exclude: list[str],
                   project: str = "-") -> dict:
    """Полный словарь SEALS.json (на диск не пишет — см. save_manifest)."""
    entries = compute_entries(root, include, exclude)
    digest = seal_digest(entries)
    return {
        "v": 3,
        "project": project,
        "created": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "algo": config.SEALS_ALGO,
        "include": list(include),
        "exclude": list(exclude),
        "entries": entries,
        "digest": digest,
        "seal_id": callsign(digest),
    }


def load_manifest(path: Path) -> dict:
    """Чтение SEALS.json. Ошибка формата -> ValueError (на вызове: код 30)."""
    with path.open("r", encoding="utf-8") as fh:
        data = json.load(fh)
    if not isinstance(data, dict) or not isinstance(data.get("entries"), dict):
        raise ValueError(f"SEALS.json повреждён: {path}")
    return data


def save_manifest(path: Path, manifest: dict) -> None:
    """Запись SEALS.json. ВЫЗЫВАЕТСЯ только командой seal --approve (W02+)."""
    text = json.dumps(manifest, ensure_ascii=False, indent=2)
    path.write_text(text + "\n", encoding="utf-8", newline="\n")


def verify(root: Path, manifest: dict) -> dict[str, list[str]]:
    """Сверка факта с пломбами: MODIFIED / DELETED / UNTRACKED."""
    entries = manifest["entries"]
    result = {kind: [] for kind in VIOLATION_KINDS}
    for rel, old in entries.items():
        path = root / rel
        if not path.is_file():
            result["DELETED"].append(rel)
        elif file_digest(path) != old:
            result["MODIFIED"].append(rel)
    scope = iter_files(root, manifest.get("include", []), manifest.get("exclude", []))
    for rel in scope:
        if rel not in entries:
            result["UNTRACKED"].append(rel)
    return result


def main(argv: list[str] | None = None) -> int:
    """Smoke-CLI до W02: compute — посчитать пломбы; check — сверить реестр."""
    ap = argparse.ArgumentParser(prog="python -m detprof.seals")
    ap.add_argument("cmd", choices=["compute", "check"])
    ap.add_argument("--root", default=".")
    ap.add_argument("--manifest", default=None, help="путь к SEALS.json")
    ap.add_argument("--include", nargs="*", default=None)
    ap.add_argument("--exclude", nargs="*", default=None)
    ns = ap.parse_args(argv)
    root = Path(ns.root)
    if ns.cmd == "compute":
        include = config.DEFAULT_INCLUDE if ns.include is None else ns.include
        exclude = config.DEFAULT_EXCLUDE if ns.exclude is None else ns.exclude
        entries = compute_entries(root, include, exclude)
        for rel in sorted(entries):
            print(entries[rel], rel)
        print("seal_id=" + seal_id(entries), "files=" + str(len(entries)))
        return config.EXIT_GREEN
    path = Path(ns.manifest) if ns.manifest else root / config.SEALS_FILE
    manifest = load_manifest(path)
    bad = verify(root, manifest)
    total = 0
    for kind in VIOLATION_KINDS:
        for rel in bad[kind]:
            print(kind, rel)
            total += 1
    print("seal_id=" + str(manifest.get("seal_id")), "violations=" + str(total))
    return config.EXIT_GREEN if total == 0 else config.EXIT_RED


if __name__ == "__main__":
    sys.exit(main())
