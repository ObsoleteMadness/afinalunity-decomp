"""name_codes.py: put the names of trek/include/codes.h (and module-local enums) in place of bare case numbers and comparisons.

RULES: (file, function or *, text of the switch expression (regex), {number: name}).  A comparison `expr == number` is renamed by
CMP: (file regex, expression regex, enum).  Only constants change, so the compiled code stays the same."""
import pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / "tools/src")]
import tidy_try as T, cxx_ast as A
from put_funcs import put_bytes

def enums(text):
    E = {}
    for m in re.finditer(r"\benum\s*(\w*)\s*\{(.*?)\}", A.blank(text), re.S):
        n = -1; d = {}
        for q in m[2].split(","):
            q = q.strip()
            if not q: continue
            a, _, v = q.partition("="); n = int(v, 0) if v.strip() else n + 1; d.setdefault(n, a.strip())
        E.setdefault(m[1], {}).update(d)
    return E
E = enums((R / "trek/include/codes.h").read_text())
for h in ("win_handler.h",): E.update(enums((R / "trek/include" / h).read_bytes().decode("latin1")))
SUBJ = {0: "TACTIC_VALUE", 24: "TACTIC_FOE", 25: "TACTIC_FRIEND", 26: "TACTIC_TARGET"}
ANG = {11: "TACTIC_HEADING", 12: "TACTIC_CLIMB", 13: "TACTIC_BANK"}
SP = r"space/(space|tactics)\.cpp"
RULES = [
 (r"bridge/bridge\.cpp", "bridge_update_hover_label|bridge_room_empty", r"hotspot->action", {**E["Screen"], **E["HotspotCode"]}),
 (r".*", ".*", r"g_hail_type|g_hail_conversation\.hail_type", E["HailType"]),
 (r"bridge/viewscr\.cpp", ".*", r"g_hail_target_id\.action", E["HailType"]),
 (r".*", ".*", r"g_difficulty", E["Difficulty"]),
 (r"engineer/ai\.cpp", "ai_set_delegate", "screen", E["Screen"]),
 (r"engineer/damage\.cpp", ".*", "cmd", E["DamageCommand"]),
 (r"engineer/.*", ".*", r"unit(_ptr)?->type", E["UnitType"]),
 (r"engineer/mech\.cpp", ".*", r"hovered->kind", {5: "ENG_ITEM_PANEL_BUTTON", 4: "ENG_ITEM_GAUGE"}),
 (r"engineer/units\.cpp", "units_control_audio", "mode", E["UnitAudioMode"]),
 (r".*", ".*", r".*ship_class|ship_type", E["ShipClass"]),
 (SP, ".*", r"\*\(int \*\)\s*(insn|action)", E["TacticKind"]),
 (SP, ".*", r"\*\(int \*\)\((insn|action) \+ 4\)", E["TacticWord"]),
 (SP, "tactics_do_flush", r"\*operand", {0x15: "TACTIC_ALL", 1: "TACTIC_BUTTON"}),
 (SP, ".*", r"(condition|action)->subject > 0.*", SUBJ),
 (SP, "tactics_(when|do)_orientation", r".*->axis", ANG), (SP, ".*", r".*->axis", E["TacticAxis"]),
 (SP, ".*", r".*->relation", E["TacticRelation"]), (SP, ".*", r"action->op", E["TacticAssign"]),
 (SP, ".*", r"(condition|action)->type", E["TacticSystemField"]), (SP, ".*", r"action->weapon", E["TacticWord"]),
 (r"space/(anim|menu)\.cpp", "anim_engage_menu_item|menu_draw_list", r"\*(entry|item)", E["TacticMenuItem"]),
 (r"astro/astro\.cpp", "astro_open", ".*which_screen", {0: "ASTRO_VIEW_SPACE", 1: "ASTRO_VIEW_SECTOR", 2: "ASTRO_VIEW_SYSTEM"}),
 (r"astro/.*", ".*", r".*(station_kind|station->kind)|hazard_kind", E["AstroObjectKind"]),
 (r"astro/astro\.cpp", ".*", "allegiance", E["Allegiance"]), (r"astro/astro\.cpp", ".*", r".*speed_mode", E["AstroSpeedMode"]),
 (r"astro/astro\.cpp", "astro_draw_system_view", r".*star_class \* 10.*", E["StarClass"]), (r"astro/astro\.cpp", "astro_draw_system_view", "cls", E["PlanetClass"]),
 (r"astro/universe\.cpp", "universe_describe_station", "status", E["StationStatus"]),
 (r"space/(texture|help)\.cpp", ".*", r"command|\(uint\)command", {k: v for k, v in E["KeyCode"].items()}),
 (r"objects/awayteam\.cpp", "awayteam_key", "key", {0x1b: "CHAR_ESC", 8: "CHAR_BACKSPACE"}),
 (r"objects/awayteam\.cpp", "awayteam_inventory_click", ".*->event", E["WinEventType"]),
 (r"bridge/transprm\.cpp", "transprm_energize_bar_mouse", r"\*control", E["WinEventType"]),
 (r"newobj/object\.cpp", "object_perform_action", "other", {0x7000: "OBJECT_MEDICAL_TRICORDER", 0x7001: "OBJECT_TRICORDER", 0x7003: "OBJECT_PHASER", 0x7004: "OBJECT_MEDICAL_KIT"}),
]
CMP = [
 (r".*", r"(?:[\w>.\[\]*-]+)?\bship_class|\bship_type", E["ShipClass"]), (r".*", r"\bg_difficulty", E["Difficulty"]),
 (r".*", r"\bHAIL_STATE|\bg_hail_type", {k: v for k, v in E["HailType"].items()}),
 (r"engineer/.*|space/.*", r"\bunits?(?:_ptr)?(?:\[[^\]]+\])?(?:->|\.)type", E["UnitType"]),
 (r"astro/astro\.cpp", r"\bkind", {k: v for k, v in E["AstroObjectKind"].items() if k != 0x40}),
 (r"astro/.*", r"[\w>.-]*\bwhich_screen", {0: "ASTRO_VIEW_SPACE", 1: "ASTRO_VIEW_SECTOR", 2: "ASTRO_VIEW_SYSTEM"}),
 (r"(newobj|objects|bridge)/.*", r"[\w>.()-]*\b(?:id|other|object_id)", {0x7000: "OBJECT_MEDICAL_TRICORDER", 0x7001: "OBJECT_TRICORDER", 0x7003: "OBJECT_PHASER", 0x7004: "OBJECT_MEDICAL_KIT"}),
]
NUM = r"(0x[0-9a-fA-F]+|\d+)"

