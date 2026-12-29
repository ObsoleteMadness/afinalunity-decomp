"""Lets the game play its whole story by itself (docs/playthrough.md), any number of times, on every platform that this computer can run.

    python tools/playthrough.py --targets win64,dos-modern --runs 10 --jobs 4
    python tools/playthrough.py --targets win64 --branches               the other endings and side stories (tools/playthrough/branches)
    python tools/playthrough.py --targets dos-modern --script F.txt      another script
    python tools/playthrough.py --targets win64 --script opening-warbird --record      also records what is played, and plays the recording

Build first (docs/building.md).  Targets:
  win64, win32   tools/build_trek_sdl.py --release [--bits 32]
  linux64        the same in Linux; on Windows in WSL (--build-linux builds it there, in ~/trek_build/playthrough)
  gdi32          tools/build_trek_win.py win32
  dos-modern     tools/build_trek_dos.py, in DOSBox-X ($DOSBOX) without a window and with its turbo mode
  web            tools/build_trek_wasm.py, in Chrome or Edge ($BROWSER) without a window
  scummvm        tools/build_scummvm.py

A run has passed when the program ends by itself with exit code 0 after the script's last line and, for the story, the credits.  Each run starts
with an empty directory for saved games: build/playthrough/<target>/<number>, where log.txt and play.txt, the script that was played, stay.
build/playthrough/results.tsv has a line for each run.  The number is also the seed of the run's random numbers.  That is not enough in DOSBox:
the game sets its random numbers anew from fixed values and from its clock, which DOSBox keeps exactly, so the number also makes its PC a little faster.

--record writes recording.txt beside the log, and plays it once more in <number>-recording.  The web version keeps its recording in the browser: not there.

A script that begins with `#after SECTION: COMMAND` continues the story: story.txt up to this command of that section is played before it."""
import argparse, concurrent.futures as cf, copy, functools, hashlib, http.server, os, pathlib, platform, re, shutil, subprocess, sys, threading, time

R = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / "tools"))
import build_scummvm, build_trek_dos as dos, build_trek_sdl as sdl, build_trek_wasm as wasm
OUT = R / "build/playthrough"
STORY = R / "tools/playthrough/story.txt"
BRANCHES = R / "tools/playthrough/branches"
FINISHED = "---- the story is finished"          # the story's last words
BRANCH_FINISHED = "---- the branch is finished"
RECORDING = "recording.txt"
WINDOWS = os.name == "nt"
HIDDEN = {"SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy", "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}
OPTIONS = """; Star Trek: The Next Generation, IBM Version.
Audio=SB16
Port=0x220
IRQ=0x7
DMA=0x5
Video=HI16
Sound=ON
Music=ON
Voices=ON
Movies=ON
Advice=0x0
VolMusic=0x7fff
VolSound=0x7fff
Dialogs=ON
Scale=ON
DPixel=ON
Path=C:\\
CD=D:\\
UniVESA=OFF
"""
# At 60000 cycles a millisecond the PC is about a Pentium; with more, DOSBox's turbo mode gets slower, not faster.
DOSBOX = """[sdl]
output=surface
[dosbox]
machine=svga_s3
memsize=32
[cpu]
core=dynamic
cputype=pentium
cycles=fixed {cycles}
turbo=true
[mixer]
nosound=true
[sblaster]
sbtype=sb16
irq=7
dma=1
hdma=5
[autoexec]
mount c "{work}"
mount d "{game}" -t cdrom
set DOS4G=QUIET
c:
call PLAY.BAT
"""
PLAY_BAT = """TREK --script STORY.TXT --log LOG.TXT{record} > OUT.TXT
if errorlevel 3 goto failed
if errorlevel 1 goto error
echo 0 > RESULT.TXT
goto end
:failed
echo 3 > RESULT.TXT
goto end
:error
echo 1 > RESULT.TXT
:end
exit
"""


def compose(script, number):
    """The commands of a run: the story before a branch, the branch, and the run's own random numbers."""
    text = pathlib.Path(script).read_text("utf-8")
    after = re.match(r"#after (.*): (.*)\n", text)
    if after:
        story = STORY.read_text("utf-8")
        section = story.find("\n# ---- " + after[1])
        place = story.find("\n" + after[2] + "\n", section)
        if section < 0 or place < 0: sys.exit(f"{script}: story.txt has no {after[1]}: {after[2]}")
        text = story[:place + len(after[2]) + 2] + text
    text = re.sub(r"^seed 1$", f"seed {number}", text, flags=re.M)
    return re.sub(r"^quit\n*\Z", f"echo {BRANCH_FINISHED}\nquit\n", text, flags=re.M)


def linux_path(p):
    p = pathlib.Path(p).resolve()
    return f"/mnt/{p.drive[0].lower()}{p.as_posix()[2:]}" if WINDOWS else str(p)


def finish(command, seconds, output, **options):
    """Runs a program with its output in a file -> its exit code, or None when it had to be stopped."""
    with open(output, "wb") as to:
        process = subprocess.Popen([str(c) for c in command], stdout=to, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, **options)
        try: return process.wait(seconds)
        except subprocess.TimeoutExpired:
            if WINDOWS: subprocess.run(["taskkill", "/T", "/F", "/PID", str(process.pid)], capture_output=True)
            else: process.kill()
            process.wait()
            return None


def recording(a, work): return ["--record", work / RECORDING] if a.record else []


def play_sdl(bits, a, work):
    env = dict(os.environ, **HIDDEN)
    if WINDOWS: env["PATH"] = str(sdl.MINGW[bits][0]) + os.pathsep + env["PATH"]
    program = sdl.OUT / f"{platform.system().lower()}{bits}-release" / ("trek.exe" if WINDOWS else "trek")
    return finish([program, a.game, "--speed", a.speed, "--script", a.script, *recording(a, work), "--save", work], a.seconds, work / "log.txt", env=env)


LINUX_BUILD = """set -e
B=~/trek_build/playthrough
SDL=; for d in ~/trek_build/*/_deps/sdl3-src; do [ -d $d ] && SDL=-DFETCHCONTENT_SOURCE_DIR_SDL3=$d; done
cmake -S "$1/src" -B $B $SDL -DCMAKE_BUILD_TYPE=RelWithDebInfo -DTREK_VERSION="$2" -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DTREK_STATIC_SDL=ON > /dev/null
cmake --build $B -j6 --target trek
[ -f ~/trek_build/cd/STTNG.ZIP ] || [ -f ~/trek_build/cd/sttng.zip ] || { mkdir -p ~/trek_build/cd; cp -r "$3"/. ~/trek_build/cd; }
"""
LINUX_PLAY = """W=~/trek_build/playthrough_saves/$1; rm -rf $W; mkdir -p $W
export SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy
timeout $4 ~/trek_build/playthrough/trek ~/trek_build/cd --speed $2 --script "$3" ${5:+--record "$5"} --save $W
"""


def bash(text, *args): return [*(["wsl", "-e"] if WINDOWS else []), "bash", "-c", text.replace("\r", ""), "bash", *map(str, args)]


def play_linux(a, work):
    return finish(bash(LINUX_PLAY, work.name, a.speed, linux_path(a.script), a.seconds, linux_path(work / RECORDING) if a.record else ""), a.seconds + 30, work / "log.txt")


def play_gdi(a, work):
    game = os.path.relpath(a.game, work)              # its command line has no quotes, and the game's paths are short
    shutil.copy(a.script, work / "story.txt")
    code = finish([R / "build/win/trekwin.exe", game, "--speed", a.speed, "--script", "story.txt", *(["--record", RECORDING] if a.record else [])], a.seconds, work / "out.txt", cwd=work)
    if (work / "script.log").is_file(): shutil.move(work / "script.log", work / "log.txt")
    return code


def play_dos(a, work):
    (work / "SAVEGAME").mkdir()
    for file in (pathlib.Path(a.game) / "STTNGINS").iterdir():         # what the installer copies, but the original program
        if file.is_file() and file.suffix.lower() not in (".ovl", ".exe"): shutil.copy(file, work)
    shutil.copy(R / "build/dos_modern/trek.exe", work / "TREK.EXE")
    shutil.copy(R / "vendor/WATCOM10/bin/dos4gw.exe", work / "DOS4GW.EXE")
    for name, text in (("STORY.TXT", pathlib.Path(a.script).read_text("latin1")), ("STTNG.INI", OPTIONS), ("PLAY.BAT", PLAY_BAT.format(record=" --record RECORD.TXT" if a.record else ""))):
        (work / name).write_bytes(text.replace("\n", "\r\n").encode("latin1"))
    (work / "dosbox.conf").write_text(DOSBOX.format(work=work, game=pathlib.Path(a.game).resolve(), cycles=a.cycles + 250 * a.number), "utf-8")
    finish([a.dosbox, "-conf", work / "dosbox.conf", "-fastlaunch", "-nogui", "-nomenu", "-exit"], a.seconds, work / "dosbox.log",
           cwd=work, env=dict(os.environ, **HIDDEN, LOCALAPPDATA=str(work)))
    if (work / "RECORD.TXT").is_file(): shutil.move(work / "RECORD.TXT", work / RECORDING)
    result = work / "RESULT.TXT"
    return int(result.read_text()) if result.is_file() else None


def browser():
    names = [os.environ.get("BROWSER"), "chrome", "google-chrome", "chromium", "msedge", "C:/Program Files/Google/Chrome/Application/chrome.exe",
             "C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"]
    return next((shutil.which(n) for n in names if n and shutil.which(n)), None) or sys.exit("no browser: set BROWSER to Chrome or Edge")


ENDED = re.compile(r"The program has ended with exit code (-?\d+)")


def serve(a):
    """The game's page for this computer -> its port."""
    class Handler(wasm.Handler):
        def translate_path(self, path):
            run = re.match(r"/scripts/([\w-]+)/play.txt$", path.split("?")[0])
            return str(OUT / "web" / run[1] / "play.txt") if run else super().translate_path(path)
    wasm.Handler.game = pathlib.Path(a.game)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Handler, directory=str(wasm.OUT / "site")))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server.server_address[1]


