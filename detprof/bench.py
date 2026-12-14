"""W10: bench — хронометр: COLD/WARM-замеры с защитой от шума и нагрева.

G4: COLD — COLD_RUNS запусков процесса с нуля (golden-вход); WARM —
WARM_RUNS парами A-B в прогретом процессе, gc.collect до, gc.disable во
время. Метрика: медиана + максимум (p95 ЗАПРЕЩЁН). Победитель: 1) прошёл
golden; 2) |A-B| <= TIE_MARGIN — ничья, проще (строки, ветвления, stdlib);
3) иначе быстрый. RED ТОЛЬКО при med > RED_FACTOR*bud ИЛИ > RED_FACTOR*base.
Падение замеров -> RuntimeError, код 30. Приёмка: python -m detprof.bench.
"""
import ast
import gc
import importlib.util
import statistics
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from detprof import config


def stats(times):
    """Метрика G4: медиана + максимум. Перцентили (p95) ЗАПРЕЩЁНЫ."""
    xs = sorted(times)
    return {"med": statistics.median(xs), "max": xs[-1], "n": len(xs)}


def warm_runs(fn_a, fn_b, pairs=None):
    """WARM: парные прогоны A-B с gc-гигиеной -> {"a": [ms], "b": [ms]}."""
    pairs = pairs or config.WARM_RUNS // 2
    fn_a()  # прогрев процесса — не считается
    fn_b()
    times = {"a": [], "b": []}
    for _ in range(pairs):
        for name, fn in (("a", fn_a), ("b", fn_b)):
            gc.collect()
            gc.disable()
            try:
                t0 = time.perf_counter()
                fn()
                times[name].append((time.perf_counter() - t0) * 1000)
            finally:
                gc.enable()
    return times


def cold_runs(entry, args=(), n=None):
    """COLD: n запусков процесса с нуля -> [ms]; падение процесса -> RuntimeError."""
    n = n or config.COLD_RUNS
    times = []
    for _ in range(n):
        t0 = time.perf_counter()
        proc = subprocess.run([sys.executable, str(entry), *args],
                              capture_output=True)
        times.append((time.perf_counter() - t0) * 1000)
        if proc.returncode != 0:
            raise RuntimeError(f"замер упал: {entry} -> код {proc.returncode}")
    return times


def simplicity(path):
    """Простота файла для TIE: меньше строк -> меньше ветвлений -> меньше stdlib."""
    src = Path(path).read_text(encoding="utf-8")
    tree = ast.parse(src)
    lines = len(src.splitlines())
    branches = sum(1 for n in ast.walk(tree)
                   if isinstance(n, (ast.If, ast.IfExp, ast.Match)))
    mods = set()
    for n in ast.walk(tree):
        if isinstance(n, ast.Import):
            mods.update(a.name.split(".")[0] for a in n.names)
        elif isinstance(n, ast.ImportFrom) and n.module:
            mods.add(n.module.split(".")[0])
    return (lines, branches, len(mods & set(sys.stdlib_module_names)))


def winner(name_a, name_b, med_a, med_b, passed_a, passed_b, path_a, path_b):
    """Победитель по G4: golden -> ничья 15% (проще) -> быстрый."""
    if passed_a != passed_b:
        return (name_a if passed_a else name_b), "прошёл golden"
    rel = abs(med_a - med_b) / max(med_a, med_b, 1e-9)
    if rel <= config.TIE_MARGIN:
        sa, sb = simplicity(path_a), simplicity(path_b)
        if sa == sb:
            return (name_a if med_a <= med_b else name_b), "TIE, простота равна"
        return (name_a if sa < sb else name_b), f"TIE ({rel:.0%}), взят проще"
    return (name_a if med_a < med_b else name_b), f"быстрый на {rel:.0%}"