def main():
    total = 0; left = 0; used = set()
    for p in sorted((R / "trek").rglob("*.cpp")):
        f = p.relative_to(R / "trek").as_posix(); t = p.read_bytes().decode("latin1"); b, sp = T.spans(t); ed = {}
        for n, s, e in sp:
            for m in re.finditer(r"\bswitch\s*\(", b[s:e]):
                i = s + m.end() - 1; j = A.match(b, i); ex = " ".join(b[i + 1:j].split()); k = b.index("{", j); z = A.match(b, k)
                rule = next((r for r in RULES if re.fullmatch(r[0], f) and re.fullmatch(r[1], n) and re.fullmatch(r[2], ex)), None)
                d = 0
                for q in re.finditer(r"[{}]|\bcase\s+" + NUM + r"\s*:", b[k + 1:z]):
                    if q[0] == "{": d += 1
                    elif q[0] == "}": d -= 1
                    elif d == 0:
                        v = int(q[1], 0)
                        if rule and v in rule[3]: ed[k + 1 + q.start(1), k + 1 + q.end(1)] = rule[3][v]
                        else: left += 1
            for fr, xr, en in CMP:
                if not re.fullmatch(fr, f): continue
                for q in re.finditer(r"(?:" + xr + r")\s*(?:==|!=)\s*" + NUM + r"\b(?!\s*[-+*/&|^](?![&|]))", b[s:e]):
                    g = q.lastindex
                    if int(q[g], 0) in en: ed[s + q.start(g), s + q.end(g)] = en[int(q[g], 0)]
        if not ed: continue
        out = []; q = 0
        for (i, j), nw in sorted(ed.items()): out += [t[q:i], nw]; q = j
        u = "".join(out) + t[q:]; nl = "\r\n" if "\r\n" in t else "\n"
        if '#include "codes.h"' not in u:
            m = list(re.finditer(r'^#include "[^\n]*\n', u, re.M)); i = m[0].start() if m else 0; u = u[:i] + '#include "codes.h"' + nl + u[i:]
        put_bytes(p, u.encode("latin1")); total += len(ed); used.add(f)
    print("named", total, "numbers in", len(used), "files; bare case numbers left in switches:", left)

if __name__ == "__main__": main()
