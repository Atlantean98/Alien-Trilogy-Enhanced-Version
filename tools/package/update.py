"""The launcher's update check and installer (GitHub issue #57). Run by the launcher with the bundled Python; it never
runs by itself and never replaces the running copy.

    update.py check   --current 0.9.8-beta --out <file>
        Ask GitHub for the newest release (pre-releases count: every release so far is one). Writes
        "newer\t<tag>\t<release page>\t<zip size>" or "none" to <file>.
    update.py install --tag v0.9.9-beta --root <this copy's folder>
        Download that release's zip (only from this project's own release downloads), check GitHub's SHA-256 for it,
        unpack it into a new folder beside this one, copy the player's imported disc, settings, saves, replays and
        screenshots into it, and write the new launcher's path to <root>/game/update_done.txt.
        Progress goes to <root>/game/update_progress.txt ("percent\\nmessage"), errors to <root>/game/update_error.txt.
    update.py --self-test
        Runs both against a local test server (no internet needed).
"""
import hashlib
import json
import os
import re
import shutil
import sys
import tempfile
import urllib.request
import zipfile
from pathlib import Path

REPO = "Atlantean98/Alien-Trilogy-Enhanced-Version"
API = f"https://api.github.com/repos/{REPO}/releases?per_page=10"
DOWNLOADS = f"https://github.com/{REPO}/releases/download/"
AGENT = "AlienTrilogyLauncher"
# What a new copy gets from the old one: the imported disc, settings and saves, replays, screenshots and the launcher's choices.
CARRY = ["GameData", "decompilation/user", "replays", "screenshots", "launcher.cfg"]
# Not carried: what the new copy builds again itself (its launcher checks GameData and rebuilds these on its first start),
# and files its check moved aside.
SKIP = {"GameData/Isolation", "GameData/SURVIVAL", "GameData/SURVIVAL2", "GameData/SURVIVAL3", "GameData/Leftovers"}


def carried(path, game):
    rel = path.relative_to(game).as_posix()
    return not any(rel == s or rel.startswith(s + "/") for s in SKIP)


def version(text):
    """'v0.9.7.1-beta' -> ((0, 9, 7, 1), 0); a release without a suffix sorts after its betas."""
    text = text.strip().lstrip("vV")
    number, _, suffix = text.partition("-")
    parts = tuple(int(p) for p in re.findall(r"\d+", number))
    return parts + (0,) * (6 - len(parts)), 0 if suffix else 1


def fetch(url, timeout=10):
    return urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": AGENT, "Accept": "application/vnd.github+json"}), timeout=timeout)


def newest(api):
    releases = json.load(fetch(api))
    for release in releases:
        if release.get("draft"):
            continue
        zips = [a for a in release.get("assets", []) if a.get("name", "").lower().endswith(".zip")]
        if zips:
            return release, zips[0]
    return None, None


def check(current, out, api=API):
    result = "none"
    try:
        release, asset = newest(api)
        if release and version(release["tag_name"]) > version(current):
            result = f"newer\t{release['tag_name']}\t{release.get('html_url', '')}\t{asset.get('size', 0)}"
    except Exception as error:   # no network, GitHub down, rate limit: say nothing, try again next start
        print("update check failed:", error)
    Path(out).write_text(result + "\n", encoding="utf-8")
    print(result)


class Progress:
    def __init__(self, game):
        self.file = Path(game) / "update_progress.txt"

    def __call__(self, percent, message):
        tmp = self.file.with_suffix(".tmp")
        tmp.write_text(f"{int(percent)}\n{message}", encoding="utf-8")
        os.replace(tmp, self.file)
        print(f"{int(percent):3d}% {message}")


def free_folder(parent, name):
    target, n = parent / name, 2
    while target.exists():
        target, n = parent / f"{name} ({n})", n + 1
    return target