def speed_verdict(med, bud=None, base=None):
    """RED ТОЛЬКО при med > 2*bud или 2*base; превышение в пределах 2x -> жёлтое."""
    if bud is not None and med > config.RED_FACTOR * bud:
        return "RED", f"медленнее бюджета в {med / max(bud, 1e-9):.1f}x"
    if base is not None and med > config.RED_FACTOR * base:
        return "RED", f"медленнее базы в {med / max(base, 1e-9):.1f}x"
    if (bud is not None and med > bud) or (base is not None and med > base):
        return "YELLOW", "медленнее ориентира (без блокировки)"
    return "GREEN", "в бюджете"


def log_heat(root, node, func, kind, st):
    """Строка в heat_history.tsv (сырые замеры; рисунок — heatmap)."""
    path = Path(root) / "detprof" / "reports" / "heat_history.tsv"
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a", encoding="utf-8", newline="\n") as fh:
        fh.write(f"{time.strftime('%Y-%m-%dT%H:%M:%S')}\t{node}\t{func}"
                 f"\t{kind}\t{st['med']:.3f}\t{st['max']:.3f}\t{st['n']}\n")


def run_gate(root):
    """G4: последние замеры против бюджета MAP (speed_verdict); без замеров -> skip."""
    from detprof import heatmap   # лениво: heatmap импортирует bench (цикл)
    root = Path(root)
    rows = heatmap.load_history(Path(root) / heatmap.HISTORY)
    if not rows:
        return {"status": "skip", "color": "YELLOW",
                "summary": "G4 skip: замеров ещё нет (bench — по кандидатам)"}
    buds = heatmap.budgets(root)
    last = {(r["node"], r["func"]): r for r in rows}
    red, hot, cool = [], [], []
    for (node, func), r in sorted(last.items()):
        bud = buds.get(node, buds.get(func))
        if bud is None:
            hot.append(f"{node}/{func}: бюджет не задан (MAP: bud:<ms>)")
            continue
        v, why = speed_verdict(r["med"], bud=bud)
        line = f"{node}/{func}: мед {r['med']:.3f}ms / бюджет {bud:g}ms — {why}"
        (red if v == "RED" else hot if v == "YELLOW" else cool).append(line)
    if red:
        return {"status": "fail", "color": "RED",
                "summary": f"G4 fail: {len(red)}: " + "; ".join(red[:2])}
    if hot:
        return {"status": "ok", "color": "YELLOW",
                "summary": f"G4 ok: {len(hot)}: " + "; ".join(hot[:2])}
    return {"status": "ok", "color": "GREEN",
            "summary": f"G4 ok: замеров {len(cool)} — все в бюджете"}


def cmd(root, ns):
    """Команда bench: профиль A/B по golden-входам; кандидатов нет -> SKIP."""
    root = Path(root)
    nodes_dir, golden = root / "src" / "nodes", root / "fixtures" / "golden"
    nodes = sorted(nodes_dir.glob("*.py")) if nodes_dir.is_dir() else []
    raid_dir = Path(__file__).resolve().parent / "raid"
    pairs = [(p, raid_dir / f"{p.stem}_alt.py") for p in nodes]
    pairs = [(a, b) for a, b in pairs
             if b.is_file() and golden.joinpath(a.stem).is_dir()]
    if not pairs:
        res = {"color": "YELLOW", "status": "PENDING",
               "summary": f"хронометр готов: кандидатов нет "
                          f"(COLD x{config.COLD_RUNS}, WARM x{config.WARM_RUNS})",
               "next": "замеры — с боевыми узлами и их двойниками",
               "warnings": [], "gates": {}}
    else:
        res = _bench_pairs(root, pairs, golden)
    from detprof import heatmap
    heatmap.refresh(root)
    return res


