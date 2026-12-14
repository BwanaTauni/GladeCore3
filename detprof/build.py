"""W13: build — сборка релиза: dist/, ассеты, дымовой, BUILDINFO.

Сборка только при G1,G2,G3,G5=ok, G4!=red, щуп>=PROBE_COVERAGE_MIN;
упаковка src/+entry+ассеты -> dist/ (I-2); дымовой golden E2E против
dist/ ИЗ ВРЕМЕННОЙ ПАПКИ; BUILDINFO (дата, SEAL-ID, SHA-256). Пустой
src/ -> "BLOCKED: NO_RELEASE_TARGET" (жёлтый, код 10); ON_FAIL ->
dist/BROKEN.txt. Фикстуры: fixtures/golden/_e2e/. Приёмка: build.
"""
import hashlib
import importlib.util
import shutil
import subprocess
import sys
import tempfile
import time
import types
from pathlib import Path

from detprof import bench, config, fixtures, heatmap, probe, seals, wavelock


def map_meta(root):
    """Карта сборки: (entry из шапки MAP, ассеты из A-строк)."""
    entry, assets = None, []
    mpath = Path(root) / "MAP.md"
    if not mpath.is_file():
        return entry, assets
    lines = mpath.read_text(encoding="utf-8").splitlines()
    val = (lines[0].split("entry=")[1].split("|")[0].strip()
           if "entry=" in lines[0] else "")
    entry = val if val not in ("-", "") else None
    for line in lines:
        parts = line.split()
        if parts and parts[0] == "A" and len(parts) >= 2:
            assets.append(parts[1])
    return entry, assets


def check_assets(root):
    """Манифест ассетов: каждый на месте. -> нарушения."""
    return [f"ассет отсутствует: {p}" for p in map_meta(root)[1]
            if not (Path(root) / p).is_file()]


def pack(root):
    """Упаковка src/ + entry + ассеты -> dist/ (I-2: только источник)."""
    root, dist = Path(root), Path(root) / "dist"
    if dist.exists():
        shutil.rmtree(dist)
    shutil.copytree(root / "src", dist / "src",
                    ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
    entry, assets = map_meta(root)
    for rel in [entry, *assets]:
        src = root / rel if rel else None
        if rel and src.is_file() and not rel.startswith("src/"):
            (dist / rel).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dist / rel)
    return dist


def check_dist(dist, entry):
    """В dist/ лишнего нет: src/**, entry и служебные файлы сборки."""
    allowed = {"BUILDINFO.txt", "BROKEN.txt", entry}
    bad = []
    for p in dist.rglob("*"):
        rel = p.relative_to(dist).as_posix()
        if p.is_dir() or rel in allowed:
            continue
        if not rel.startswith("src/"):
            bad.append(f"лишнее в dist: {rel}")
    return bad


def smoke_dist(dist, root, entry):
    """Дымовой: golden E2E против dist/ ИЗ ВРЕМЕННОЙ ПАПКИ. -> нарушения."""
    e2e = Path(root) / "fixtures" / "golden" / "_e2e"
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp) / "dist"
        shutil.copytree(dist, work)
        proc = subprocess.run([sys.executable, str(work / entry)],
                              input=(e2e / "e2e.in").read_bytes(),
                              capture_output=True)
        if proc.returncode != 0:
            return [f"дымовой: dist/ падает, код {proc.returncode}"]
        exp = (e2e / "e2e.out").read_bytes()
        if hashlib.sha256(proc.stdout).digest() != hashlib.sha256(exp).digest():
            return ["дымовой: вывод dist/ != golden E2E"]
    return []