def install(tag, root, api=API, downloads=DOWNLOADS):
    root = Path(root).resolve()
    game = root / "game"
    progress = Progress(game)
    for name in ("update_done.txt", "update_error.txt"):
        (game / name).unlink(missing_ok=True)
    progress(0, f"Looking up {tag}...")
    release, asset = None, None
    for r in json.load(fetch(api)):
        if r.get("tag_name") == tag:
            zips = [a for a in r.get("assets", []) if a.get("name", "").lower().endswith(".zip")]
            release, asset = r, (zips[0] if zips else None)
    if not asset:
        raise RuntimeError(f"Release {tag} has no download.")
    url, size = asset["browser_download_url"], int(asset.get("size") or 0)
    if not url.startswith(downloads):
        raise RuntimeError("The download is not one of this project's own releases, so it was not fetched.")
    digest = (asset.get("digest") or "").lower()
    if not digest.startswith("sha256:"):
        raise RuntimeError("GitHub gave no checksum for this download, so it can't be checked. Download it from the release page instead.")
    parent = root.parent
    partial = parent / (asset["name"] + ".partial")
    staging = None
    try:
        # 1. download (0-60%)
        sha = hashlib.sha256()
        with fetch(url, timeout=30) as response, open(partial, "wb") as out:
            total = size or int(response.headers.get("Content-Length") or 0)
            done = 0
            while chunk := response.read(1 << 20):
                out.write(chunk); sha.update(chunk); done += len(chunk)
                progress(60 * done / total if total else 30, f"Downloading {tag}: {done / 1e6:.0f} of {total / 1e6:.0f} MB")
        if "sha256:" + sha.hexdigest() != digest:
            raise RuntimeError("The download didn't match its checksum (it may have been damaged on the way). Nothing was changed; try again later.")
        # 2. unpack beside this copy (60-75%)
        staging = Path(tempfile.mkdtemp(prefix=".update-", dir=parent))
        with zipfile.ZipFile(partial) as z:
            names = z.namelist()
            tops = {n.split("/", 1)[0] for n in names}
            if len(tops) != 1 or any(n.startswith("/") or ".." in Path(n).parts for n in names):
                raise RuntimeError("The download isn't laid out like a release of this game.")
            for i, info in enumerate(z.infolist()):
                z.extract(info, staging)
                if i % 50 == 0:
                    progress(60 + 15 * i / len(names), f"Unpacking {tag}...")
        top = staging / tops.pop()
        launchers = sorted(top.glob("*.exe"))
        if not launchers or not (top / "game").is_dir():
            raise RuntimeError("The download has no launcher in it.")
        target = free_folder(parent, top.name)
        os.replace(top, target)
        # 3. carry the player's things over (75-100%)
        files = [(f, target / "game" / f.relative_to(game)) for item in CARRY if (game / item).exists()
                 for f in ([game / item] if (game / item).is_file() else sorted(p for p in (game / item).rglob("*") if p.is_file()))
                 if carried(f, game)]
        files = [(f, dest) for f, dest in files if not dest.exists()]   # never replace a file the new release ships
        total = sum(f.stat().st_size for f, _ in files) or 1
        done = 0
        for f, dest in files:
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(f, dest)
            done += f.stat().st_size
            progress(75 + 25 * done / total, "Copying your imported disc, settings and saves...")
        new_launcher = target / launchers[0].name
        (game / "update_done.txt").write_text(str(new_launcher), encoding="utf-8")
        progress(100, f"{tag} is installed in {target.name}.")
        return new_launcher
    finally:
        partial.unlink(missing_ok=True)
        if staging:
            shutil.rmtree(staging, ignore_errors=True)


