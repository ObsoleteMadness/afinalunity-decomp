"""number_review.py [--write | --list CLASS]: the review of the plain numbers left in the game code.

Finds every numeric literal of 3 or more in the executable lines of src/ (not platform/, the 3D library's C files, comments,
strings, #defines or enums), and puts each in a class that says why it is written as a number.  A rule of RULES explains
most of them from the code around the number; HAND holds the ones that were looked at one by one.  A number that nothing
explains is listed as unexplained and makes the exit code 1: name it, or add its reason.

--write writes src/NUMBERS.md, the table of the classes and every line that HAND explains.  --list prints a class."""
import re,glob,sys,collections,os
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'))
def lits(lo=3):
    out=[]
    for f in sorted(glob.glob('src/**/*.cpp',recursive=True)):
        g=f.replace('\\','/')[len('src/'):]
        if g.startswith('platform/'): continue
        s=open(f,encoding='latin1').read().replace('\r\n','\n')
        s=re.sub(r'/\*.*?\*/',lambda m:'\n'*m[0].count('\n'),s,flags=re.S); s=re.sub(r'//[^\n]*','',s)
        s=re.sub(r'"(?:\\.|[^"\\\n])*"','""',s); s=re.sub(r"'(?:\\.|[^'\\\n])*'","'c'",s)
        s=re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*',lambda m:'\n'*m[0].count('\n'),s,flags=re.M)
        s=re.sub(r'\benum\b[^;{]*\{[^}]*\}',lambda m:'\n'*m[0].count('\n'),s)
        for i,l in enumerate(s.split('\n')):
            for m in re.finditer(r'(?<![\w.])(-?)(0x[0-9a-fA-F]+|\d+)[uUlL]*(?![\w.])|(?<![\w.])(\d+\.\d*(?:e[-+]?\d+)?|\.\d+)[fF]?',l):
                t=m[2] or m[3]; v=float(t) if m[3] else int(t,0)
                if v<lo: continue
                out.append((g,i+1,t,v,l.strip(),l[:m.start()],l[m.end():]))
    return out

