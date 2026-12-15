"""glade_tests — стадия тестов: python -m pytest -q tests (из config.json)."""
from __future__ import annotations

import importlib.util
import os
import shutil
import subprocess
import sys
from pathlib import Path

from detprof import gladecfg

SKIP_ENV = "GLADE_SKIP_TESTS"


def _parse_tail(text: str) -> str:
    """Последняя осмысленная строка вывода pytest для сводки."""
    lines = [ln.strip() for ln in (text or "").splitlines() if ln.strip()]
    return lines[-1] if lines else ""


def stage(root) -> dict:
    """Запустить набор тестов; ошибка -> красный, нет pytest -> жёлтый."""
    root = Path(root)
    cfg = gladecfg.load(root)
    out = {"red": [], "yellow": [], "passed": 0, "failed": 0}
    if os.environ.get(SKIP_ENV) == "1":
        out["yellow"].append("тесты пропущены по GLADE_SKIP_TESTS=1")
        return out
    tests_dir = root / "tests"
    if not tests_dir.is_dir() or not list(tests_dir.glob("test_*.py")):
        out["red"].append("тесты: нет tests/test_*.py")
        return out
    cmd = cfg.get("tests", {}).get("cmd", "python -m pytest -q tests")
    if "pytest" in cmd and shutil.which("pytest") is None and \
            importlib.util.find_spec("pytest") is None:
        out["yellow"].append("тесты: pytest не установлен")
        return out
    parts = cmd.split()
    if parts and parts[0] in ("python", "python3"):
        parts = [sys.executable] + parts[1:]
    try:
        proc = subprocess.run(parts, cwd=str(root), capture_output=True,
                              text=True, timeout=300)
    except (OSError, subprocess.TimeoutExpired) as exc:
        out["red"].append(f"тесты: не запустились ({exc})")
        return out
    tail = _parse_tail(proc.stdout)
    if proc.returncode != 0:
        out["red"].append(f"тесты: провал ({tail or proc.returncode})")
    else:
        out["passed"] = 1
        out["summary"] = tail
    return out
