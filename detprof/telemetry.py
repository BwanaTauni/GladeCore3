"""W18: telemetry — сборщик метрик DetProf v3.2: токены, снежный ком, A/B.

Гибридный учёт токенов: реальные цифры (prompt/completion/cached) из
логов Cline/API — env DETPROF_TOKENS_LOG, detprof/reports/tokens.json(l);
иначе детерминированная оценка по объёму текста/кода с меткой [ESTIMATED].
Метрики «снежного кома»: волны/обращения, churn перезаписей файлов, строки
кода, пойманное скрытое (рубежи G2/G3/G5).
Команда: python -m detprof ab-report --tag ТЕГ — снимок + сравнительная
таблица в detprof/reports/EXPERIMENT.md; без тега — сводка (I-7: пишут
только команды; журналы живут в detprof/reports/)."""
from __future__ import annotations

import json
import os
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path

from detprof import config, seals

TELEMETRY = "detprof/reports/telemetry.json"
EXPERIMENT = "detprof/reports/EXPERIMENT.md"
MACHINE = ["SEALS.json", "EXPERIMENT.md", "profile.json", "detprof/profile.json"]
EXCLUDE = config.DEFAULT_EXCLUDE + ["SEALS.json"] + MACHINE   # не для churn (I-7)


def tracked(root):
    """Дайджесты дерева: путь -> sha256 (для churn)."""
    return seals.compute_entries(Path(root), ["."], EXCLUDE)


def find_tokens(root):
    """Реальные токены из логов Cline/API -> (суммы|None, источник)."""
    cands = [os.environ.get("DETPROF_TOKENS_LOG", ""),
             str(Path(root) / "detprof" / "reports" / "tokens.json"),
             str(Path(root) / "detprof" / "reports" / "tokens.jsonl")]
    for raw in cands:
        path = Path(raw) if raw else None
        if not path or not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        objs = []
        for chunk in ([text] if raw.endswith(".json") else text.splitlines()):
            chunk = chunk.strip()
            if chunk:
                try:
                    objs.append(json.loads(chunk))
                except json.JSONDecodeError:
                    continue
        keys = ("prompt_tokens", "completion_tokens", "cached_tokens")
        hits = [o for o in objs if isinstance(o, dict)
                and any(k in o for k in keys)]
        if hits:
            sums = {k: sum(int(o.get(k, 0)) for o in hits) for k in keys}
            return sums, str(path)
    return None, None


def estimate_tokens(root):
    """Детерминированная оценка: символы текста/кода / 4 (правило оценки)."""
    total = 0
    for rel in tracked(root):
        try:
            total += len((Path(root) / rel).read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError):
            continue
    return total // 4


def load_journal(root):
    """Журнал телеметрии (telemetry.json) | пустой."""
    path = Path(root) / TELEMETRY
    if not path.is_file():
        return {"v": 3.2, "churn": {}, "digests": {}, "runs": []}
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        return {"v": 3.2, "churn": {}, "digests": {}, "runs": []}
    data.setdefault("churn", {})
    data.setdefault("digests", {})
    data.setdefault("runs", [])
    return data


def save_journal(root, data):
    """Запись журнала (детерминированно, без временных меток в churn)."""
    path = Path(root) / TELEMETRY
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=1,
                               sort_keys=True) + "\n",
                    encoding="utf-8", newline="\n")


def status_waves(root):
    """Волны/обращения из журнала STATUS: строки после «## LOG»."""
    path = Path(root) / config.STATUS_FILE
    if not path.is_file():
        return 0
    lines = path.read_text(encoding="utf-8").splitlines()
    after = lines[next((i for i, x in enumerate(lines)
                        if x.startswith("## LOG")), len(lines)) + 1:]
    return len([x for x in after if x.strip()])


def snowball(root, journal):
    """Снежный ком: churn по дайджестам + волны + строки кода + G-события."""
    cur = tracked(root)
    churn = journal["churn"]
    for rel, digest in cur.items():
        old = journal["digests"].get(rel)
        if old is not None and old != digest:
            churn[rel] = int(churn.get(rel, 0)) + 1
    journal["digests"] = cur
    loc = 0
    for rel in cur:
        if rel.endswith(".py"):
            try:
                loc += len((Path(root) / rel).read_text(
                    encoding="utf-8").splitlines())
            except (OSError, UnicodeDecodeError):
                pass
    captured = []
    res_path = Path(root) / "detprof" / "reports" / "RESULT.json"
    if res_path.is_file():
        try:
            gates = json.loads(
                res_path.read_text(encoding="utf-8")).get("gates", {})
            captured = [g for g in ("G2", "G3", "G5")
                        if "fail" in str(gates.get(g))]
        except (UnicodeDecodeError, json.JSONDecodeError):
            pass
    return {"waves": status_waves(root), "loc": loc, "files": len(cur),
            "churn_files": len(churn), "captured": captured}