RULES=[
('source line',  lambda f,t,v,l,b,a: re.search(r'(?:""|\w+_FILE|\w*file\w*)\s*,\s*$',b) and re.match(r'\s*[,)]',a) and v>20 or re.search(r'\b(\w*_fatal|FATAL_ERROR|trace|mono_print|mem_alloc|loader_alloc|EXPECT_CHUNK|MEM_FREE\w*)\s*\(',b) ),
('size check',   lambda f,t,v,l,b,a: l.startswith('typedef char ')),
('file format',  lambda f,t,v,l,b,a: f in('lib/inflate.cpp',) or 'byterec[' in l),
('time',         lambda f,t,v,l,b,a: re.search(r'\bSECOND(S|_PART)\s*\(\s*$',b)),
('named macro',  lambda f,t,v,l,b,a: re.search(r'\b(VOLUME_PERCENT|ROLLED_UNDER|WARP|CLAMP_GAUGE|LETTER_IF|MOVIE_\w+|SCREEN_WITH_ARG)\s*\([^()]*$',b)),
('random range', lambda f,t,v,l,b,a: re.search(r'(random_below\s*\(|%\s*)$',b) or re.search(r'rand\w*\([^;]*$',b)),
('percent',      lambda f,t,v,l,b,a: v==100),
('array size',   lambda f,t,v,l,b,a: re.match(r'(extern |static |const |unsigned |signed |struct )*[A-Za-z_]\w*[ *]+[\w \[\]0-9x*+,]*\[?$',b.strip()) and l.endswith(';') and '=' not in l and '(' not in b),
('colour/bits',  lambda f,t,v,l,b,a: re.search(r'(<<|>>|[&|^]=?|~)\s*$',b)),
('index',        lambda f,t,v,l,b,a: b.rstrip().endswith('[') and a.lstrip().startswith(']')),
('geometry',     lambda f,t,v,l,b,a: re.search(r'(screen_\w+|draw\w*|\w*_rect\w*|place_at|\w*mark_dirty|set_position|NewwinsWindow|NewwinsButton|\w*Button|text_\w+|clip\w*|set_area|set_clip|show_answer|wrap_\w+|string_fit_width)\s*\([^;]*$',b) or re.search(r'\b(\w*\.|\w*->)*(x|y|left|top|right|bottom|width|height|\w+_[xy]|\w+_(left|top|right|bottom|width|height|margin|gap))\b[^;]*$',b) or re.search(r'^\s*[-+*/<>=]+\s*[^;]*\b(left|top|right|bottom|width|height)\b',a)),
('float factor', lambda f,t,v,l,b,a: '.' in t),
]
EXTRA_RULES=[
('percent',      lambda f,t,v,l,b,a: re.search(r'PERCENT_CHANCE(_16)?\(\s*$',b)),
('star digit',   lambda f,t,v,l,b,a: re.search(r'STAR_[OBAFGKM] \+ $',b)),
('number base',  lambda f,t,v,l,b,a: v==10 and re.search(r'itoa\(.*,\s*$',b)),
('digits',       lambda f,t,v,l,b,a: f in('astro/univrtns.cpp',) or v in(9,10) and re.search(r'(/|<=?|\*|/=) $',b)),
('colour/bits',  lambda f,t,v,l,b,a: v==255 or re.search(r'(<<|>>)=\s*$',b)),
('fraction',     lambda f,t,v,l,b,a: v<10 and (re.search(r'[*/] $',b) or re.match(r' \*',a))),
('loop',         lambda f,t,v,l,b,a: l.startswith('for (')),
('degrees',      lambda f,t,v,l,b,a: 'angle' in l and v in(90,180,270)),
('screen place', lambda f,t,v,l,b,a: re.search(r'(Window|bridge_choose_occupant)\([^;]*$',b)),
('source line',  lambda f,t,v,l,b,a: re.search(r'""\s*,\s*\(int\)$',b)),
('array count',  lambda f,t,v,l,b,a: re.search(r'(array_destroy|FloatTriple|RAW|SMOOTH)\b.*$',b)),
('string length',lambda f,t,v,l,b,a: re.search(r'str\w*cmp\([^;]*$',b)),
('named macro',  lambda f,t,v,l,b,a: re.search(r'(SET_\w+_ART|WEAPON_MOUNTS|HALF_SECONDS|WARP)\([^;]*$',b)),
('offset from a name', lambda f,t,v,l,b,a: v<=30 and re.search(r'\b[A-Z][A-Z0-9_]{3,}\)? [-+] $',b)),
]
HAND=[
 ('astro/astgrid.cpp', 'edge_index * 4 + 3]', 'the third point of each group of four outline points'),
 ('astro/astgrid.cpp', ') * 2 + 4);', 'two end points for every grid line of a face, plus its four corners'),
 ('astro/astro.cpp', 'ADD_DISPLAY_FILTER(', "the original's own `__LINE__`"),
 ('astro/astro.cpp', '(size_t)TITLE_BYTES', "the original's own `__LINE__`"),
 ('astro/astro.cpp', 'hours_per_year = 365', 'days in a year and hours in a day'),
 ('astro/astro.cpp', 'text + 5', "free room later in the text buffer: the number is written there and then appended"),
 ('astro/astro.cpp', 'text + 8', 'the same, farther on'),
 ('astro/astro.cpp', 'box->w =', 'the width of the picture of that star class or body, which the `case` names'),
 ('astro/astro.cpp', 'box->h =', 'the height of the same picture'),
 ('astro/astro.cpp', 'if (roll == 3)', 'one chance in four, of a roll of 0 to 3'),
 ('astro/astromap.cpp', 'palette, 128, 128)', 'colours of the picture itself: 128 of them, from 128'),
 ('astro/encountr.cpp', 'trigger + 0x25) = 1', 'a padding byte of the trigger that the original sets; nothing reads it'),
 ('astro/fractal.cpp', 'step = 3;', 'the slope of the ground is measured over three pixels'),
 ('astro/fractal.cpp', '((band << 3) + 4)', 'the middle colour of a band of eight'),
 ('astro/fractal.cpp', 'cloud += 0x20;', 'one of eight steps of cloud, rounded up by chance'),
 ('astro/universe.cpp', 'return 3;', 'the rarest of the four rolls, 0 to 3'),
 ('astro/universe.cpp', 'zone = seed /', 'how much of the position seed makes one zone at a star of that class'),
 ('astro/warp.cpp', '12 - whole_warp', 'part of the formula for speeds between two whole warps'),
 ('astro/warp.cpp', '(rate * minutes + 30) / 60', 'minutes to hours, rounded'),
 ('astro/warp.cpp', '(rate * seconds + 1800) / 3600', 'seconds to hours, rounded'),
 ('astro/warp.cpp', '_integer_power((int)state,10', 'a power of ten'),
 ('astro/warp.cpp', '_integer_power((int)state, 10', 'a power of ten'),
 ('bridge/holodeck.cpp', 'cpputils_delay(3', 'tenths of a second'),
 ('bridge/transprm.cpp', '!= 0xff00)', 'a slip of the original: a value that the mask never leaves (see the comment there)'),
 ('engineer/ai.cpp', 'condition = 50 -', "a ship's condition: 0 to 100, half from its damage and half from its power"),
 ('engineer/ai.cpp', '(3 - i) * SECONDS(5)', 'the ships warp out five seconds apart, the last one first'),
 ('engineer/damage.cpp', 'damage_capacity - 5', 'a shield unit within five points of being wrecked'),
 ('engineer/damage.cpp', 'roll < 25)', 'percent'),
 ('engineer/damage.cpp', 'roll < 50', 'percent'),
 ('engineer/damage.cpp', 'roll < 75)', 'percent'),
 ('engineer/damage.cpp', 'roll > 75)', 'percent'),
 ('engineer/gl.cpp', 'if (life_support_percent >', 'the computer warns when life support passes 50, 25 and 0 percent: the bands around them'),
 ('engineer/mech.cpp', 'if ((countdown_seconds <', 'the countdown is spoken at 15, 10 and 5 seconds: the bands around them'),
 ('lib/dounzip.cpp', '_hdr_sig[5]', 'the letters PK and two numbers mark each record of a ZIP file'),
 ('lib/dounzip.cpp', 'end_central_sig[5]', 'the same'),
 ('lib/sounds_opt.cpp', '(char *)sample + 0x8c', "the file name in the Mac build's sample, whose struct is not reconstructed"),
 ('lib/util.cpp', 'gauge->value = 10', 'tenths: the gauge is full'),
 ('lib/win.cpp', 'resize_handle + 0x10000', 'one column further: a place is column << 16, row'),
 ('main/adminmnu.cpp', 'other_classes : 3', 'bits'),
 ('main/sttng.cpp', 'resmgr_background_read(200', 'timer ticks for each piece of the legal screen that is read'),
 ('movement/phasanim.cpp', 'if (length >', 'pixels: a longer beam is drawn with more points'),
 ('movement/phasanim.cpp', 'sample_count =', 'points of a beam of that length'),
 ('movement/phasanim.cpp', 'g_static_init_stage = 3', "steps of the file's start-up code, for the compiler's own clean-up"),
 ('newobj/converse.cpp', 'idle = 3;', 'the idle animation that the flag SCRIPT_IDLE_IS_3 names'),
 ('newobj/diff.cpp', 'object->sprite + 0x', "the Mac build's Sprite, whose struct is not reconstructed"),
 ('newobj/diff.cpp', 'g_sprite_window + 0x14', "the Mac build's window, whose struct is not reconstructed"),
 ('space/flight.cpp', 'nacelle1 * 30 +', 'how far a ship can warp: the weights of its nacelles, engines and reactors'),
 ('space/menu.cpp', 'crt_sleep(3', 'seconds'),
 ('space/shields.cpp', 'g_palette[0].', "the dark red that the screen's background flashes when a shield is hit"),
 ('space/texture.cpp', 'track[i + 3]', "the end of the heading line: its second point's row"),
]
WHY={
 'source line':'the original\'s own `__LINE__`, passed to its allocator and error messages; the compiled code needs the exact value',
 'size check':'compile-time checks that a struct has its original size',
 'file format':'the ZIP and deflate formats, written as in Info-ZIP\'s sources',
 'time':'`SECONDS(n)` and `SECOND_PART(n)`: the macro says what the number is',
 'named macro':'the argument of a macro whose name says what the number is',
 'random range':'the range of a random number, used once',
 'percent':'a percentage, or 100 to make one',
 'array size':'the size in a declaration; the comment of the array says what it holds',
 'colour/bits':'shifts and masks: a byte, a word or a colour of 0 to 255',
 'index':'a fixed place in an array: corners of a box, parts of a matrix, letters of a word',
 'geometry':'one screen position, size or gap inside a picture that is drawn in one place',
 'screen place':'where one window opens',
 'float factor':'a factor of a formula, used once',
 'star digit':'the digit of a star class, as in F5',
 'number base':'decimal',
 'digits':'splits a number into decimal digits',
 'fraction':'a small multiple or fraction in a sum',
 'loop':'a short loop over the items named in its body',
 'degrees':'degrees',
 'array count':'how many items an array written out in the code has',
 'string length':'how many letters are compared; the text stands beside it',
 'offset from a name':'the next items after a named one',
 'by hand':'looked at one by one, see below',
}
def classify(x):
    f,n,t,v,l,b,a=x
    for p,c,w in HAND:
        if f==p and c in l: return 'by hand'
    for c,r in RULES+EXTRA_RULES:
        if r(f,t,v,l,b,a): return c
    return '?'
