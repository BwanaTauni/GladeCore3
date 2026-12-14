"""Двойник cut: та же чистка строк, другая реализация (RAID, W09)."""
MAX = 200


def _keep(s):
    """Строка проходит фильтр cut: непустая, не комментарий, в лимите."""
    if not s or s.startswith("#"):
        return False
    if len(s) > MAX:
        raise ValueError("cut: строка длиннее лимита")
    return True


def run(data):
    """bytes -> bytes — двойник cut_lines.run (спецификация та же)."""
    if not isinstance(data, (bytes, bytearray)):
        raise TypeError("cut: ждётся bytes")
    try:
        text = bytes(data).decode("utf-8")
    except UnicodeDecodeError as exc:
        raise ValueError("cut: не UTF-8") from exc
    kept = [s for s in (ln.strip() for ln in text.split("\n")) if _keep(s)]
    return ("\n".join(kept) + "\n" if kept else "").encode("utf-8")