def snapshot(root, tag):
    """Снимок прогона: токены + снежный ком -> запись в журнале."""
    journal = load_journal(root)
    ball = snowball(root, journal)
    real, src = find_tokens(root)
    if real is not None:
        tokens = dict(real)
        tokens["estimated"] = False
        tokens["source"] = src
    else:
        tokens = {"estimated_total": estimate_tokens(root),
                  "estimated": True,
                  "source": "оценка: символы текста/кода / 4"}
    run = {"ts": datetime.now(timezone.utc).isoformat(timespec="seconds"),
           "tag": tag, "tokens": tokens,
           "waves": ball["waves"] + len(journal["runs"]) + 1,
           "loc": ball["loc"], "files": ball["files"],
           "churn_files": ball["churn_files"], "captured": ball["captured"]}
    journal["runs"].append(run)
    save_journal(root, journal)
    return run


def render(runs, churn_total):
    """Сводка EXPERIMENT.md: сравнительная таблица по тегам."""
    tags = []
    for r in runs:
        if r["tag"] not in tags:
            tags.append(r["tag"])
    lines = ["# EXPERIMENT | DetProf v3.2 телеметрия", "",
             "| ТЕГ | СНИМКОВ | ТОКЕНЫ | ВОЛНЫ | CHURN | СТРОК | ПОЙМАНО G |",
             "|---|---|---|---|---|---|---|"]
    for tag in tags:
        mine = [r for r in runs if r["tag"] == tag]
        parts = []
        if any(r["tokens"].get("estimated") for r in mine):
            total = sum(r["tokens"].get("estimated_total", 0) for r in mine)
            parts.append(f"{total} [ESTIMATED]")
        if any(not r["tokens"].get("estimated") for r in mine):
            p = sum(r["tokens"].get("prompt_tokens", 0) for r in mine)
            c = sum(r["tokens"].get("completion_tokens", 0) for r in mine)
            k = sum(r["tokens"].get("cached_tokens", 0) for r in mine)
            parts.append(f"prompt {p} / completion {c} / cached {k}")
        tok = " + ".join(parts) or "-"
        last = mine[-1]
        caught = sum(len(r.get("captured", [])) for r in mine)
        lines.append(f"| {tag} | {len(mine)} | {tok} | {last['waves']} | "
                     f"{last['churn_files']} | {last['loc']} | {caught} |")
    lines += ["", f"Всего перезаписей файлов (churn): {churn_total}", ""]
    return "\n".join(lines)


def cmd(root, ns):
    """Команда ab-report: снимок с тегом и/или сводка EXPERIMENT.md."""
    root = Path(root)
    tag = getattr(ns, "tag", None)
    warnings = []
    if tag:
        run = snapshot(root, tag)
        warnings.append(run["tokens"].get("source", ""))
    journal = load_journal(root)
    path = root / EXPERIMENT
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(render(journal["runs"], sum(journal["churn"].values())),
                    encoding="utf-8", newline="\n")
    if not journal["runs"]:
        return {"color": "YELLOW", "status": "OK",
                "summary": "снимков ещё нет — запустите с тегом",
                "next": "python -m detprof ab-report --tag baseline",
                "warnings": warnings, "gates": {}}
    n = len(journal["runs"])
    return {"color": "GREEN", "status": "OK",
            "summary": (f"телеметрия: снимков {n}, тегов "
                        f"{len({r['tag'] for r in journal['runs']})}, "
                        f"сводка в {EXPERIMENT}"),
            "next": "сравнение тегов: python -m detprof ab-report --tag ...",
            "warnings": [w for w in warnings if w], "gates": {}}


def selftest():
    """Контрольные значения телеметрии; возврат — пройденных (всего 8)."""
    results = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "detprof" / "reports").mkdir(parents=True)
        (root / "code.py").write_text("x = 1\n" * 100, encoding="utf-8")
        a = estimate_tokens(root)
        results.append(a == estimate_tokens(root) and a > 0)
        run = snapshot(root, "baseline")
        results.append(run["tokens"]["estimated"] is True)
        results.append(run["waves"] == 1 and run["loc"] == 100)
        (root / "code.py").write_text("x = 2\n" * 100, encoding="utf-8")
        run = snapshot(root, "baseline")
        journal = load_journal(root)
        results.append(journal["churn"].get("code.py") == 1)
        results.append(run["waves"] == 2)
        tok_path = root / "detprof" / "reports" / "tokens.json"
        tok_path.write_text('{"prompt_tokens": 10, "completion_tokens": 5,'
                            ' "cached_tokens": 2}', encoding="utf-8")
        run = snapshot(root, "with_detprof")
        results.append(run["tokens"]["estimated"] is False
                       and run["tokens"]["prompt_tokens"] == 10)
        v = cmd(root, type("NS", (), {"tag": None})())
        text = (root / EXPERIMENT).read_text(encoding="utf-8")
        results.append("baseline" in text and "with_detprof" in text
                       and "[ESTIMATED]" in text and v["gates"] == {})
        results.append(len(load_journal(root)["runs"]) == 3)
    return sum(1 for r in results if r)


if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения телеметрии: {ok}/8")
    sys.exit(0 if ok == 8 else 1)
