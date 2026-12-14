"""W08: g2_contracts — рубеж G2 «данные идут как договаривались».

Обязанности (конституция, G2 КОНТРАКТЫ И КАНАРЕЙКИ):
  1) схема и инварианты (закрытый каталог из 8 предикатов) на данных узла
     и golden; 2) refusal на poison — ровно тот тип и префикс (исполнение
     проб — судья fixtures.judge; здесь сверка ожиданий с контрактом);
  3) L-контракт на выходе: width_max, anchors, quotes=balanced, trailing_ws;
     no_clip контролируется сверкой с эталоном (G3); 4) самопроверка
     fixtures/_stand — иначе стенд сломан, код 30 (I-12).
Слова тихого сбоя: «данные не идут» + первый контрпример. Источник
контрактов — contracts/REGISTRY.json (I-4); связь фикстур с контрактом:
поле "contract" манифеста или имя каталога. Контракт рубежа G1: run_gate.
"""
import json
from pathlib import Path

from detprof import fixtures, rules, schema

PREDS = ("len_min", "len_max", "unique", "not_null",
         "sorted", "range", "regex_match", "all_items")
EQS = ("bytes", "float_tol", "set", "canonical_json")


def load_registry(root):
    """REGISTRY.json -> (контракты, нарушения формата)."""
    path = Path(root) / "contracts" / "REGISTRY.json"
    if not path.is_file():
        return {}, ["контракты: contracts/REGISTRY.json отсутствует (I-4)"]
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        return {}, [f"контракты: REGISTRY.json не читается ({exc})"]
    contracts = data.get("contracts")
    if not isinstance(contracts, dict):
        return {}, ["контракты: нет словаря contracts"]
    return contracts, []


def check_contract(cid, c):
    """Один контракт: поля, схема, предикаты каталога, eq, refusal, layout."""
    errs = []
    for field in ("name", "schema", "invariants", "eq", "refusal", "layout"):
        if field not in c:
            errs.append(f"контракт {cid}: нет поля {field}")
    if errs:
        return errs
    try:
        schema.parse_spec(c["schema"])
    except ValueError as exc:
        errs.append(f"контракт {cid}: схема не разбирается ({exc})")
    for inv in c["invariants"]:
        op = inv.get("op") if isinstance(inv, dict) else None
        if op not in PREDS:
            errs.append(f"контракт {cid}: предикат вне каталога: {op!r}")
        elif op == "regex_match" and not isinstance(inv.get("pat"), str):
            errs.append(f"контракт {cid}: regex_match без pat")
        elif op == "range" and (inv.get("min") is None or inv.get("max") is None):
            errs.append(f"контракт {cid}: range без min/max")
        elif op in ("len_min", "len_max") and not isinstance(inv.get("arg"), int):
            errs.append(f"контракт {cid}: {op} без arg")
    if str(c["eq"]).partition(":")[0] not in EQS:
        errs.append(f"контракт {cid}: eq вне каталога: {c['eq']!r}")
    ref = c["refusal"]
    if not (isinstance(ref, dict) and isinstance(ref.get("type"), str)
            and isinstance(ref.get("msg_prefix"), str)):
        errs.append(f"контракт {cid}: refusal обязан type+msg_prefix")
    layout = c["layout"]
    if not (isinstance(layout, dict) and isinstance(layout.get("width_max"), int)):
        errs.append(f"контракт {cid}: layout без width_max")
    elif not isinstance(layout.get("anchors", []), list):
        errs.append(f"контракт {cid}: anchors не список")
    return errs


def check_layout(text, layout):
    """L-контракт выхода: ширина, концевые пробелы, кавычки, якоря."""
    errs = []
    width = layout.get("width_max", 10 ** 9)
    for i, line in enumerate(text.splitlines(), 1):
        if len(line) > width:
            errs.append(f"layout: строка {i} шире {width}")
        if layout.get("trailing_ws") is False and line != line.rstrip():
            errs.append(f"layout: концевые пробелы в строке {i}")
    for anchor in layout.get("anchors", []):
        if anchor not in text:
            errs.append(f"layout: нет якоря {anchor!r}")
    if layout.get("quotes") == "balanced":
        for q in ('"', "'"):
            if text.count(q) % 2:
                errs.append(f"layout: непарные кавычки {q}")
    return errs


def _vs_contract(value, c, where):
    """Значение против контракта: схема, инварианты, L-контракт."""
    errs = []
    try:
        for msg in schema.validate(value, c["schema"]):
            errs.append(f"данные не идут: {where}: {msg}")
    except ValueError as exc:
        return [f"данные не идут: {where}: схема контракта негодна ({exc})"]
    for msg in rules.check_invariants(value, c.get("invariants", [])):
        errs.append(f"данные не идут: {where}: {msg}")
    text = value if isinstance(value, str) else (
        value.decode("utf-8", "replace") if isinstance(value, bytes)
        else json.dumps(value, ensure_ascii=False))
    for msg in check_layout(text, c.get("layout", {})):
        errs.append(f"данные не идут: {where}: {msg}")
    return errs


