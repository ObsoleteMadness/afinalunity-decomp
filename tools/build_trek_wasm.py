"""Build the game for a web browser (WebAssembly, with Emscripten and SDL 3) and serve it to this computer.

    python tools/build_trek_wasm.py                    build (build/wasm) and serve it: http://localhost:8360/
    python tools/build_trek_wasm.py --build-only
    python tools/build_trek_wasm.py --serve            serve the last build
    python tools/build_trek_wasm.py --debug            with checks and function names

Emscripten comes from $EMSDK, else build/emsdk (git clone https://github.com/emscripten-core/emsdk build/emsdk; there: python emsdk.py
install latest).  The game's files are not part of the build: the page asks for the player's copy.  The server also offers $TREK_GAME, else
original/stunity/cd, to this computer only: http://localhost:8360/?game=/game copies it without questions.
The game uses threads, for which a web server has to send the two headers in HEADERS; where it does not, isolate.js adds them in the browser.
build/wasm/site is the whole site: .github/workflows/build.yml publishes it on GitHub Pages."""
import argparse, functools, http.server, json, os, pathlib, re, shutil, subprocess, sys
from version import version

R = pathlib.Path(__file__).resolve().parents[1]
OUT = R / "build/wasm"
PAGES = [R / "src/platform/web" / name for name in ("index.html", "isolate.js")]
FILES = ("index.html", "trek.js", "trek.wasm")
HEADERS = {"Cross-Origin-Opener-Policy": "same-origin", "Cross-Origin-Embedder-Policy": "require-corp", "Cache-Control": "no-cache"}
GAME_FILES = re.compile(r"(sttng\.(zip|dir)|.*\.fvf|.*\.spr|.*\.iso)$", re.I)


def tool(name):
    for n in (name, name + ".exe"):
        if (pathlib.Path(sys.executable).parent / n).is_file(): return str(pathlib.Path(sys.executable).parent / n)
    return shutil.which(name)


def build(debug):
    sdk = pathlib.Path(os.environ.get("EMSDK") or R / "build/emsdk")
    emscripten = sdk / "upstream/emscripten"
    if not (emscripten / "emcc.py").is_file(): sys.exit(f"Emscripten is missing: {emscripten} (see the help of this script)")
    env = dict(os.environ, EM_CONFIG=str(OUT / "emscripten.py"), EM_CACHE=str(OUT / "cache"))
    node = next(iter(sorted((sdk / "node").glob("*/bin/node*"))), None)
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "emscripten.py").write_text(f"LLVM_ROOT = {str(sdk / 'upstream/bin')!r}\nBINARYEN_ROOT = {str(sdk / 'upstream')!r}\nNODE_JS = {str(node or 'node')!r}\n")
    ninja = tool("ninja") or sys.exit("Ninja is missing: pip install cmake ninja")
    where = OUT / ("debug" if debug else "release")
    subprocess.run([tool("cmake"), "-S", str(R / "src"), "-B", str(where), "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={ninja}",
                    f"-DCMAKE_TOOLCHAIN_FILE={(emscripten / 'cmake/Modules/Platform/Emscripten.cmake').as_posix()}", "-DTREK_STATIC_SDL=ON", f"-DTREK_VERSION={version()}",
                    f"-DPython_EXECUTABLE={sys.executable}", f"-DCMAKE_BUILD_TYPE={'Debug' if debug else 'Release'}"], check=True, env=env, stdout=subprocess.DEVNULL)
    jobs = os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or str(max(2, (os.cpu_count() or 4) - 4))
    subprocess.run([tool("cmake"), "--build", str(where), "--parallel", jobs, "--target", "trek"], check=True, env=env)
    site = OUT / "site"
    site.mkdir(exist_ok=True)
    for page in PAGES: shutil.copy(page, site)
    for name in FILES[1:]: shutil.copy(where / name, site)
    print("built", (site / FILES[0]).relative_to(R).as_posix())


class Handler(http.server.SimpleHTTPRequestHandler):
    """The site, /game/ for the player's copy of the game and /scripts/ for tools/playthrough."""
    game = None

    def end_headers(self):
        for name, value in HEADERS.items(): self.send_header(name, value)
        super().end_headers()

    def translate_path(self, path):
        name = path.split("?")[0].rsplit("/", 1)[-1]
        if path.startswith("/game/"):
            return str(next((p for p in self.game.iterdir() if p.name == name and GAME_FILES.match(name)), self.game / "none"))
        if path.startswith("/scripts/") and re.fullmatch(r"[\w-]+\.txt", name): return str(R / "tools/playthrough" / name)
        return super().translate_path(path)

    def do_GET(self):
        if self.path == "/game/index.json":
            data = json.dumps([{"name": p.name, "size": p.stat().st_size} for p in sorted(self.game.iterdir()) if GAME_FILES.match(p.name)]).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)
        else:
            super().do_GET()

    def log_message(self, *_): pass


def serve(port, game):
    Handler.game = pathlib.Path(game)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), functools.partial(Handler, directory=str(OUT / "site")))
    print(f"http://localhost:{port}/            (with this computer's copy of the game: http://localhost:{port}/?game=/game)", flush=True)
    server.serve_forever()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--build-only", action="store_true")
    p.add_argument("--serve", action="store_true")
    p.add_argument("--debug", action="store_true")
    p.add_argument("--port", type=int, default=8360)
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"))
    a = p.parse_args()
    if not a.serve: build(a.debug)
    if not a.build_only: serve(a.port, a.game)


if __name__ == "__main__":
    main()
