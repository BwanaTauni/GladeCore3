"""W09: probe — мутационный щуп против «театра тестов» (G3b).

Конституция G3b: на КОПИИ исходника (AST) поочерёдно, по ОДНОЙ мутации,
до PROBE_MAX=5 на узел: cmp_swap (<-><=, ==->!=), op_swap (+<->-),
not_drop (снятие not), const_swap (0<->1). Каждая копия исполняется
против golden+poison; мутант ОБЯЗАН быть убит хотя бы одним падением
фикстур; выживший -> подсказка покрытия (MUTE_HINTS). Покрытие =
убито/всего: run -> ЖЁЛТЫЙ сигнал с подсказками; build -> КРАСНЫЙ БЛОК
при покрытии < PROBE_COVERAGE_MIN. Копии создаются вне allow-области
и удаляются; боевой код не трогается (I-13). Приёмка: python -m detprof.probe.
"""
import ast
import copy
import sys

from detprof import config

MUTE_HINTS = {
    "cmp_swap": "равенство на границе не покрыто",
    "op_swap": "результат арифметики не сверен",
    "not_drop": "отрицательная ветка логики не покрыта",
    "const_swap": "нулевой/единичный сценарий не покрыт",
}
CMP_SWAP = {ast.Lt: ast.LtE, ast.LtE: ast.Lt, ast.Gt: ast.GtE,
            ast.GtE: ast.Gt, ast.Eq: ast.NotEq, ast.NotEq: ast.Eq}
OP_SWAP = {ast.Add: ast.Sub, ast.Sub: ast.Add}


def _spots(node):
    """Мутационные точки узла: [(вид, индекс операнда)] в стабильном порядке."""
    out = []
    if isinstance(node, ast.Compare):
        for i, op in enumerate(node.ops):
            if type(op) in CMP_SWAP:
                out.append(("cmp_swap", i))
    if isinstance(node, ast.BinOp) and type(node.op) in OP_SWAP:
        out.append(("op_swap", 0))
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.Not):
        out.append(("not_drop", 0))
    if isinstance(node, ast.Constant) and type(node.value) is int \
            and node.value in (0, 1):
        out.append(("const_swap", 0))
    return out


def _replace(tree, old, new):
    """Заменить первую ссылку на узел old в дереве (для снятия not)."""
    for parent in ast.walk(tree):
        for field, value in ast.iter_fields(parent):
            if value is old:
                setattr(parent, field, new)
                return True
            if isinstance(value, list):
                for i, item in enumerate(value):
                    if item is old:
                        value[i] = new
                        return True
    return False


def _splice(tree, kind, nth):
    """Применить nth-ю точку вида kind к копии дерева на месте."""
    count = 0
    for node in ast.walk(tree):
        for spot_kind, idx in _spots(node):
            if spot_kind != kind:
                continue
            count += 1
            if count != nth:
                continue
            if kind == "cmp_swap":
                node.ops[idx] = CMP_SWAP[type(node.ops[idx])]()
            elif kind == "op_swap":
                node.op = OP_SWAP[type(node.op)]()
            elif kind == "not_drop":
                _replace(tree, node, node.operand)
            elif kind == "const_swap":
                node.value = 1 - node.value
            return True
    return False


def mutations(src):
    """AST-мутации: по ОДНОЙ на копию, до PROBE_MAX. -> [(вид, src')]"""
    tree = ast.parse(src)
    spots, counters = [], {}
    for node in ast.walk(tree):
        for kind, idx in _spots(node):
            counters[kind] = counters.get(kind, 0) + 1
            spots.append((kind, counters[kind], idx))
    out = []
    for kind, nth, idx in spots[: config.PROBE_MAX]:
        copy_tree = copy.deepcopy(tree)
        if _splice(copy_tree, kind, nth):
            out.append((kind, ast.unparse(copy_tree)))
    return out


def probe(src, kill_check):
    """Щуп: каждая копия против фикстур. kill_check(src') -> True = убит."""
    mutes = mutations(src)
    if not mutes:
        return {"killed": 0, "total": 0, "coverage": None, "hints": [],
                "report": "щуп: мутировать нечего"}
    killed, hints = [], []
    for kind, msrc in mutes:
        if kill_check(msrc):
            killed.append(kind)
        else:
            hints.append(MUTE_HINTS[kind])
    total, k = len(mutes), len(killed)
    coverage = round(100 * k / total)
    return {"killed": k, "total": total, "coverage": coverage,
            "hints": sorted(set(hints)),
            "report": f"щуп: убито {k}/{total}, {coverage}%"}


def blocks_build(result):
    """build обязан стать КРАСНЫМ при покрытии ниже PROBE_COVERAGE_MIN."""
    cov = result["coverage"]
    return cov is not None and cov < config.PROBE_COVERAGE_MIN


def selftest():
    """Контрольные значения G3b; возврат — число пройденных (всего 9)."""
    results = []
    src = ("def calc(x, flag):\n"
           "    if x < 10:\n"
           "        return x + 1 if not flag else 0\n"
           "    return 1\n")
    mutes = mutations(src)
    kinds = [k for k, _ in mutes]
    results.append(len(mutes) == 5 and set(kinds) == set(MUTE_HINTS))
    results.append(all(m != src for _, m in mutes))
    results.append(mutations(src) == mutations(src))  # детерминизм порядка
    res = probe(src, lambda m: True)
    results.append(res["killed"] == 5 and res["coverage"] == 100)
    res = probe(src, lambda m: False)
    results.append(res["killed"] == 0
                   and any("равенство на границе" in h for h in res["hints"]))
    res = probe(src, lambda m: "<=" in m)
    results.append(res["coverage"] == 20 and blocks_build(res))
    results.append(not blocks_build({"coverage": 100}))
    res = probe("x = 0\ny = 1\nz = 0\nw = 1\nv = 0\nu = 1", lambda m: True)
    results.append(res["total"] == 5 and res["coverage"] == 100)
    res = probe("x = 2", lambda m: True)
    results.append(res["report"] == "щуп: мутировать нечего")
    return sum(1 for r in results if r)


if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения G3b (щуп): {ok}/9")
    raise SystemExit(0 if ok == 9 else 20)
