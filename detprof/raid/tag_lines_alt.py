"""Двойник tag: та же маркировка строк, другая реализация (RAID, W09)."""


def run(data):
    """bytes -> bytes — двойник tag_lines.run (спецификация та же)."""
    if not isinstance(data, (bytes, bytearray)):
        raise TypeError("tag: ждётся bytes")
    try:
        text = bytes(data).decode("utf-8")
    except UnicodeDecodeError as exc:
        raise ValueError("tag: не UTF-8") from exc
    lines = [ln for ln in text.split("\n") if ln]
    body = "\n".join(f"{n:02d}: {ln}" for n, ln in enumerate(lines, start=1))
    return (body + "\n" if body else "").encode("utf-8")
