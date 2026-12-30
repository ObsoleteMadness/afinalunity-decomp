"""The scripts that play the game (tools/playthrough, docs/playthrough.md), as whole files: for tools/playthrough.py and for the web page."""
import json, pathlib, re, sys

R = pathlib.Path(__file__).resolve().parents[1]
STORY = R / "tools/playthrough/story.txt"
BRANCHES = R / "tools/playthrough/branches"
WORLDS = R / "docs/debug-monitor.md"          # its lists are written by tools/debug_lists.py
FAST = 100                                    # up to the place where a branch leaves the story
# Tried on 2026-12-30: no background, no Enterprise or no conversation (the designers' leftovers), and close-ups that need the room before them
NOT_TO_ENTER = {"0211", "0214", "030f", "050b", "050c", "050d", "0705", "1002", "1003", "1004", "1006", "1007", "1020"}


def parts(script):
    """What is played before a branch (a script that begins with `#after SECTION: COMMAND`), or nothing, and the script."""
    text = pathlib.Path(script).read_text("utf-8")
    after = re.match(r"#after (.*): (.*)\n", text)
    if not after: return "", text
    story = STORY.read_text("utf-8")
    section = story.find("\n# ---- " + after[1])
    place = story.find("\n" + after[2] + "\n", section)
    if section < 0 or place < 0: sys.exit(f"{script}: story.txt has no {after[1]}: {after[2]}")
    return story[:place + len(after[2]) + 2], text


def write_site(directory):
    """scripts/*.txt with scripts/index.json, and worlds.json, for the web page (src/platform/web/index.html).  `speed 1` is the speed that the
    page's visitor chooses, and in place of `quit` the visitor plays on."""
    to = pathlib.Path(directory) / "scripts"
    to.mkdir(parents=True, exist_ok=True)
    for old in to.glob("*"): old.unlink()
    index = []
    for script in [STORY, *sorted(BRANCHES.glob("*.txt"))]:
        before, text = parts(script)
        text = (f"speed {FAST}\n{before}" if before else "") + "speed 1\n" + re.sub(r"^quit\n*\Z", "play off\n", text, flags=re.M)
        (to / script.name).write_text(text, "utf-8", newline="\n")
        about = re.match(r"(?:#after .*\n)?((?:# .*\n)+)", script.read_text("utf-8"))
        about = "The whole story, from the start to the credits." if script == STORY else " ".join(re.sub(r"^# ", "", about[1], flags=re.M).split())
        index.append({"name": script.stem, "about": about, "later": bool(before)})
    (to / "index.json").write_text(json.dumps(index, indent=1), "utf-8")
    worlds = []
    for name, body in re.findall(r"^### Screens of world \d+ \(`\w+`\): (.*)\n([^#<]*)", WORLDS.read_text("utf-8"), re.M):
        rooms = [{"id": i, "name": n.replace("\\", "")} for i, n in re.findall(r"^\| \d+ \| `(\w{4})` \| (.*?) \|", body, re.M) if i not in NOT_TO_ENTER and i[:2] not in ("00", "5f")]
        if rooms: worlds.append({"name": name, "rooms": rooms})
    (pathlib.Path(directory) / "worlds.json").write_text(json.dumps(worlds, indent=1), "utf-8")