def play_web(a, work):
    """The page writes to the console, which the browser puts in its log.  The browser is stopped when the program has ended."""
    profile, log = work / "browser", work / "console.txt"
    address = f"http://localhost:{a.port}/?game=/game&script=/scripts/{work.name}/play.txt&speed={a.speed}&start"
    with open(log, "wb") as to:
        process = subprocess.Popen([browser(), "--headless=new", "--enable-logging=stderr", f"--user-data-dir={profile}", "--no-first-run", "--disable-gpu",
                                    "--mute-audio", "--autoplay-policy=no-user-gesture-required", "--disable-background-timer-throttling",
                                    "--disable-renderer-backgrounding", "--disable-extensions", address], stdout=to, stderr=subprocess.STDOUT)
    end, code = time.time() + a.seconds, None
    while time.time() < end and process.poll() is None:
        time.sleep(2)
        found = ENDED.search(log.read_text("utf-8", "replace"))
        if found: code = int(found[1]); break
    if WINDOWS: subprocess.run(["taskkill", "/T", "/F", "/PID", str(process.pid)], capture_output=True)
    else: process.kill()
    process.wait()
    lines = re.findall(r'CONSOLE[:(]\d+\)?\] "(.*?)", source: ', log.read_text("utf-8", "replace"), re.S)
    (work / "log.txt").write_text("\n".join(lines) + "\n", "utf-8")
    time.sleep(1)
    shutil.rmtree(profile, ignore_errors=True)        # with the browser's copy of the game: 700 MB
    return code


def play_scummvm(a, work):
    work = work.resolve()
    command = build_scummvm.command(build_scummvm.OUT / "out" / ("scummvm.exe" if WINDOWS else "scummvm"), a.game, work, a.speed, a.script, work / RECORDING if a.record else None)
    if WINDOWS:                                       # its graphics need OpenGL, which SDL's dummy screen has not: a real window, but hidden
        hide = subprocess.STARTUPINFO(dwFlags=subprocess.STARTF_USESHOWWINDOW, wShowWindow=subprocess.SW_HIDE)
        return finish(command, a.seconds, work / "log.txt", cwd=work, startupinfo=hide, env=dict(os.environ, SDL_AUDIODRIVER="dummy"))
    return finish(command, a.seconds, work / "log.txt", cwd=work, env=dict(os.environ, SDL_AUDIODRIVER="dummy"))


