"""Stages the UI library's third-party code: Dear ImGui.

Run from anywhere:
    python3 thirdparty/build_dependencies.py

Produces:
    thirdparty/include/imgui/   ImGui sources, backends and fonts
"""

import glob
import os
import re
import shutil
import sys

from zipfile import ZipFile

IMGUI_VERSION = "1.91.9b-docking"

script_dir = os.path.dirname(os.path.abspath(__file__))
temp_dir = os.path.join(script_dir, "temp")
include_dir = os.path.join(script_dir, "include")

def banner(text: str):
    print("\n============================================================================")
    print(text)
    print("============================================================================\n")


def delete_folders(*folders: str):
    for folder in folders:
        if os.path.exists(folder):
            shutil.rmtree(folder)

def imgui_unpack():
    banner("Unpacking ImGui")

    with ZipFile(os.path.join(script_dir, f"imgui-{IMGUI_VERSION}.zip"), "r") as imgui_zip:
        imgui_zip.extractall(temp_dir)

    imgui_dir = os.path.join(temp_dir, f"imgui-{IMGUI_VERSION}")
    imgui_include_dir = os.path.join(include_dir, "imgui")

    shutil.copytree(os.path.join(imgui_dir, "backends"),
                    os.path.join(imgui_include_dir, "backends"), dirs_exist_ok=True)
    shutil.copytree(os.path.join(imgui_dir, "misc", "fonts"),
                    os.path.join(imgui_include_dir, "misc", "fonts"), dirs_exist_ok=True)

    for path in glob.glob(imgui_dir + "/*"):
        if os.path.isfile(path) and re.search(r"\.(cpp|h|inl)$", path):
            shutil.copy2(path, imgui_include_dir, follow_symlinks=False)

    banner("Finish Unpacking ImGui")

def main() -> int:
    try:
        delete_folders(temp_dir, include_dir)
        os.mkdir(temp_dir)
        os.mkdir(include_dir)

        imgui_unpack()
        return 0

    except Exception as e:
        print(f"An error occurred: {e}", file=sys.stderr)
        delete_folders(include_dir)
        return 1

    finally:
        delete_folders(temp_dir)


if __name__ == "__main__":
    sys.exit(main())