def buildinfo(root, dist):
    """BUILDINFO.txt: версия, дата, SEAL-ID, SHA-256 каждого файла."""
    seal_id = "-"
    if (Path(root) / config.SEALS_FILE).is_file():
        try:
            seal_id = str(seals.load_manifest(
                Path(root) / config.SEALS_FILE).get("seal_id", "-"))
        except ValueError:
            seal_id = "ПОВРЕЖДЁН"
    lines = ["version: DetProf-v3.1",
             f"built: {time.strftime('%Y-%m-%dT%H:%M:%S')}",
             f"seal_id: {seal_id}"]
    files = sorted(p for p in dist.rglob("*")
                   if p.is_file() and p.name != "BUILDINFO.txt")
    for p in files:
        rel = p.relative_to(dist).as_posix()
        lines.append(f"sha256 {hashlib.sha256(p.read_bytes()).hexdigest()} {rel}")
    (dist / "BUILDINFO.txt").write_text("\n".join(lines) + "\n",
                                        encoding="utf-8", newline="\n")
    return seal_id, len(files)


def _killer(node_path, gold, poison):
    """kill_check щупа: мутант убит, если судья нашла нарушение."""
    def kill(msrc):
        mod = types.ModuleType(f"mut_{node_path.stem}")
        exec(compile(msrc, "mutant", "exec"), mod.__dict__)
        return bool(fixtures.judge(gold, poison, mod.run))
    return kill


def probe_coverage(root):
    """G3b для сборки: покрытие щупа >= PROBE_COVERAGE_MIN. -> (красные, отчёт)."""
    red, notes, total, killed = [], [], 0, 0
    nodes = Path(root) / "src" / "nodes"
    for p in sorted(nodes.glob("*.py")) if nodes.is_dir() else []:
        gold = Path(root) / "fixtures" / "golden" / p.stem
        if not gold.is_dir():
            continue
        poison = Path(root) / "fixtures" / "poison" / p.stem
        res = probe.probe(p.read_text(encoding="utf-8"),
                          _killer(p, gold, poison if poison.is_dir() else None))
        total, killed = total + res["total"], killed + res["killed"]
        notes.append(f"{p.stem}: {res['report']}")
        notes += [f"{p.stem}: подсказка: {h}" for h in res["hints"]]
    if total and 100 * killed / total < config.PROBE_COVERAGE_MIN:
        red.append(f"щуп: покрытие {killed}/{total} < "
                   f"{config.PROBE_COVERAGE_MIN}% — сборка заблокирована")
    return red, notes


def preconditions(root):
    """Сборка только при здоровых рубежах, G4 != red и покрытии щупа."""
    bad = []
    for gid, mod in (("G1", "detprof.g1_integrity"), ("G2", "detprof.g2_contracts"),
                     ("G3", "detprof.raid"), ("G5", "detprof.g5_seams")):
        status = importlib.import_module(mod).run_gate(root).get("status")
        if status not in ("ok", "skip"):
            bad.append(f"предусловие: {gid}={status}")
    rows = heatmap.load_history(Path(root) / heatmap.HISTORY)
    if rows:
        last = rows[-1]
        bud = heatmap.budgets(root).get(last["node"])
        if bench.speed_verdict(last["med"], bud=bud)[0] == "RED":
            bad.append("предусловие: G4=red (последний замер)")
    red, _ = probe_coverage(root)
    return bad + red


def cmd(root, ns):
    """Команда build: собрать dist/ или честно заблокировать."""
    root = Path(root)
    src, entry = root / "src", map_meta(root)[0]
    if not src.is_dir() or not any(src.rglob("*.py")) or not entry:
        return {"color": "YELLOW", "status": "BLOCKED: NO_RELEASE_TARGET",
                "summary": "BLOCKED: NO_RELEASE_TARGET — нечего собирать "
                           "(пустой src/ или нет entry)",
                "next": "боевые модули появятся после W16",
                "warnings": [], "gates": {}}
    red = check_assets(root) + preconditions(root)
    if red:
        return {"color": "RED", "status": "BLOCKED",
                "summary": "сборка заблокирована: " + red[0],
                "next": "см. предупреждения", "warnings": red, "gates": {}}
    dist = pack(root)
    red = check_dist(dist, entry) + smoke_dist(dist, root, entry)
    if red:
        (dist / "BROKEN.txt").write_text("\n".join(red), encoding="utf-8")
        return {"color": "RED", "status": "BROKEN_BUILD",
                "summary": "дымовой/манифест провалены — dist помечен битым",
                "next": "см. предупреждения (дистрибутив не отдаётся)",
                "warnings": red, "gates": {}}
    seal_id, nfiles = buildinfo(root, dist)
    return {"color": "GREEN", "status": "OK",
            "summary": f"сборка готова: файлов {nfiles}, SEAL-ID {seal_id}",
            "next": "см. dist/ и BUILDINFO.txt", "warnings": [], "gates": {}}