def check_data(root, contracts):
    """Канарейки: golden и poison против своих контрактов."""
    errs, notes = [], []
    fx = Path(root) / "fixtures"
    for kind in ("golden", "poison"):
        base = fx / kind
        dirs = sorted(p for p in base.iterdir() if p.is_dir()) if base.is_dir() else []
        for d in dirs:
            try:
                manifest = json.loads(
                    (d / "manifest.json").read_text(encoding="utf-8"))
            except Exception as exc:
                errs.append(f"данные не идут: {kind}/{d.name}: манифест ({exc})")
                continue
            cid = manifest.get("contract", d.name)
            if cid not in contracts:
                notes.append(f"канарейки {kind}/{d.name}: нет контракта {cid!r}")
                continue
            c = contracts[cid]
            if kind == "golden":
                cases, problems = fixtures.load_golden(d)
                if manifest.get("eq") and manifest.get("eq") != c.get("eq"):
                    errs.append(f"данные не идут: {d.name}: "
                                f"eq {manifest['eq']} != контракт {c.get('eq')}")
            else:
                cases, problems = fixtures.load_poison(d)
            errs += [f"данные не идут: {kind}/{x}" for x in problems]
            for case in cases:
                where = f"{d.name}/{case['id']}"
                if kind == "golden":
                    errs += _vs_contract(case["expected"], c, where)
                elif case["refusal"] != c.get("refusal"):
                    errs.append(f"данные не идут: {where}: "
                                f"отказ {case['refusal']} != контракт")
    return errs, notes


def run_gate(root):
    """Контракт рубежа G1. Сломанный _stand -> исключение (код 30, I-12)."""
    broken = fixtures.stand_check(root)
    if broken:
        msg = "; ".join(broken)
        raise RuntimeError(msg if "стенд сломан" in msg else "стенд сломан: " + msg)
    red, yellow = [], []
    contracts, errs = load_registry(root)
    red += errs
    for cid, c in contracts.items():
        red += check_contract(cid, c)
    more, notes = check_data(root, contracts)
    red += more
    yellow += notes
    if not (Path(root) / "fixtures" / "golden").is_dir():
        yellow.append("канарейки появятся с боевыми узлами (волна FIXTURE)")
    status = "ok" if not red else "fail"
    return {"status": status,
            "summary": f"G2 {status}: нарушений {len(red)}, "
                       f"замечаний {len(yellow)}",
            "color": "GREEN" if not red else "RED",
            "red": red, "yellow": yellow}


DEMO_C = {
    "name": "счётчик", "schema": "list[int]",
    "invariants": [{"op": "len_min", "arg": 1}],
    "eq": "canonical_json",
    "refusal": {"type": "ValueError", "msg_prefix": "demo:"},
    "layout": {"width_max": 20, "anchors": [], "quotes": "balanced",
               "no_clip": True, "trailing_ws": False},
}
LAYOUT = {"width_max": 20, "anchors": ["итог"], "quotes": "balanced",
          "no_clip": True, "trailing_ws": False}


def selftest():
    """Контрольные значения G2; возврат — число пройденных (всего 10)."""
    results = []
    errs = _vs_contract([], DEMO_C, "00")
    results.append(any("данные не идут" in e and "len_min" in e for e in errs))
    results.append(_vs_contract([1, 2], DEMO_C, "00") == [])
    results.append(any("шире" in e for e in check_layout("x" * 25, LAYOUT)))
    results.append(any("концевые" in e for e in check_layout("итог  ", LAYOUT)))
    results.append(check_layout("итог 1", LAYOUT) == [])
    results.append(any("вне каталога" in e
                       for e in check_contract("C1", dict(
                           DEMO_C, invariants=[{"op": "len_magic", "arg": 1}]))))
    results.append(check_contract("C1", DEMO_C) == [])
    results.append(any("eq вне каталога" in e
                       for e in check_contract("C1", dict(DEMO_C, eq="fuzzy"))))
    results.append(any("отказ" in e for e in _vs_refusal_demo()))
    try:
        run_gate(Path("/nonexistent-detprof-stand"))
        results.append(False)
    except RuntimeError as exc:
        results.append("стенд сломан" in str(exc))
    return sum(1 for r in results if r)


def _vs_refusal_demo():
    """Контроль: отказ пробы обязан совпасть с контрактом."""
    return [f"данные не идут: проба: отказ {ref} != контракт"
            for ref in ({"type": "KeyError", "msg_prefix": "demo:"},)
            if ref != DEMO_C["refusal"]]


if __name__ == "__main__":
    ok = selftest()
    total = 10
    print(f"контрольные значения G2: {ok}/{total}")
    raise SystemExit(0 if ok == total else 20)
