"""Точка входа самопроверки двойников: python -m detprof.raid."""
from detprof.raid import selftest

if __name__ == "__main__":
    ok = selftest()
    print(f"контрольные значения G3 (двойники): {ok}/7")
    raise SystemExit(0 if ok == 7 else 20)