def self_test():
    """Serves a fake release list and zip on localhost, then checks: newer/same/older versions, no network, a bad
    checksum (nothing installed), a good install with everything carried over, and a name clash beside the old copy."""
    import http.server
    import threading
    work = Path(tempfile.mkdtemp(prefix="update-test-"))
    try:
        site = work / "site"; site.mkdir()
        name = "Alien_Trilogy_Enhanced_Version_v9.9.9-beta"
        with zipfile.ZipFile(site / f"{name}.zip", "w") as z:
            z.writestr(f"{name}/Alien Trilogy Enhanced Version.exe", "new launcher")
            z.writestr(f"{name}/game/decompilation/cpp/build/recovered_world_explorer.exe", "new game")
        data = (site / f"{name}.zip").read_bytes()
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), lambda *a: http.server.SimpleHTTPRequestHandler(*a, directory=str(site)))
        threading.Thread(target=server.serve_forever, daemon=True).start()
        base = f"http://127.0.0.1:{server.server_port}/"

        def publish(digest):
            (site / "releases.json").write_text(json.dumps([
                {"tag_name": "v9.9.10-beta", "draft": True, "assets": [{"name": "x.zip"}]},
                {"tag_name": "v9.9.9-beta", "prerelease": True, "html_url": base + "notes", "assets": [
                    {"name": "notes.txt"}, {"name": f"{name}.zip", "size": len(data), "digest": digest,
                                            "browser_download_url": base + f"{name}.zip"}]}]))
        publish("sha256:" + hashlib.sha256(data).hexdigest())
        api = base + "releases.json"
        old = work / "Alien_Trilogy_Enhanced_Version_v0.9.8-beta"
        for rel, text in {"Alien Trilogy Enhanced Version.exe": "old", "game/GameData/package-ready.txt": "ready\n", "game/GameData/PS1/CD/SLUS_000.07": "disc",
                          "game/decompilation/user/settings.txt": "mine", "game/decompilation/user/saves/slot1.sav": "save",
                          "game/replays/r1.atr": "replay", "game/screenshots/s.png": "shot", "game/launcher.cfg": "2\nupdates 1\n",
                          "game/GameData/Isolation/1/L901LEV.MAP": "old level", "game/GameData/Leftovers/x/stray.bin": "stray",
                          "game/decompilation/cpp/build/recovered_world_explorer.exe": "old game"}.items():
            (old / rel).parent.mkdir(parents=True, exist_ok=True); (old / rel).write_text(text)
        out = work / "check.txt"

        def expect(condition, what):
            if not condition:
                raise SystemExit("update self-test FAILED: " + what)
        assert version("v0.9.7.1-beta") > version("0.9.7-beta") and version("0.9.8") > version("0.9.8-beta") and version("v0.10.0-beta") > version("0.9.9")
        check("0.9.8-beta", out, api); expect(out.read_text().startswith("newer\tv9.9.9-beta\t"), "newer release not offered (drafts must be skipped)")
        check("9.9.9-beta", out, api); expect(out.read_text().strip() == "none", "same version offered")
        check("10.0", out, api); expect(out.read_text().strip() == "none", "older version offered")
        check("0.9.8-beta", out, "http://127.0.0.1:9/none"); expect(out.read_text().strip() == "none", "no network should mean no offer")
        publish("sha256:" + "0" * 64)
        try:
            install("v9.9.9-beta", old, api, base); expect(False, "a bad checksum was installed")
        except RuntimeError as error:
            expect("checksum" in str(error), f"wrong error for a bad checksum: {error}")
        expect(not (work / name).exists() and not list(work.glob("*.partial")) and not list(work.glob(".update-*")), "a failed update left files behind")
        try:
            install("v9.9.9-beta", old, api, "https://github.com/"); expect(False, "a download from elsewhere was fetched")
        except RuntimeError as error:
            expect("own releases" in str(error), f"wrong error for a foreign download: {error}")
        publish("sha256:" + hashlib.sha256(data).hexdigest())
        launcher = install("v9.9.9-beta", old, api, base)
        new = work / name
        expect(launcher == new / "Alien Trilogy Enhanced Version.exe" and launcher.read_text() == "new launcher", "new launcher missing")
        for rel in ("game/GameData/PS1/CD/SLUS_000.07", "game/decompilation/user/settings.txt", "game/decompilation/user/saves/slot1.sav",
                    "game/replays/r1.atr", "game/screenshots/s.png", "game/launcher.cfg"):
            expect((new / rel).read_bytes() == (old / rel).read_bytes(), f"{rel} not carried over")
        expect((new / "game/decompilation/cpp/build/recovered_world_explorer.exe").read_text() == "new game", "an old copy's file replaced one the release ships")
        expect(not (new / "game/GameData/Isolation").exists() and not (new / "game/GameData/Leftovers").exists(), "generated levels or leftovers were carried over")
        expect((old / "Alien Trilogy Enhanced Version.exe").read_text() == "old", "the old copy was changed")
        expect(Path((old / "game/update_done.txt").read_text()) == launcher, "update_done.txt wrong")
        again = install("v9.9.9-beta", old, api, base)
        expect(again.parent.name == name + " (2)", "a second install should not overwrite the first")
        server.shutdown()
        print("update self-test passed")
    finally:
        shutil.rmtree(work, ignore_errors=True)


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    args = dict(zip(argv[1::2], argv[2::2]))
    if argv[:1] == ["check"]:
        return check(args["--current"], args["--out"])
    if argv[:1] == ["install"]:
        game = Path(args["--root"]) / "game"
        try:
            install(args["--tag"], args["--root"])
        except Exception as error:
            (game / "update_error.txt").write_text(str(error) if isinstance(error, RuntimeError) else
                                                  f"The update could not finish ({error}). This copy is unchanged.", encoding="utf-8")
            print("update failed:", error)
            return 1
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]) or 0)
