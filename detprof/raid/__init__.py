"""W09: raid — рубеж G3: RAID-1 с третьим судьёй (двойники узла).

Конституция G3: включается для критичного узла (чеклист: парсинг, расчёты,
фильтрация, форматирование/сериализация, >=3 ветвлений или >=2 циклов;
тривиальные I/O-обёртки — пропуск с записью SKIP). Запуск primary и alt на
golden+краевых; судья — eq-правило контракта; оба сверяются с эталоном
независимо; расхождение двойников = сигнал «смотреть сюда», вердикт
выносит эталон; нет эталона -> НЕ ЛЕЧИТЬ ВСЛЕПУЮ: запрос спецификации
у заказчика. ON_FAIL: стоп, RED, первый контрпример, без правки эталонов.
Двойники узлов: detprof/raid/<node>_alt.py. Приёмка W09: python -m detprof.raid.
"""
import ast
import sys
from pathlib import Path

from detprof import rules

IO_CALLS = {"open", "read", "write", "print", "input", "read_text",
            "write_text"}
REWORK_CALLS = {"loads", "dumps", "literal_eval", "split", "join",
                "format", "encode", "decode"}


def _callee(func):
    """Имя вызываемой функции (возможно, цепочки атрибутов) или ''."""
    if isinstance(func, ast.Name):
        return func.id
    if isinstance(func, ast.Attribute):
        return func.attr
    return ""


def scan(src):
    """Признаки критичности по AST: ветвления/циклы/расчёты/переработка/I/O."""
    st = {"branches": 0, "loops": 0, "computes": 0, "reworks": 0, "io": 0}
    for n in ast.walk(ast.parse(src)):
        if isinstance(n, (ast.If, ast.IfExp, ast.Match)):
            st["branches"] += 1
        elif isinstance(n, (ast.For, ast.While, ast.AsyncFor)):
            st["loops"] += 1
        elif isinstance(n, ast.BinOp):
            st["computes"] += 1
        elif isinstance(n, (ast.JoinedStr, ast.ListComp, ast.SetComp,
                            ast.DictComp, ast.GeneratorExp)):
            st["reworks"] += 1
        elif isinstance(n, ast.Call):
            name = _callee(n.func)
            if name in REWORK_CALLS:
                st["reworks"] += 1
            elif name in IO_CALLS:
                st["io"] += 1
    return st


def criticality(src):
    """Критичен ли узел: (True, почему) | (False, «SKIP — тривиальная обёртка»)."""
    st = scan(src)
    if st["branches"] >= 3 or st["loops"] >= 2:
        return True, f"ветвлений {st['branches']}, циклов {st['loops']}"
    if st["computes"] or st["reworks"]:
        return True, f"расчёты {st['computes']}, переработка {st['reworks']}"
    return False, "SKIP: тривиальная I/O-обёртка"


def _attempt(fn, data):
    """(True, значение) | (False, исключение) — без молчаливых fallback."""
    try:
        return True, fn(data)
    except Exception as exc:
        return False, exc


def _detail(result, expected, eq):
    """Первый контрпример словами: что ожидали и что получили."""
    if not result[0]:
        return f"отказ {type(result[1]).__name__}: {result[1]}"
    try:
        same = rules.equal(expected, result[1], eq)
    except (TypeError, ValueError):
        same = False
    return f"ожидалось {expected!r}, получено {result[1]!r}" if not same \
        else "совпало"


def run_double(primary, alt, cases, eq):
    """Двойники против эталона; судья — eq-правило -> (нарушения, сигналы).

    cases: [{"id", "input", "expected"|None}]. Вердикт выносит эталон;
    расхождение двойников — лишь сигнал «смотреть сюда».
    """
    violations, signals = [], []
    for case in cases:
        cid, data = case["id"], case["input"]
        p = _attempt(primary, data)
        a = _attempt(alt, data)
        exp = case.get("expected")
        if exp is None:
            signals.append(f"кейс {cid}: нет эталона — запрос спецификации "
                           f"у заказчика, НЕ автолечение")
            continue
        p_ok = p[0] and rules.equal(exp, p[1], eq)
        a_ok = a[0] and rules.equal(exp, a[1], eq)
        if not p_ok:
            violations.append(f"первичный двойник {cid}: {_detail(p, exp, eq)}")
        if not a_ok:
            violations.append(f"alt-двойник {cid}: {_detail(a, exp, eq)}")
        if p_ok != a_ok or (p[0] and a[0] and not rules.equal(p[1], a[1], eq)):
            signals.append(f"кейс {cid}: расхождение двойников — смотреть сюда")
        if not p_ok and not a_ok:
            signals.append(f"кейс {cid}: оба мимо эталона — запрос "
                           f"спецификации, НЕ автолечение")
    return violations, signals


def run_gate(root):
    """Контракт G1-рубежа G3: пока нет двойников — SKIP с записью."""
    alts = sorted(Path(__file__).resolve().parent.glob("*_alt.py"))
    if not alts:
        return {"status": "skip",
                "summary": "G3 skip: двойников нет (появятся с боевыми узлами)",
                "color": "GREEN", "red": [],
                "yellow": ["рейд включится для критичных узлов"]}
    return {"status": "skip",
            "summary": f"G3 skip: двойники {len(alts)} ожидают G3-пайплайн",
            "color": "GREEN", "red": [],
            "yellow": ["исполнение двойников подключится с боевыми узлами"]}


def selftest():
    """Контрольные значения G3; возврат — число пройденных (всего 7)."""
    results = []
    crit3 = "def f(x):\n if x:\n  pass\n if x:\n  pass\n if x:\n  pass\n return 0\n"
    loops2 = "def f(x):\n for i in x:\n  pass\n while x:\n  pass\n return 0\n"
    io_only = "def f(p):\n data = open(p).read()\n return data\n"
    results.append(criticality(crit3)[0])
    results.append(criticality(loops2)[0])
    results.append(not criticality(io_only)[0])
    good = lambda d: d + 1
    v, s = run_double(good, lambda d: d + 1, [{"id": "1", "input": 1,
                                               "expected": 2}], "bytes")
    results.append(v == [] and s == [])
    v, s = run_double(good, lambda d: d + 9, [{"id": "1", "input": 1,
                                               "expected": 2}], "bytes")
    results.append(any("alt-двойник" in x for x in v)
                   and any("смотреть сюда" in x for x in s))
    v, s = run_double(lambda d: d + 9, lambda d: d + 7, [{"id": "1", "input": 1,
                                                          "expected": 2}], "bytes")
    results.append(any("НЕ автолечение" in x for x in s) and len(v) == 2)
    v, s = run_double(good, good, [{"id": "1", "input": 1}], "bytes")
    results.append(v == [] and any("нет эталона" in x for x in s))
    return sum(1 for r in results if r)