TARGETS = {"win64": functools.partial(play_sdl, 64), "win32": functools.partial(play_sdl, 32), "linux64": play_linux, "gdi32": play_gdi, "dos-modern": play_dos,
           "web": play_web, "scummvm": play_scummvm}


def play(target, script, number, a, recorded=False):
    """One run -> its line of the results.  With a recording also the line of the run that plays it."""
    a, story = copy.copy(a), script == STORY
    name = script.parent.name + "-recording" if recorded else "story" if story else script.stem
    work = OUT / target / (name if recorded else str(number) if story else f"{name}-{number}")
    a.record = a.record and not recorded and target != "web"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    a.script, a.number = work / "play.txt", number
    a.script.write_text(compose(script, number), "utf-8", newline="\n")
    began = time.time()
    code = TARGETS[target](a, work)
    log = work / ("LOG.TXT" if target == "dos-modern" else "log.txt")
    text = log.read_text("latin1") if log.is_file() else ""
    first = re.search(r"A Final Unity (\S+) plays", text)
    passed = code == 0 and first is not None and (FINISHED if story else BRANCH_FINISHED) in text
    row = [target, name, number, "passed" if passed else "FAILED", "stopped" if code is None else code, round(time.time() - began), first[1] if first else "?",
           len(re.findall(r"^-- .*again from slot", text, re.M)), len(text.splitlines()), hashlib.sha1(text.encode("latin1")).hexdigest()[:10]]
    print(*row, sep="\t", flush=True)
    if not passed: print("\n".join("    " + line for line in text.splitlines()[-6:]), flush=True)
    return [row, *(play(target, work / RECORDING, number, a, True) if a.record and passed else [])]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--targets", default="dos-modern")
    p.add_argument("--runs", type=int, default=1)
    p.add_argument("--first", type=int, default=1, help="the number of the first run")
    p.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 4) // 4), help="how many games at once")
    p.add_argument("--speed", type=int, default=100, help="not for dos-modern")
    p.add_argument("--cycles", type=int, default=60000, help="instructions in a millisecond, dos-modern only; each run gets 250 more than the one before it")
    p.add_argument("--seconds", type=int, default=3600, help="stop a run after this time")
    p.add_argument("--script", nargs="+", type=pathlib.Path, default=[STORY], help="files, or names of tools/playthrough/branches")
    p.add_argument("--branches", action="store_true", help="play every script of tools/playthrough/branches")
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"))
    p.add_argument("--dosbox")
    p.add_argument("--build-linux", action="store_true")
    p.add_argument("--record", action="store_true", help="also record each run, and play the recording")
    a = p.parse_args()
    targets = a.targets.split(",")
    unknown = [t for t in targets if t not in TARGETS]
    if unknown: p.error(f"no target {unknown[0]}")
    scripts = sorted(BRANCHES.glob("*.txt")) if a.branches else [(f if f.is_file() else BRANCHES / f"{f}.txt").resolve() for f in a.script]
    for script in scripts: compose(script, 1)
    if a.build_linux:
        from version import version
        subprocess.run(bash(LINUX_BUILD, linux_path(R), version(), linux_path(a.game)), check=True)
    if "dos-modern" in targets: a.dosbox = dos.find_dosbox(a.dosbox)
    if "web" in targets: a.port = serve(a)
    OUT.mkdir(parents=True, exist_ok=True)
    print("target", "script", "run", "result", "code", "seconds", "version", "replays", "lines", "log", sep="\t")
    with cf.ThreadPoolExecutor(a.jobs) as pool:
        rows = sum(pool.map(lambda job: play(*job, a), [(t, s, n) for n in range(a.first, a.first + a.runs) for s in scripts for t in targets]), [])
    with open(OUT / "results.tsv", "a", encoding="utf-8") as file:
        for row in rows: file.write("\t".join(map(str, row)) + "\n")
    for t in targets:
        mine = [r for r in rows if r[0] == t]
        print(f"{t}: {sum(r[3] == 'passed' for r in mine)} of {len(mine)} passed, {len({r[-1] for r in mine})} different logs")
    return any(r[3] != "passed" for r in rows)


if __name__ == "__main__": sys.exit(main())