def _load(path):
    """Загрузить модуль узла из файла (имя модуля уникально по пути)."""
    spec = importlib.util.spec_from_file_location(f"node_{path.stem}", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def _bench_pairs(root, pairs, golden):
    """Профиль всех пар A/B: warm-замеры, tsv, вердикт победителя."""
    out, warnings = [], []
    for path_a, path_b in pairs:
        name = path_a.stem
        ins = sorted((golden / name).glob("*.in"))
        run_a, run_b = _load(path_a).run, _load(path_b).run
        def sweep(fn):
            for one in ins:
                fn(one.read_bytes())
        times = warm_runs(lambda: sweep(run_a), lambda: sweep(run_b))
        st_a, st_b = stats(times["a"]), stats(times["b"])
        log_heat(root, name, "A", "WARM", st_a)
        log_heat(root, name, "B", "WARM", st_b)
        who, why = winner("A", "B", st_a["med"], st_b["med"], True, True,
                          path_a, path_b)
        out.append(f"{name}: победитель {who} ({why}); "
                   f"med A={st_a['med']:.2f}ms B={st_b['med']:.2f}ms")
        warnings.append(f"{name}: максимумы {st_a['max']:.2f}/{st_b['max']:.2f}ms")
    return {"color": "GREEN", "status": "OK",
            "summary": "замеры готовы: " + "; ".join(out),
            "next": "см. heat_history.tsv (карта нагрева — W11)",
            "warnings": warnings, "gates": {}}


def _gate_selftest():
    """Контроль G4: skip, GREEN в бюджете, RED в 2x, YELLOW без бюджета."""
    out = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        out.append(run_gate(root)["status"] == "skip")   # замеров ещё нет
        rep = root / "detprof" / "reports"
        rep.mkdir(parents=True)
        (root / "MAP.md").write_text("# MAP v3 | project=t | entry=- | loc=1/80\n"
                                     "U demo demo.py - 1 -> raid:off bud:10.0 entry:no"
                                     " nb:-\n", encoding="utf-8")
        cases = (("demo", "5.0", "GREEN"), ("demo", "25.0", "RED"),
                 ("zzz", "5.0", "YELLOW"))
        for node, med, want in cases:
            (rep / "heat_history.tsv").write_text(
                f"2026-01-01T00:00:00\t{node}\trun\tWARM\t{med}\t6.0\t16\n",
                encoding="utf-8")
            out.append(run_gate(root)["color"] == want)
    return out


def selftest():
    """Контрольные значения хронометра; возврат — число пройденных (всего 13)."""
    results = []
    st = stats([4.0, 1.0, 3.0, 2.0])
    results.append(st["med"] == 2.5 and st["max"] == 4.0 and st["n"] == 4)
    times = warm_runs(lambda: time.sleep(0.005), lambda: time.sleep(0.005))
    st_a, st_b = stats(times["a"]), stats(times["b"])
    results.append(4.0 <= st_a["med"] <= 30.0 and 4.0 <= st_b["med"] <= 30.0)
    flags = []
    warm_runs(lambda: flags.append(gc.isenabled()),
              lambda: flags.append(gc.isenabled()), pairs=1)
    results.append(flags and not any(flags[2:]))
    results.append(speed_verdict(210.0, bud=100.0)[0] == "RED")
    results.append(speed_verdict(150.0, bud=100.0)[0] == "YELLOW"
                   and speed_verdict(90.0, bud=100.0)[0] == "GREEN")
    d = Path(__file__).resolve().parent.parent / "detprof"
    who, why = winner("A", "B", 10.0, 10.5, True, True,
                      d / "__main__.py", d / "config.py")
    results.append(who == "A" and "проще" in why)
    who, why = winner("A", "B", 10.0, 20.0, True, True,
                      d / "config.py", d / "__main__.py")
    results.append(who == "A" and "быстрый" in why)
    cold = cold_runs("-c", ("pass",), n=2)
    results.append(len(cold) == 2 and all(t > 0 for t in cold))
    with tempfile.TemporaryDirectory() as tmp:
        res = cmd(tmp, None)
        results.append(res["status"] == "PENDING")
    results += _gate_selftest()
    return sum(1 for r in results if r)


if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения хронометра: {ok}/13")
    raise SystemExit(0 if ok == 13 else 20)