def _w(root, rel, data):
    """Записать фикстуру мини-проекта, создавая каталоги."""
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    if isinstance(data, bytes):
        p.write_bytes(data)
    else:
        p.write_text(data, encoding="utf-8")


def _mini(root):
    """Мини-боевой проект для самопроверки сборки."""
    _w(root, "contracts/REGISTRY.json", '{"v": 3, "contracts": {}}')
    _w(root, "fixtures/_stand/01.json",
       '{"id": "01", "spec": "int>=0", "value": true, "why": "bool"}')
    _w(root, "fixtures/golden/_e2e/manifest.json", "{}")
    _w(root, "fixtures/golden/_e2e/e2e.in", b"hi\n")
    _w(root, "fixtures/golden/_e2e/e2e.out", b"ECHO:hi\n")
    _w(root, "src/core/engine.py", "VERSION = 1\n")
    _w(root, "src/assets/logo.txt", "logo")
    _w(root, "main.py", "import sys\ndata = sys.stdin.read()\n"
                        "sys.stdout.write('ECHO:' + data)\n")
    _w(root, "MAP.md", "# MAP v3 | project=demo | entry=main.py | loc=2/80\n"
                       "A src/assets/logo.txt used:main\n")


def selftest():
    """Контрольные значения сборки; возврат — пройденных (всего 7)."""
    results = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        _mini(root)
        wavelock.open_ticket(root, "SELFTEST", ["."])
        (root / "src" / "assets" / "logo.txt").unlink()
        results.append(any("ассет отсутствует" in x for x in check_assets(root)))
        (root / "src" / "assets" / "logo.txt").write_text("logo", encoding="utf-8")
        res = cmd("/nonexistent-build-root", None)
        results.append(res["status"] == "BLOCKED: NO_RELEASE_TARGET")
        res = cmd(root, None)
        results.append(res["color"] == "GREEN" and (root / "dist").is_dir())
        (root / "dist" / "extra.txt").write_text("x", encoding="utf-8")
        results.append(any("лишнее в dist" in x
                           for x in check_dist(root / "dist", "main.py")))
        info = (root / "dist" / "BUILDINFO.txt").read_text(encoding="utf-8")
        results.append("seal_id:" in info and "sha256 " in info)
        (root / "fixtures" / "golden" / "_e2e" / "e2e.out").write_bytes(b"WRONG")
        results.append(any("дымовой" in x
                           for x in smoke_dist(root / "dist", root, "main.py")))
        _w(root, "src/nodes/demo.py", "def run(x):\n    return x + b'ab'\n")
        _w(root, "fixtures/golden/demo/manifest.json", '{"eq": "bytes"}')
        _w(root, "fixtures/golden/demo/01.in", b"xy")
        _w(root, "fixtures/golden/demo/01.out", b"xyab")
        _w(root, "fixtures/poison/demo/manifest.json", '{"refusals": {}}')
        red, notes = probe_coverage(root)
        results.append(red == [] and any("убито 1/1" in n for n in notes))
    return sum(1 for r in results if r)


if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения сборки: {ok}/7")
    raise SystemExit(0 if ok == 7 else 20)
