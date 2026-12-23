"""The packaged game's disc import: checks and imports the player's own CUE/BIN or CHD, then builds the generated levels.

Run by the launcher with the bundled Python. Progress goes to import_progress.txt beside the game folder
("<percent>\\n<message>"), a failure's reason to import_error.txt; the exit code is 0 on success.
"""
import argparse
import builtins
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import traceback

# Raise this (and the launcher's ImportVersion) when a release changes what the import writes: an updated copy then asks
# for the disc again instead of using the old import. Imports from before this line existed count as 1.
IMPORT_VERSION = 1
GAME = Path(__file__).resolve().parents[2]          # <package>/game
sys.path.insert(0, str(GAME / "tools"))
PROGRESS = GAME / "import_progress.txt"
ERROR = GAME / "import_error.txt"
_print = builtins.print
state = {"percent": 1}


def scrub(text):
    """Keep the player's Windows user folder and name out of the log and errors (players attach them to bug reports)."""
    text = str(text)
    profile = os.environ.get("USERPROFILE", "")
    for form in {profile, profile.replace("\\", "/"), profile.replace("\\", "\\\\")}:
        if len(form) >= 4:
            text = re.sub(re.escape(form), "%USERPROFILE%", text, flags=re.I)
    name = os.environ.get("USERNAME", "")
    if len(name) >= 3:
        text = re.sub(r"(?<![A-Za-z0-9])" + re.escape(name) + r"(?![A-Za-z0-9])", "<user>", text, flags=re.I)
    return text


def progress(percent, message):
    """Tell the launcher how far the import is. Never fails the import: the launcher reads this file several times a
    second (and antivirus may scan it), so Windows can refuse to replace it for a moment; then retry, write it in place,
    or skip this update."""
    state["percent"] = max(state["percent"], percent)
    text = f"{state['percent']}\n{scrub(message)}"
    temporary = PROGRESS.with_suffix(".tmp")
    for _ in range(20):
        try:
            temporary.write_text(text, encoding="utf-8")
            os.replace(temporary, PROGRESS)
            return
        except OSError:
            time.sleep(0.05)
    try:
        PROGRESS.write_text(text, encoding="utf-8")   # the launcher shares write access, so this usually works
    except OSError:
        pass


def watch(*args, **kwargs):
    """Turn the importer's own messages into launcher progress."""
    _print(*(scrub(a) for a in args), **kwargs)
    text = " ".join(str(a) for a in args)
    if m := re.match(r"Extracting CD audio track (\d+)", text):
        progress(min(55, 20 + int(m.group(1)) * 2), f"Extracting the music (CD track {m.group(1)})...")
    elif text.startswith("Copying movie "):
        progress(min(85, state["percent"] + 2), "Copying the cinematics: " + Path(text[14:]).stem.title() + "...")
    elif text.startswith("> "):
        progress(min(97, max(state["percent"], 86) + 3), "Building the Survival arenas and Extermination levels...")


GENERATED = ("Isolation", "SURVIVAL", "SURVIVAL2", "SURVIVAL3")   # built from the disc by build_game_data, never shipped


def write_ready(release):
    """package-ready.txt: the launcher plays only with this. "release" names the version that last checked and built
    GameData, so a copy updated (or unzipped over an older one) checks it once on its first start (refresh)."""
    text = f"ready\nimport-version {IMPORT_VERSION}\n" + (f"release {release}\n" if release else "")
    (GAME / "GameData" / "package-ready.txt").write_text(text)


def build_levels():
    """The Survival arenas and Extermination levels, from the imported disc, by this copy's own tools."""
    import build_game_data

    def run(script):   # the level builders run as their own processes: pass their output through scrub()
        print(f"> {script.relative_to(build_game_data.ROOT)}")
        done = subprocess.run([sys.executable, str(script)], cwd=build_game_data.ROOT, capture_output=True,
                              text=True, errors="replace")
        for line in (done.stdout + done.stderr).splitlines():
            _print(scrub(line))
        if done.returncode:
            raise RuntimeError(f"{script.name} failed (exit code {done.returncode}); see import.log")

    build_game_data.run = run
    build_game_data.main()


