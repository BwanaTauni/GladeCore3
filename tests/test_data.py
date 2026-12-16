"""test_data.py — проверки данных GladeCore: справочники, шрифт, фикстура."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"


def load(name):
    """Прочитать JSON из data/."""
    with (DATA / name).open("r", encoding="utf-8") as fh:
        return json.load(fh)


def test_items_nine_and_fields():
    """В items.json девять предметов, у каждого есть имя и форма."""
    items = load("items.json")["items"]
    assert len(items) == 9
    ids = [it["id"] for it in items]
    assert len(set(ids)) == 9
    for it in items:
        assert it["name"], it["id"]
        assert it["visual"]["shape"], it["id"]
        assert it["max_stack"] >= 1


def test_slots_nine_doll():
    """В slots.json ровно девять слотов куклы в правильном порядке."""
    slots = [s["id"] for s in load("slots.json")["slots"]]
    assert slots == ["head", "chest", "gloves", "feet", "ring1", "ring2",
                     "amulet", "hand_l", "hand_r"]


def test_recipes_five_at_workbench():
    """Пять рецептов верстака: топор 3, шлем 4, броня 6, перчатки 2, ботинки 3."""
    rec = {r["id"]: r for r in load("recipes.json")["recipes"]}
    assert len(rec) == 5
    want = {"wooden_axe": 3, "wooden_helmet": 4, "bark_armor": 6,
            "work_gloves": 2, "wooden_boots": 3}
    for rid, logs in want.items():
        assert rec[rid]["station"] == "workbench"
        assert rec[rid]["needs"] == [{"id": "wood_log", "count": logs}]


def test_world_layout_seven_trees():
    """В мире семь деревьев в заданных точках и старт игрока (640,500)."""
    w = load("world_objects.json")
    lay = w["layout"]
    assert lay["bounds"] == [1400, 900]
    assert lay["player_start"] == [640, 500]
    assert sorted(map(tuple, lay["trees"])) == sorted([
        (300, 240), (520, 170), (780, 230), (980, 410), (760, 560),
        (420, 520), (240, 640)])
    assert w["objects"]["tree"]["hp"] == 24
    assert w["objects"]["workbench"]["footprint"] == 16
    assert w["objects"]["workbench"]["build_cost"] == [
        {"id": "wood_log", "count": 6}]


def test_tuning_values():
    """Числа баланса в tuning.json совпадают с нормативом."""
    t = load("tuning.json")
    assert t["player"]["speed"] == 95.0
    assert t["player"]["reach_center"] == 34.0
    assert t["chop"]["base_interval_ms"] == 900
    assert t["chop"]["swing_frac"] == 0.45
    assert t["inventory"]["backpack_cols"] == 8
    assert t["inventory"]["backpack_rows"] == 3
    assert t["inventory"]["hotbar"] == 9
    assert t["day"]["length_s"] == 240.0
    assert t["screen"]["internal_w"] == 1920
    assert t["screen"]["internal_h"] == 1080
    assert t["screen"]["window_w"] == 1920
    assert t["screen"]["window_h"] == 1080


def test_font_glyphs():
    """Шрифт 5x7: 93 глифа, есть все заглавные буквы, цифры и знаки."""
    f = load("font_cyr5x7.json")
    g = f["glyphs"]
    assert len(g) == 93
    need = "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ0123456789 .,:;!()/-"
    missing = [ch for ch in need if ch != " " and ch not in g]
    assert missing == []
    for key, rows in g.items():
        assert len(rows.split("/")) == 7, key
        for r in rows.split("/"):
            assert len(r) == 5 and set(r) <= {"0", "1"}, key


def test_showcase_fixture():
    """Фикстура витрины: 7 деревьев, верстак, 17 брёвен, полная экипировка."""
    d = load("fixtures/showcase.json")
    assert d["version"] == 1
    ents = d["entities"]
    assert sum(1 for e in ents if e["type"] == "tree") == 7
    assert sum(1 for e in ents if e["type"] == "workbench") == 1
    inv = d["inventory"]["slots"]
    assert inv[0] == {"id": "wood_log", "count": 17}
    eq = d["equipment"]
    assert eq["hand_r"] == "wooden_axe"
    assert eq["head"] == "wooden_helmet"
    assert eq["amulet"] == "amber_amulet"
    assert eq["ring1"] == "copper_ring" and eq["ring2"] == "copper_ring"


def test_no_asset_files_in_data_or_src():
    """В данных и коде нет файлов-ассетов: всё рисуется и звучит кодом."""
    bad_ext = {".png", ".jpg", ".jpeg", ".bmp", ".gif", ".wav", ".ogg",
               ".mp3", ".ttf", ".otf", ".glsl", ".vert", ".frag"}
    for top in ("src", "data", "tools"):
        for path in (ROOT / top).rglob("*"):
            if path.is_file():
                assert path.suffix.lower() not in bad_ext, path
