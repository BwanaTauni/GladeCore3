"""test_stand.py — проверки расширенного стенда GladeCore (detprof/glade*.py)."""
import struct
import tempfile
from pathlib import Path

from detprof import glade_build, glade_report, gladecfg

ROOT = Path(__file__).resolve().parent.parent


def test_config_normative_limits():
    """Конфигурация стенда: лимиты 250/100/40 и шесть сценариев превью."""
    cfg = gladecfg.load(ROOT)
    assert cfg["limits"] == {"max_lines": 250, "max_line_width": 100,
                             "max_func_lines": 40}
    p = cfg["previews"]
    assert p["expect_size"] == [1920, 1080]
    assert p["scenarios"] == ["shot_glade", "shot_chop", "shot_fall",
                              "shot_inventory", "shot_workbench",
                              "shot_night"]
    assert len(p["files"]) == 6
    assert "src/core" in cfg["arch"]["no_raylib_roots"]
    assert cfg["arch"]["color_literals_except"][0] == "src/render/palette.hpp"


def test_pe_parser_reads_pe32plus():
    """Разбор заголовка PE: искусственный PE32+ x86_64 распознаётся."""
    buf = bytearray(512)
    buf[0:2] = b"MZ"
    struct.pack_into("<I", buf, 0x3C, 0x80)
    buf[0x80:0x84] = b"PE\x00\x00"
    struct.pack_into("<H", buf, 0x84, 0x8664)
    struct.pack_into("<H", buf, 0x80 + 24, 0x20B)
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "fake.exe"
        path.write_bytes(bytes(buf))
        info = glade_build.pe_info(path)
    assert info["mz"] and info["pe"]
    assert info["machine"] == 0x8664 and info["magic"] == 0x20B


def test_plain_summary_has_counts():
    """Человекочитаемая сводка называет число проблем и замечаний."""
    text = glade_report.plain_summary(["беда"], ["мелочь"], ["limits"])
    assert "проблем" in text and "Замечание 1: мелочь" in text
    assert "limits" in text
    only_y = glade_report.plain_summary([], ["мелочь"], ["limits"])
    assert "серьёзных проблем нет" in only_y and "замечаний 1" in only_y
    ok = glade_report.plain_summary([], [], ["limits", "build"])
    assert "всё в порядке" in ok
