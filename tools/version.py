"""The version of a build, from git's tags: v0.1 on the tag itself, v0.1-3-g1a2b3c4 three commits later, with -dirty when files have changed since.

    python tools/version.py            print it
TREK_VERSION in the environment has priority (the releases of .github/workflows/build.yml).  Every build script gives it to
src/platform/shared/version.cpp, but dos-original has no version: it is to be the original program."""
import os, pathlib, re, subprocess
R = pathlib.Path(__file__).resolve().parents[1]


def version():
    name = os.environ.get("TREK_VERSION")
    if not name:
        try: name = subprocess.run(["git", "describe", "--tags", "--match", "v[0-9]*", "--always", "--dirty"], cwd=R, capture_output=True, text=True).stdout.strip()
        except OSError: name = ""
    return re.sub(r"[^\w.+-]", "-", name) or "dev"            # a branch may be called a/b


def write_header(folder):
    """trek_version.h for the Watcom builds, whose compiler takes no quotes on its command line."""
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "trek_version.h").write_text(f'#define TREK_VERSION "{version()}"\n')


if __name__ == "__main__": print(version())