def refresh(release):
    """First start after an update, or after a new version was unzipped over an old one: GameData came from another
    copy. Check every imported disc file against the disc's list (a file another copy, a mod or a bad copy changed
    is caught here: issue 76), move files the import never writes out of the disc folder, and rebuild the generated
    levels with this version's tools. Saves and settings are not touched."""
    import hashlib
    import json
    data = GAME / "GameData"
    cd = data / "PS1" / "CD"
    expected = json.loads((GAME / "DemoWork" / "supported_files.json").read_text())
    names = {name.upper(): name for name in expected}
    progress(2, "Checking your imported disc files...")
    bad = []
    for i, (name, descriptor) in enumerate(expected.items()):
        path = cd / name
        ok = path.is_file() and path.stat().st_size == descriptor["size"]
        if ok:
            sha = hashlib.sha256()
            with open(path, "rb") as f:
                while chunk := f.read(1 << 20):
                    sha.update(chunk)
            ok = sha.hexdigest() == descriptor["sha256"]
        if not ok:
            bad.append(name)
        progress(2 + 60 * (i + 1) // len(expected), "Checking your imported disc files...")
    if bad:
        (data / "package-ready.txt").unlink(missing_ok=True)
        print("Disc files that do not match the disc:", ", ".join(bad))
        raise ValueError(f"{len(bad)} of your imported disc files ({bad[0]}{', ...' if len(bad) > 1 else ''}) don't match the "
                         "disc: they may have come from an older copy or been changed. Choose RE-IMPORT DISC and select your "
                         ".cue or .chd file again; your settings and saves are kept.")
    strays = sorted(p for p in cd.rglob("*") if p.is_file() and p.relative_to(cd).as_posix().upper() not in names)
    if strays:
        aside = data / "Leftovers" / time.strftime("%Y-%m-%d %H-%M-%S")
        for path in strays:
            target = aside / path.relative_to(cd)
            target.parent.mkdir(parents=True, exist_ok=True)
            os.replace(path, target)
            print(f"Moved aside (the import never writes it): {path.relative_to(cd).as_posix()}")
        for folder in sorted((p for p in cd.rglob("*") if p.is_dir()), key=lambda p: len(p.parts), reverse=True):
            if not any(folder.iterdir()):
                folder.rmdir()
    progress(65, "Building the Survival arenas and Extermination levels...")
    for name in GENERATED:
        shutil.rmtree(data / name, ignore_errors=True)
    build_levels()
    write_ready(release)
    progress(100, "Done")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--disc", type=Path)
    parser.add_argument("--refresh", action="store_true", help="check GameData from another copy and rebuild its levels")
    parser.add_argument("--release", default="", help="the version doing this, written to package-ready.txt")
    args = parser.parse_args()
    disc = args.disc
    for path in (ERROR, PROGRESS):
        path.unlink(missing_ok=True)
    try:
        if args.refresh:
            builtins.print = watch
            refresh(args.release)
            return 0
        if disc is None:
            raise ValueError("Choose the disc image's .cue or .chd file.")
        if disc.suffix.lower() not in (".cue", ".bin", ".chd"):
            raise ValueError("Choose the disc image's .cue or .chd file (a BIN/CUE or CHD dump of your own disc).")
        if disc.suffix.lower() == ".cue" and not re.search(r'^\s*FILE\s+"[^"]+"\s+BINARY', disc.read_text(errors="replace"), re.I | re.M):
            raise ValueError("That .cue file does not name any .bin tracks.")
        builtins.print = watch
        progress(5, "Checking your disc image (Alien Trilogy, NTSC-U, SLUS-00007)...")
        import import_pc_ps1
        progress(10, "Verifying and copying the game files...")
        import_pc_ps1.install(disc, GAME)
        progress(86, "Building the Survival arenas and Extermination levels...")
        build_levels()
        write_ready(args.release)
        progress(100, "Done")
        return 0
    except BaseException as error:   # noqa: BLE001 - every failure is reported to the launcher
        builtins.print = _print
        print(scrub(traceback.format_exc()))
        message = str(error) or type(error).__name__
        if isinstance(error, FileNotFoundError):
            message = "A file named by the disc image is missing: " + message
        ERROR.write_text(scrub(message), encoding="utf-8")
        return 1


if __name__ == "__main__":
    sys.exit(main())