def main():
    G=collections.defaultdict(list)
    for x in lits(3): G[classify(x)].append(x)
    if '--list' in sys.argv:
        for x in G[sys.argv[sys.argv.index('--list')+1]]: print('%s:%d: %s   %s'%(x[0],x[1],x[2],x[4]))
        return 0
    n=sum(map(len,G.values()))
    for k,v in sorted(G.items(),key=lambda z:-len(z[1])): print('%5d %s'%(len(v),k))
    print(n,'numbers')
    if '--write' in sys.argv:
        o=['# The numbers that are left','',"Written by `tools/src/number_review.py --write`. It finds every number of 3 or more in the game code's executable lines",'and gives the reason why it is not a name. `--list CLASS` prints a class line by line. The classes come from rules that read',"the code around a number, so a single number may sit in a neighbour's class; the last table was read by hand.",'','No `case` label is a plain number.','','| Class | Numbers | Why it stays |','|---|---:|---|']
        for k,v in sorted(G.items(),key=lambda z:-len(z[1])): o.append('| %s | %d | %s |'%(k,len(v),WHY.get(k,'**not explained**')))
        o+=['| **total** | **%d** | |'%n,'','## Looked at one by one','','| File | Code | What the number is |','|---|---|---|']
        for p,c,w in HAND: o.append('| %s | `%s` | %s |'%(p,c.replace('|','\\|'),w))
        o+=['','## Lines','','Every number by file and class.','','| File | '+' | '.join(sorted(G))+' |','|---|'+'---:|'*len(G)]
        C=collections.Counter((x[0],k) for k,v in G.items() for x in v)
        for f in sorted({a for a,_ in C}): o.append('| '+f+' | '+' | '.join(str(C[f,k] or '') for k in sorted(G))+' |')
        open('src/NUMBERS.md','w',encoding='utf-8',newline='\n').write('\n'.join(o)+'\n')
    for x in G['?']: print('? %s:%d: %s   %s'%(x[0],x[1],x[2],x[4][:120]))
    bad=[p+': '+c for p,c,w in HAND if not any(x[0]==p and c in x[4] for x in G['by hand'])]
    for b in bad: print('HAND entry matches nothing:',b)
    return 1 if G['?'] or bad else 0
if __name__=='__main__': sys.exit(main())
