"""DetProf v3.1 — КОНСТАНТЫ СТЕНДА (таблица законов).

Файл содержит только значения и комментарии — логики здесь нет намеренно.
Это «таблица законов» для согласования заказчиком.
Правка любой константы = политическая волна с явным одобрением.
Единицы: строки — физические; время — миллисекунды (мс); доля — 0..1; % — 0..100.
Ревизия значений: 3.1 FINAL (конституция, раздел <3_LIMITS>).
"""

# --- Лимиты кода (проверяет G1) --------------------------------------------
FILE_MAX_LINES = 250        # жёсткий лимит: строк в файле
FILE_WARN_LINES = 230       # предупреждение: файл почти полон
FILE_MAX_COLS = 100         # жёсткий лимит: ширина строки в символах
FUNC_MAX_LINES = 40         # жёсткий лимит: строк в функции/методе

# --- Волна и отчёты (протокол волн) ---------------------------------------
WAVE_MAX_FILES = 2          # кодовых файлов за волну (MAP.md — спутник)
REPORT_LINES = 10           # ровно столько строк в отчёте волны
BRIEF_MAX_LINES = 25        # максимум строк в билете волны
MAP_MAX_LINES = 80          # лимит корневой карты: больше -> делить проект

# --- Замеры (G4: COLD/WARM, TIE, красная скорость) -------------------------
WARM_RUNS = 16              # прогонов WARM: ровно 8 пар A-B-A-B...
COLD_RUNS = 5               # запусков процесса с нуля (COLD START)
TIE_MARGIN = 0.15           # ничья при |A-B| <= 15% -> берём более простой
RED_FACTOR = 2.0            # RED скорости: med > 2*bud ИЛИ med > 2*base
HEAT_COLD_MS = 5            # граница тегов: [COLD] < 5 мс
HEAT_WARM_MS = 30           # граница тегов: [WARM] <= 30 мс, [HOT] > 30 мс

# --- Эталоны и мутационный щуп (G2/G3/G3b) --------------------------------
GOLDEN_MIN = 5              # минимум золотых пар на RAID-узел (из них 2 краевых)
POISON_MIN = 2              # минимум отравленных кейсов (из них 1 на отказ)
PROBE_MAX = 5               # мутантов на узел за прогон щупа
PROBE_COVERAGE_MIN = 80.0   # % убитых мутантов; ниже -> сборка запрещена

# --- Пломбы (SEALS) --------------------------------------------------------
SEALS_ALGO = "sha256-lf"    # CRLF->LF, затем SHA-256 (см. detprof/seals.py)
SEAL_ID_LEN = 8             # длина короткого отпечатка SEAL-ID

# --- Коды выхода команд (RESULT.json и оболочка) ---------------------------
EXIT_GREEN = 0              # ЗЕЛЁНЫЙ
EXIT_YELLOW = 10            # ЖЁЛТЫЙ
EXIT_RED = 20               # КРАСНЫЙ
EXIT_STAND = 30             # стенд сломан (волна REPAIR)

# --- Служебные имена и каталоги (править = ревизия форматов) --------------
SEALS_FILE = "SEALS.json"
MAP_FILE = "MAP.md"
STATUS_FILE = "STATUS.md"
HEATMAP_FILE = "HEATMAP.md"
REPORTS_DIR = "detprof/reports"            # изменчивая зона, вне пломб
BACKUP_DIR = "detprof/reports/backup"      # backup-копии билета-замка
WAVE_TICKET = "detprof/reports/wave.json"  # активный билет-замок
HEAT_HISTORY = "detprof/reports/heat_history.tsv"

# --- Область пломб по умолчанию -------------------------------------------
# Авторитетный список фиксируется в SEALS.json при первом seal --approve (W07).
DEFAULT_INCLUDE = [
    # Авторитетный список фиксируется в SEALS.json при seal --approve.
    # W16: финальная пломба — весь движок и механизмы входят в область.
    "src/core",           # ядро боевой утилиты (появится; допись = одобрение)
    "contracts",          # REGISTRY.json — единственный источник истины (I-4)
    "fixtures",           # _stand/golden/poison — правка = волна FIXTURE
    "detprof/__main__.py",      # точка входа — готова
    "detprof/bench.py",         # хронометр G4 (W10)
    "detprof/brief.py",         # билет волны (W14)
    "detprof/build.py",         # сборка релиза (W13)
    "detprof/cli.py",           # пульт: бэкенды подключаются сами (dispatch)
    "detprof/config.py",        # константы (одобрены W01)
    "detprof/eve_lexicon.json", # словарь позывных EVE: системы и корпуса (W19)
    "detprof/fixtures.py",      # судья эталонов и проб (W06)
    "detprof/g1_integrity.py",  # надсмотрщик G1 (W04)
    "detprof/g2_contracts.py",  # рубеж контрактов G2 (W08)
    "detprof/g5_seams.py",      # матрица стыков G5 (W12)
    "detprof/heatmap.py",       # тепловая карта (W11)
    "detprof/maplib.py",        # исполняемая карта (W05)
    "detprof/probe.py",         # мутационный щуп G3b (W09)
    "detprof/raid",             # RAID-двойники и их пульт (W09)
    "detprof/restore.py",       # служебный указатель «Отката» (W14)
    "detprof/rules.py",         # предикаты/eq/refusal (W03)
    "detprof/schema.py",        # мини-DSL схем (W03)
    "detprof/seals.py",         # механизм пломб (W01)
    "detprof/wavelock.py",      # билет-замок и «Откат» (W14)
]
DEFAULT_EXCLUDE = [
    "detprof/reports",  # отчёты, билеты, backup — изменчивое (I-7)
    "detprof/logs",
    "STATUS.md",        # журнал волн — пишут только команды
    "HEATMAP.md",       # тепловая карта — пишут только команды
    "dist",             # сборка — результат, не источник
    "__pycache__",
    "*.pyc",
]
