"""test_corecli.py — сценарии ядра через corecli: срез «голые руки -> топор»."""
import json
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
CLI = ROOT / "build" / "linux" / "corecli"
DATA = ROOT / "data"


class Cli:
    """Живой процесс corecli: по одной JSON-строке на запрос."""

    def __init__(self):
        self.proc = subprocess.Popen(
            [str(CLI), "--data-dir", str(DATA)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            stderr=subprocess.PIPE, text=True)

    def call(self, **req):
        """Отправить запрос и вернуть разобранный ответ."""
        self.proc.stdin.write(json.dumps(req) + "\n")
        self.proc.stdin.flush()
        line = self.proc.stdout.readline()
        return json.loads(line)

    def ok(self, **req):
        """Запрос, который обязан завершиться успешно."""
        r = self.call(**req)
        assert r["ok"], r
        return r["data"]

    def close(self):
        self.proc.stdin.close()
        self.proc.wait(timeout=10)


@pytest.fixture()
def cli():
    """Фикстура: один процесс corecli на тест."""
    if not CLI.is_file():
        pytest.skip("corecli не собран: bash scripts/build.sh linux")
    c = Cli()
    yield c
    c.close()


def test_ping_and_new(cli):
    """Ядро отвечает на ping и создаёт новый мир из семи деревьев."""
    assert cli.ok(op="ping")["pong"] is True
    d = cli.ok(op="new", seed=7)
    assert d["day"] == 1 and d["tick"] == 0
    trees = [e for e in d["entities"] if e["type"] == "tree"]
    assert len(trees) == 7
    assert d["player"] == [640, 500]
    assert d["inventory"]["slots"][0] is None


def test_stats_reference_values(cli):
    """Контрольные значения характеристик по формулам 3.9."""
    cli.ok(op="new", seed=1)
    s = cli.ok(op="stats")
    assert (s["tree_damage"], s["chop_interval_ms"]) == (2, 900)
    assert s["tool"] == "bare_hands"
    cli.ok(op="add", id="wooden_axe", count=1)
    cli.ok(op="equip", item="wooden_axe")
    s = cli.ok(op="stats")
    assert (s["tree_damage"], s["chop_interval_ms"]) == (5, 563)
    cli.ok(op="add", id="work_gloves", count=1)
    cli.ok(op="equip", item="work_gloves")
    assert cli.ok(op="stats")["chop_interval_ms"] == 529
    cli.ok(op="add", id="amber_amulet", count=1)
    cli.ok(op="equip", item="amber_amulet")
    assert cli.ok(op="stats")["tree_damage"] == 6


def test_boots_and_two_rings_speed(cli):
    """Ботинки и два кольца: скорость 104.5 в обоих случаях."""
    cli.ok(op="new", seed=2)
    cli.ok(op="add", id="wooden_boots", count=1)
    cli.ok(op="equip", item="wooden_boots")
    assert cli.ok(op="stats")["move_speed"] == pytest.approx(104.5)
    cli.ok(op="unequip", slot="feet")
    cli.ok(op="add", id="copper_ring", count=2)
    cli.ok(op="equip", item="copper_ring")
    cli.ok(op="equip", item="copper_ring")
    assert cli.ok(op="stats")["move_speed"] == pytest.approx(104.5)


def test_inventory_stack_and_limits(cli):
    """Рюкзак: 33 ячейки, стопка брёвен до 50, перенос и обмен."""
    cli.ok(op="new", seed=3)
    d = cli.ok(op="add", id="wood_log", count=60)
    assert d["added"] == 60 and d["left"] == 0
    inv = cli.ok(op="move", **{"from": 0, "to": 5})
    assert inv["slots"][5] == {"id": "wood_log", "count": 50}
    assert inv["slots"][0] is None
    assert inv["slots"][1] == {"id": "wood_log", "count": 10}
    assert len(inv["slots"]) == 33


def test_craft_requires_materials_and_station(cli):
    """Крафт топора: без брёвен отказ, с 3 брёвнами — успех у верстака."""
    cli.ok(op="new", seed=4)
    r = cli.call(op="craft", recipe="wooden_axe", station="workbench")
    assert not r["ok"] and r["error"].startswith("NO_MATERIALS")
    cli.ok(op="add", id="wood_log", count=3)
    d = cli.ok(op="craft", recipe="wooden_axe", station="workbench")
    assert d["inventory"]["slots"][0] == {"id": "wooden_axe", "count": 1}


def test_place_workbench_uses_six_logs(cli):
    """Верстак ставится по сетке 8x8 и съедает 6 брёвен."""
    cli.ok(op="new", seed=5)
    cli.ok(op="set_pos", x=640, y=400, fx=0, fy=1)
    cli.ok(op="add", id="wood_log", count=8)
    d = cli.ok(op="place", type="workbench", x=605, y=431)
    assert d["x"] % 8 == 0 and d["y"] % 8 == 0
    assert d["inventory"]["slots"][0] == {"id": "wood_log", "count": 2}
    r = cli.call(op="place", type="workbench", x=605, y=431)
    assert not r["ok"] and r["error"].startswith("BLOCKED")


def test_chop_tree_bare_hands_gives_logs(cli):
    """Дерево голыми руками: 12 ударов по 2 урона, потом брёвна и пенёк."""
    cli.ok(op="new", seed=6)
    st = cli.ok(op="dump")
    tree = [e for e in st["entities"] if e["type"] == "tree"][0]
    cli.ok(op="set_pos", x=tree["x"], y=tree["y"] + 20, fx=0, fy=-1)
    d = cli.ok(op="chop_until", limit=1500, mx=0, my=0, chop=True)
    assert d["landed"] is True
    assert d["drops"] >= 3
    cli.ok(op="tick", n=40, mx=0, my=-1, chop=False)
    st2 = cli.ok(op="dump")
    assert cli.ok(op="count", id="wood_log")["count"] >= 3
    assert any(e["type"] == "tree" and e["state"] == "stump"
               for e in st2["entities"])


def test_save_and_load_round_trip(cli, tmp_path):
    """Сохранение и загрузка: состояние мира не меняется."""
    cli.ok(op="new", seed=8)
    cli.ok(op="add", id="wood_log", count=12)
    cli.ok(op="set_pos", x=700, y=420, fx=1, fy=0)
    save_path = tmp_path / "save.json"
    cli.ok(op="save", path=str(save_path))
    before = cli.ok(op="dump")
    cli.ok(op="new", seed=99)
    cli.ok(op="load", path=str(save_path))
    after = cli.ok(op="dump")
    assert before["player"] == after["player"]
    assert before["inventory"] == after["inventory"]
    assert len(before["entities"]) == len(after["entities"])
    r = cli.call(op="load", path=str(tmp_path / "nope.json"))
    assert not r["ok"] and r["error"].startswith("IO_ERROR")


def test_load_showcase_fixture(cli):
    """Витрина-фикстура грузится и даёт контрольные 6 / 529 / 114 / 120 / 3."""
    cli.ok(op="load_fixture", path="fixtures/showcase.json")
    s = cli.ok(op="stats")
    assert (s["tree_damage"], s["chop_interval_ms"]) == (6, 529)
    assert s["move_speed"] == pytest.approx(114.0)
    assert (s["max_hp"], s["armor"]) == (120, 3)
    assert s["tool"] == "wooden_axe"
