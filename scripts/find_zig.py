"""find_zig.py — печатает путь к исполняемому файлу zig из пакета ziglang."""
import os


def main():
    """Найти zig в установленном пакете ziglang; пусто, если пакета нет."""
    try:
        import ziglang
    except ImportError:
        return
    folder = os.path.dirname(ziglang.__file__)
    path = os.path.join(folder, "zig")
    if os.path.isfile(path):
        print(path)


if __name__ == "__main__":
    main()
