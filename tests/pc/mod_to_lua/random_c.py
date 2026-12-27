#!/usr/bin/env python3
"""Random C for tools/pc/mod_to_lua.py: whole mods of functions that do what C allows, run natively and converted (run.c), over many numbers.

  random_c.py FIRST COUNT [--bits 64|32|both] [--jobs N] [--keep DIR]

The folder it works in (--keep, else a temporary one: TMPDIR says where, a memory disk for a long run) keeps only the programs that differ.
Every program is made from its number. A function with a place that the tool leaves to do is left out, and what for is counted: right or a
todo, and anything else is a mistake of the tool's, printed with the program's folder. Nothing in here is undefined in C but the overflow of
signed numbers, which both sides wrap, and what clang works out first where C leaves the order open is what the script has to do as well."""
import argparse, collections, concurrent.futures, os, random, re, shutil, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools", "pc"))
import mod_to_lua
import test_mod_to_lua as test

INTS = {"s8": (8, True), "u8": (8, False), "s16": (16, True), "u16": (16, False), "s32": (32, True), "u32": (32, False), "s64": (64, True), "u64": (64, False),
        "bool": (1, False), "char": (8, True), "int": (32, True), "unsigned": (32, False)}
COMMON = ["s8", "u8", "s16", "u16", "s32", "s32", "s32", "u32", "u32", "s64", "bool", "char"]
# Names that the tool, or Lua, might have wanted for its own.
NAMES = ("value1 value2 old1 so1 at1 text1 case1 p1 n1 i5 of1 first2 ptr add place start fenced array bytes str move fill hook game table string end next type "
         "local then repeat until nil self math deck size count new_S0 copy_S0 load_S1 store_S0 frame reset init stop overlay done1 continue_ whole s8_ kept last begin").split()


# What mods are made of beside numbers: functions in tables and structures, places that a function gives, a log of the mod's own, texts in arrays.
# COUNT stands for the program's counter, which these change and others read.
APPARATUS = r"""
#include <stdarg.h>
typedef s32 (*Op)(s32, s32);
static s32 op_add(s32 x, s32 y) { COUNT += x & 15; return x + y; }
static s32 op_mix(s32 x, s32 y) { COUNT = COUNT * 3 + y; return x ^ y; }
static s32 op_min(s32 x, s32 y) { return x < y ? x : y; }
static void act_up(s32 x) { COUNT += x; }
static void act_down(s32 x) { COUNT--; gTest_wFlags ^= (u16)x; }
static const Op ops[3] = {op_add, op_mix, op_min};
static void (*const acts[2][2])(s32) = {{act_up, act_down}, {act_down}};
struct Kind { const char *word; Op op; void (*act)(s32); s32 uses; struct { s16 x; u8 y; } spot; };
static struct Kind kinds[3] = {{"one", op_mix, act_up, 1}, {.word = "two", .act = act_down}, {NULL, op_add, NULL, 3, {4, 5}}};
static s32 moves;
static struct Kind *kind(void) { return &kinds[++moves % 3]; }
static struct Kind *kind_at(s32 n) { COUNT += 2; return &kinds[(n & 0xFFFF) % 3]; }
static s32 *number_at(s32 n) { COUNT++; return &gTest_adwNumbers[n & 7]; }
static void dbg(const char *format, ...)
{
    char text[96];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    va_end(arguments);
    hh->log(hh, "%s", text);
}
static s32 split(char *from, char **argv, s32 most)
{
    s32 argc = 0;
    while (*from && argc < most) {
        while (*from == ' ') *from++ = 0;
        if (*from) argv[argc++] = from;
        while (*from && *from != ' ') from++;
    }
    return argc;
}
static void set_word(const char **words, s32 at, const char *word) { words[at] = word; }
static const char *word_of(const char *const *words, s32 at) { return words[at]; }
static s32 longest(const char *const *words, s32 count)
{
    s32 most = 0;
    while (count--) if ((s32)strlen(words[count]) > most) most = strlen(words[count]);
    return most;
}
"""


# What people do beside that, each of which was wrong once: a structure of the game's that is copied, pointers to what a save state keeps, a limit
# that a call changes by a whole structure, bytes of a text, and names for structures that another file, or another function, has as well.
HABITS = r"""
#include <ctype.h>
struct Same { u8 x; s32 y; };
static struct Same same_here = {7, -7};
s32 same_there(s32 x, s32 y);
static s32 weigh(TestRecord r) { return r.a / 2 + r.d % 7 + r.c / 3 + (s32)r.middle; }
static TestRecord fetch(s32 n) { TestRecord r = gTest_aRecords[n & 3]; r.b += 9; return r; }
struct Spot { s16 x; u8 y; s8 z[2]; };
static struct { s32 n; s16 row[4]; struct Spot spots[3]; u8 small; } saved = {5, {1, -2, 3}, {{4, 5}, {-6, 7}}, 250};
static s32 *saved_n = &saved.n;
static s16 *saved_row = saved.row;
static struct Spot *saved_spot = &saved.spots[1];
static struct { const char *word; u8 *at; } saved_lines[] = {{"small", &saved.small}, {"y", &saved.spots[2].y}};
struct Level { s32 n; s16 step; };
struct Stage { struct Level level; u8 at; };
static struct Level levels[4] = {{3, 1}, {6, -2}, {0, 5}, {5, 3}};
static struct Stage stage = {{4, 1}, 0};
static void set_level(struct Level *l, s32 k) { *l = levels[k & 3]; }
static void copy_level(struct Level *l, s32 k) { memcpy(l, &levels[k & 3], sizeof *l); }
static void next_stage(struct Stage *s, s32 k) { struct Stage new_one = {{k & 7, (s16)k}, 1}; *s = new_one; }
static u32 hash(const char *text) { const u8 *p = (const u8 *)text; u32 h = 5381; while (*p) h = h * 33 ^ *p++; return h; }
static s32 total(const s16 *v, s32 n) { s32 sum = 0; while (n--) sum += v[n] * 1000 / 7; return sum; }
"""
# The other file, whose names are its own.
OTHER = r"""#include "pieces.h"
struct Same { s16 x; %s y; u8 z[3]; };
typedef struct { %s cost; s32 n; } Item;
enum Mode { LOW = -9, TOP = 2 };
static struct Same same_here[2] = {{-300, 40}, {5}};
static Item item;
static s32 moves = 3;
s32 same_there(s32 x, s32 y)
{
    struct Same *one = &same_here[x & 1];
    enum Mode mode = y & 1 ? LOW : TOP;
    one->x += (s16)y, one->y -= (%s)x, one->z[y & 1]--;
    item.cost += (%s)y, item.n ^= x, moves++;
    return one->x / 3 + (s32)one->y + one->z[1] + (s32)item.cost / 5 + mode + moves;
}
"""


class Program:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.used, self.lines, self.structs, self.globals, self.helpers = set(), [], [], [], []
        self.functions, self.makers = [], []

    def pick(self, *some):
        return self.r.choice(some[0] if len(some) == 1 and not isinstance(some[0], str) else some)

    def chance(self, n):
        return self.r.random() < n

    def name(self, stem):
        if self.chance(.3):
            free = [one for one in NAMES if one not in self.used]
            if free:
                name = self.pick(free)
                self.used.add(name)
                return name
        n = 0
        while f"{stem}{n}" in self.used:
            n += 1
        self.used.add(f"{stem}{n}")
        return f"{stem}{n}"

    # --- types and what is declared at the top

    def structure(self):
        name = f"S{len(self.structs)}"
        self.used.add(name)
        fields = []
        for i in range(self.r.randrange(2, 6)):
            k, f = self.r.random(), f"f{i}" if self.chance(.8) else self.pick("end", "of", "at", "size", "next") + str(i) * self.chance(.5)
            if f in [one[0] for one in fields]:
                f = f"f{i}"
            if k < .4:
                fields.append((f, self.pick(COMMON), None, None))
            elif k < .6:
                t = self.pick("u8", "s32", "u32", "u16", "s16", "bool")
                fields.append((f, t, None, 1 if t == "bool" else self.r.randrange(1, INTS[t][0])))
            elif k < .72:
                fields.append((f, self.pick(COMMON), (self.r.randrange(2, 5),), None))
            elif k < .78:
                fields.append((f, self.pick("s32", "u8", "s16"), (2, 3), None))
            elif k < .84 and self.structs:
                fields.append((f, self.pick(self.structs)["name"], None, None))
            elif k < .88 and self.structs:
                fields.append((f, self.pick(self.structs)["name"], (2,), None))
            elif k < .94:
                fields.append((f, "float", None, None))
            else:
                fields.append((f, "s32", None, None))
        one = {"name": name, "fields": fields}
        self.structs.append(one)
        body = " ".join(f"{t} {f}{''.join(f'[{d}]' for d in dims or ())}{f' : {bits}' if bits else ''};" for f, t, dims, bits in fields)
        if self.chance(.15):
            body = body.replace(";", f"; u8 : {self.r.randrange(1, 4)};", 1)
        self.lines.append(f"typedef struct {{ {body} }} {name};" if self.chance(.7) else f"typedef struct {name} {{ {body} }} {name};")

    def struct_named(self, name):
        return next((one for one in self.structs if one["name"] == name), None)

    def literal(self, t="s32"):
        if t == "float":
            return self.pick("0.5f", "1.25f", "-3.0f", "100.0f", "0.1f")
        if t == "bool":
            return self.pick("true", "false", "1", "0")
        if t == "char" and self.chance(.6):
            return self.pick("'a'", "'\\0'", "'\\xff'", "' '", "'Z'", "'\\n'")
        return self.pick("0", "1", "2", "3", "7", "-1", "-5", "10", "100", "127", "128", "255", "256", "0x80", "1000", "32767", "-32768", "65536", "0x7FFFFFFF",
                         "(-0x7FFFFFFF - 1)", "5u", "0xFFFFFFFFu", "40000u", "'A'", "MIN2", "TOP", "SIX", "-3ll")

    def initializer(self, t, dims=None, full=False):
        """Of constants, with holes and designators."""
        if dims:
            n, rest = dims[0], dims[1:]
            if not rest and t == "char" and n > 2 and self.chance(.4):
                return self.pick('"a"', '"xy"', '"\\xe9"')[: n + 4]
            parts, at = [], 0
            while at < n and (self.chance(.8) or not parts):
                if self.chance(.35):
                    at = self.r.randrange(at, n)
                    parts.append(f"[{at}] = " + self.initializer(t, rest))
                else:
                    parts.append(self.initializer(t, rest))
                at += 1
            return "{" + ", ".join(parts) + "}"
        s = self.struct_named(t)
        if not s:
            return self.literal(t)
        if self.chance(.5):
            some = [one for one in s["fields"] if self.chance(.6)] or s["fields"][:1]
            return "{" + ", ".join(f".{f} = " + self.initializer(ft, fd) for f, ft, fd, _ in some) + "}"
        some = s["fields"][: self.r.randrange(1, len(s["fields"]) + 1)]
        return "{" + ", ".join(self.initializer(ft, fd) for f, ft, fd, _ in some) + "}"

    def top(self):
        r = self.r
        self.lines += ["#include \"pieces.h\"", "#include \"pc/mods/modapi.h\"", "#include <stdbool.h>", "#include <stdio.h>", "#include <stdlib.h>", "#include <string.h>",
                       "enum { MIN2 = -2, SIX = 6 };", "enum Mode { LOW = -1, MID, TOP = 9 };", "#define MAX(a, b) ((a) > (b) ? (a) : (b))",
                       "static const MemoriesModHost *hh;"]
        self.used |= {"hh", "Mode", "a", "b"}
        for _ in range(r.randrange(1, 4)):
            self.structure()
        for _ in range(r.randrange(8, 14)):
            t = self.pick(COMMON + [one["name"] for one in self.structs] * 2 + ["float", "enum Mode"])
            dims = self.pick([None, None, (4,), (8,), (3, 4), (2, 3)]) if t not in ("enum Mode",) else None
            const = self.chance(.2)
            g = self.name("g")
            init = f" = {self.initializer(t, dims)}" if self.chance(.6) or const else ""
            self.lines.append(f"static {'const ' if const else ''}{t} {g}{''.join(f'[{d}]' for d in dims or ())}{init};")
            self.globals.append((g, t, dims, const))
        counter = self.name("g")
        self.lines += [f"static s32 {counter} = 3;", f"#define BUMP ({counter} += 7)", f"#define SAFE(x) ((x) & 1023)"]
        self.counter = counter
        self.globals.append((counter, "s32", None, False))
        for name, t in (("gTest_wFlags", "u16"), ("gTest_bSigned", "s8")):
            self.globals.append((name, t, None, False))
        self.globals.append(("gTest_adwNumbers", "s32", (8,), False))
        self.lines += APPARATUS.replace("COUNT", counter).strip().split("\n")
        self.used |= set(re.findall(r"\w+", APPARATUS)) - {"COUNT"}
        self.lines += HABITS.strip().split("\n")
        self.used |= set(re.findall(r"\w+", HABITS))
        kind = self.pick("u8", "s8", "s16", "u16", "s64", "u32"), self.pick("s8", "u8", "u16")
        self.other = OTHER % (kind[0], kind[1], kind[0], kind[1])

    # --- expressions. `scope`: [(name, type, dims, const)]; `avoid`: what may not be read or written now

    def places(self, scope, write=False, depth=2):
        """Every kind of lvalue of a whole number that is there: (text, type, the variable it is of)."""
        out = []
        for name, t, dims, const in scope:
            if write and const:
                continue
            out += self.inside(name, t, dims, name, depth)
        return out

    def inside(self, text, t, dims, root, depth):
        if t.endswith("*"):
            base, n = t[:-1].strip(), dims[0]
            if self.struct_named(base):
                f = self.pick(self.struct_named(base)["fields"])
                return self.inside(f"{text}->{f[0]}", f[1], f[2], root, depth - 1) if n == 1 else \
                    self.inside(f"{text}[{self.index(n)}].{f[0]}", f[1], f[2], root, depth - 1)
            return [(f"{text}[{self.index(n)}]" if n > 1 else self.pick(f"(*{text})", f"{text}[0]"), base, root)]
        if dims:
            for d in dims:
                text += f"[{self.index(d)}]"
            return self.inside(text, t, None, root, depth)
        s = self.struct_named(t)
        if s:
            if depth < 0:
                return []
            f = self.pick(s["fields"])
            return self.inside(f"{text}.{f[0]}", f[1], f[2], root, depth - 1)
        return [(text, t, root)]

    def index(self, n):
        if self.chance(.4):
            return str(self.r.randrange(n))
        v = self.pick("a", "b")
        return f"{v} & {n - 1}" if n & (n - 1) == 0 else f"({v} & 0xFFFF) % {n}"

    def expression(self, scope, depth, avoid=()):
        r, e = self.r, lambda: self.expression(scope, depth - 1, avoid)
        if depth <= 0 or r.random() < .12:
            found = [one for one in self.places(scope) if one[2] not in avoid and one[1] != "float"]
            return f"{self.pick(found)[0]}" if found and self.chance(.75) else self.literal(self.pick("s32", "char", "bool"))
        k = r.random()
        if k < .34:
            return f"({e()} {self.pick('+', '-', '*', '&', '|', '^')} {e()})"
        if k < .42:
            divisor = self.pick("3", "-7", "16", "9u", f"(({self.pick('a', 'b')} & 63) + 1)", f"(({self.pick('a', 'b')} & 63) + 2u)", "1000", "5ll", "sizeof(s16)")
            return f"({e()} {self.pick('/', '%')} {divisor})"
        if k < .49:
            t = self.pick("s32", "u32", "s64", "u64")
            return f"(({t}){e()} {self.pick('<<', '>>')} {self.pick('1', '4', '31', '(a & 15)', '(b & 31)' )})"
        if k < .60:
            return f"({e()} {self.pick('<', '>', '<=', '>=', '==', '!=')} {e()})"
        if k < .67:
            return f"({e()} {self.pick('&&', '||')} {e()})"
        if k < .73:
            return f"({e()} ? {e()} : {e()})"
        if k < .79:
            return f"({self.pick('-', '~', '!')}({e()}))"
        if k < .86:
            return f"({self.pick(COMMON + ['u64'])}){self.pick('', '(')}{e()}".replace("((", "((", 1) + "" if False else f"(({self.pick(COMMON + ['u64'])})({e()}))"
        if k < .92 and self.helpers:
            return self.call(scope, depth, avoid)
        if k < .95:
            found = [one for one in self.places(scope) if one[1] == "float" and one[2] not in avoid]
            if found:
                x = self.pick(found)[0]
                return self.pick(f"({x} < {e()})", f"!({x} >= 2.5f)", f"SMALL({x} * 0.5f + {self.pick('a', 'b')} % 100)", f"({x} == {x})")
        if k < .97:
            return f"(s32)sizeof({self.pick(['s32', 'u8', 's64', *[one['name'] for one in self.structs]])})"
        return f"SAFE({e()})"

    def call(self, scope, depth, avoid=()):
        """One of the functions above, whose parameters this scope can give."""
        for _ in range(6):
            f, params, gives = self.pick(self.helpers)
            given = []
            for t, dims in params:
                one = self.argument(scope, t, dims, depth, avoid)
                if one is None:
                    break
                given.append(one)
            else:
                text = f"{f}({', '.join(given)})"
                s = self.struct_named(gives)
                if s:
                    plain = [one for one in s["fields"] if not one[2] and one[1] in INTS]
                    if not plain:
                        continue
                    text = f"{text}.{self.pick(plain)[0]}"
                return text
        return "a"

    def argument(self, scope, t, dims, depth, avoid):
        if t.endswith("*"):
            base, n = t[:-1].strip(), dims[0]
            some = []
            for name, vt, vd, const in scope:
                if const or name in avoid or name.startswith("gTest"):
                    continue
                if vt == base and not vd and n == 1:
                    some.append(f"&{name}")
                elif vt == base and vd and len(vd) == 1 and vd[0] >= n:
                    some += [name, f"&{name}[{self.r.randrange(vd[0] - n + 1)}]"]
                elif vt == base and vd and len(vd) == 2 and vd[1] >= n:
                    some.append(f"{name}[{self.r.randrange(vd[0])}]")
                elif vt == t and vd[0] >= n:
                    some.append(name)
                elif not vd and self.struct_named(vt):
                    some += [f"&{name}.{f}" for f, ft, fd, bits in self.struct_named(vt)["fields"] if ft == base and not fd and not bits and n == 1]
                    some += [f"{name}.{f}" for f, ft, fd, bits in self.struct_named(vt)["fields"] if ft == base and fd and len(fd) == 1 and fd[0] >= n]
            return self.pick(some) if some else None
        if self.struct_named(t):
            some = [name + (f"[{self.index(vd[0])}]" if vd else "") for name, vt, vd, _ in scope if vt == t and (not vd or len(vd) == 1)]
            return self.pick(some) if some else None
        return self.expression(scope, min(depth - 1, 2), avoid)

    # --- statements

    def statement(self, scope, depth, loops, pad):
        r, out = self.r, []
        e = lambda d=2, avoid=(): self.expression(scope, d, avoid)
        targets = [one for one in self.places(scope, True) if one[2] not in self.fixed]
        if self.chance(.12):
            return ["    " * pad + line for line in self.indirect(scope)]
        if self.chance(.18):
            return ["    " * pad + line for line in self.habits(scope)]
        k = r.random()
        place, t, root = self.pick(targets)
        if k < .20:
            value = f"{self.pick('0.5f', '1.5f', '-2.0f')} * ({e(1)} % 100)" if t == "float" else e(3)
            out.append(f"{place} = {value};")
        elif k < .32:
            if t == "float":
                out.append(f"{place} {self.pick('+=', '-=', '*=')} {self.pick('0.5f', '1.25', 'a & 7')}; if (!({place} < 1e6f && {place} > -1e6f)) {place} = 1;")
            else:
                what = self.pick("+=", "-=", "*=", "^=", "|=", "&=", "/=", "%=", "<<=", ">>=")
                value = {"/": self.pick("3", "7u", "-5", "sizeof(s16)", "((a & 63) + 1u)"), "%": self.pick("3", "7u", "sizeof(s32)", "((b & 63) + 1)"),
                         "<": "(a & 7)", ">": "(b & 7)"}.get(what[0]) or e()
                if t == "bool" and what in ("<<=", ">>="):
                    what, value = "|=", e()
                out.append(f"{place} {what} {value};")
        elif k < .40 and t != "float":
            out.append(self.pick(f"{place}++;", f"--{place};", f"{place}--;") if t != "bool" else f"{place} = !{place};")
        elif k < .47:
            out += self.side_effects(scope)
        elif k < .56 and depth:
            out.append(f"if ({e()}) {{")
            out += self.block(scope, depth - 1, loops, pad)
            if self.chance(.5):
                out.append("} else {")
                out += self.block(scope, depth - 1, loops, pad)
            out.append("}")
        elif k < .70 and depth and loops < 2:
            out += self.loop(scope, depth, loops, pad)
        elif k < .75 and depth:
            out += self.switch(scope, depth, loops, pad)
        elif k < .83:
            out += self.structures(scope)
        elif k < .88:
            out += self.pointers(scope, depth, loops, pad)
        elif k < .92:
            out += self.texts(scope)
        elif k < .95 and self.helpers:
            out.append(f"{self.call(scope, 2)};" if self.chance(.5) else f"(void){self.call(scope, 2)};")
        elif loops and not self.chance(.5):
            out.append(f"if ({e(1)}) {self.pick('break', 'continue') if self.in_loop else 'break'};")
        elif self.chance(.3) and self.gives in INTS:
            out.append(f"if ({e(1)}) return (s32)({e(1)});")
        else:
            out.append(f"hh->log(hh, \"%d %u %x %5hd|%-4hhu|%c|%lld\", {self.pick(e(1), '(u32)a')}, {e(1)}, {e(1)}, {e(1)}, {e(1)}, 'a' + (b & 15), (s64)({e(1)}));"
                       .replace("%d %u %x %5hd|%-4hhu", "%d %u %x %5hd|%-4hhu") if self.chance(.3) else "BUMP;")
            if "hh->log" in out[-1]:
                out[-1] = self.int_arguments(out[-1])
        return ["    " * pad + line for line in out] if out else []

    @staticmethod
    def int_arguments(line):
        """printf wants an int for its plain letters: a number of 64 bits would be none."""
        head, rest = line.split('", ', 1)
        parts, depth, now = [], 0, ""
        for c in rest[: rest.rindex(")")]:
            depth += (c in "([") - (c in ")]")
            if c == "," and not depth:
                parts.append(now)
                now = ""
            else:
                now += c
        parts.append(now)
        kinds = [None, None, None, "s16", None, None, "s64"]
        parts = [p if i in (5, 6) else f"({('s32', 'u32', 'u32', 's32', 's32')[i]})({p})" for i, p in enumerate(parts)]
        del kinds
        return f'{head}", {", ".join(parts)});'

    def block(self, scope, depth, loops, pad):
        out, scope = [], list(scope)
        if self.chance(.35):
            out += self.local(scope, pad + 1, shadow=True)
        for _ in range(self.r.randrange(1, 4)):
            out += self.statement(scope, depth, loops, pad + 1)
        return [line[4 * (pad + 1) - 4 * pad:] if False else line for line in out]

    def local(self, scope, pad, shadow=False):
        """A declaration, now and then of a name that an outer block has too."""
        r = self.r
        t = self.pick(COMMON + [one["name"] for one in self.structs] * 2 + ["float", "enum Mode"])
        dims = self.pick([None, None, None, (4,), (2, 3), (3,)]) if t != "enum Mode" else None
        outer = [one[0] for one in scope if one[0] not in ("a", "b", self.counter) and one[0] not in self.fixed]
        name = self.pick(outer) if shadow and outer and self.chance(.4) else self.name("v")
        visible = [one for one in scope if one[0] != name]
        if dims or self.struct_named(t):
            init = " = " + self.initializer(t, dims)
            if self.struct_named(t) and not dims and self.chance(.4):
                same = [n + (f"[{self.index(d[0])}]" if d else "") for n, vt, d, _ in visible if vt == t and (not d or len(d) == 1)]
                init = f" = {self.pick(same)}" if same else init
        else:
            init = f" = {self.expression(visible, 2) if t != 'float' else '0.25f * (a & 255)'}"
        scope[:] = visible + [(name, t, dims, False)]
        return ["    " * pad + f"{t} {name}{''.join(f'[{d}]' for d in dims or ())}{init};"]

    def side_effects(self, scope):
        """++ and assignments inside expressions, with C's sequence points between, or nobody else looking."""
        plain = [one for one in self.places(scope, True) if one[1] in INTS and one[1] != "bool" and one[2] not in self.fixed]
        x, y = self.pick(plain), self.pick(plain)
        target = self.pick(plain)
        if len({x[2], y[2], target[2]}) < 3:
            return ["BUMP;"]
        avoid = (x[2], y[2], target[2])
        e = lambda d=1: self.expression([one for one in scope if one[0] not in avoid], d, avoid) if not self.helpers or True else "a"
        kept, self.helpers = self.helpers, []  # a call could look at them
        try:
            x, y, t = x[0], y[0], target[0]
            return [self.pick(
                f"{t} = {x}++ > {e()} ? {x} : {e()};", f"{t} = {x}++ && {x} == {e()};", f"{t} = MAX({x}++, {y}--);", f"{t} = ({x} += {e()}, {x} * 3);",
                f"{t} = {x}-- + {e()} * {y}++;", f"if ({x}++ < {e()} || --{y}) {t}++;", f"{t} = ({x} = {e(2)}) + 1;", f"{x} = {y} = {e(2)};",
                f"{t} = BUMP + {e()};", f"{t} = ({e()} ? {x}++ : {y}++);", f"{t} += {x}++;", f"{t} = !{x}-- + ({y} ^= {e()});",
                f"for (; {x} & 3; {x}++) {t}++;", f"while ({y} & 3) {t} += {y}--;")]
        finally:
            self.helpers = kept

    def indirect(self, scope):
        """Calls by pointers, places that functions give, texts in arrays (APPARATUS)."""
        plain = [one[0] for one in self.places(scope, True) if one[1] in INTS and one[1] != "bool" and one[2] not in self.fixed]
        t, n, e = self.pick(plain), lambda size: self.index(size), lambda: f"(s32)({self.expression(scope, 1)})"
        i, word = n(3), self.name("w")
        return self.pick(
            [f"ops[{i}]({e()}, {e()});"], [f"(*ops[{i}])({e()}, {e()});"], [f"(void)(u8)ops[{i}]({e()}, {e()});"], [f"{t} = ops[{i}]({e()}, {e()});"],
            [f"{self.counter} += ops[{i}]({e()}, {e()});"], [f"acts[0][{n(2)}]({e()});"], [f"if (acts[1][{n(2)}]) acts[1][0]({e()});"],
            [f"if (kinds[{i}].act) kinds[{i}].act({e()});"], [f"if (kinds[{i}].op) {t} = kinds[{i}].op({e()}, {e()}) & 0xFFF;"],
            [f"kinds[{i}].op && kinds[{i}].op({e()}, 1);"], [f"{e()} ? act_up(1) : act_down({e()});"],
            [f"kind()->uses += {e()};"], ["kind()->uses++;"], [f"--kind_at({e()})->spot.x;"], [f"kind()->spot.y ^= {e()};"], [f"*number_at({e()}) += {e()};"], [f"*number_at({e()}) = {e()};"], [f"kind_at({e()})->uses = {e()};"],
            [f"(*number_at({e()}))--;"], [f"{t} = *number_at({e()}) + kind()->uses++;"], [f"number_at({e()})[0] <<= 1;"], [f"kind()->op = ops[{i}];"],
            [f"kind()->spot.x = kind_at({e()})->uses;"], [f"*kind() = *kind_at({e()});"], [f"kinds[moves % 3] = *kind();"], [f"kind()->spot = kind_at({e()})->spot;"], [f"kinds[{i}].word = {e()} ? \"four\" : kinds[0].word;"],
            [f"{{ struct Kind *{word} = kind(); Op f_{word} = {word}->op ? {word}->op : op_min; {t} = f_{word}({e()}, {word}->uses); }}"],
            [f"dbg(\"%d %s|%u\", {e()}, kinds[{i}].word, (u32){e()});"], [f"dbg({e()} ? \"%d+%d\" : \"%d-%d\", kind()->uses, {e()});"],
            [f"dbg(\"%s %5d\", kind_at({e()})->word, *number_at({e()}));"],
            ["{", f"    char {word}[24] = \"a 12 -x 7\", *argv[6];", f"    s32 argc = split({word}, argv, {self.r.randrange(2, 7)});",
             f"    {self.counter} += atoi(argv[(a & 0xFFFF) % argc]);", f"    if (!strcmp(argv[argc > 2 ? b & 1 : 0], \"a\")) BUMP;",
             "    dbg(\"%d %s\", argc, argv[argc - 1]);", f"    {self.counter} += argv[1][0];", "}"],
            ["{", f"    const char *{word}[3] = {{\"one\", \"three\"}}, **p_{word} = {word};", f"    set_word({word}, 2, {e()} ? \"xy\" : \"z\");",
             f"    {self.counter} += (s32)strlen(word_of({word}, {i})) + longest({word}, 3);", f"    p_{word}++;", f"    dbg(\"%s %s\", p_{word}[0], {word}[{i}]);", "}"])

    def habits(self, scope):
        """What HABITS is for, and side effects in a condition whose variable the code behind it uses."""
        r, w, i = self.r, self.name("w"), self.name("i")
        t = self.pick([one[0] for one in self.places(scope, True) if one[1] in INTS and one[1] != "bool" and one[2] not in self.fixed])
        e = lambda depth=1: f"(s32)({self.expression(scope, depth)})"
        kind, other, low, high = self.pick("s32", "u8", "s16", "s8"), self.pick("s8", "u16", "s32", "u8"), r.randrange(-3, 9), r.randrange(-20, 60)
        less = self.pick("-=", "-=", "+=")
        words = ["Keys:", "  X  buy", "   back", "", "\\tO\\\\n sell", " end %d", "a\\\"b", "last"]
        return self.pick(
            ["{", f"    struct Same {{ {kind} x; {other} y; }} {w} = {{{e()}, {e()}}};", f"    {w}.x += {e()};", f"    {t} = {w}.y / 3 + {w}.x;", "}"],
            ["{", f"    typedef struct {{ {other} x[2]; {kind} y; }} Same_t;", f"    Same_t {w} = {{{{{e()}}}, {e()}}};", f"    {self.counter} += {w}.x[0] / 5 - {w}.y;", "}"],
            [f"same_here.x += {e()}; same_here.y = same_there({e()}, same_here.x);"], [f"{t} = same_there({e()}, {e()}) + same_here.y / 2;"],
            ["{", f"    TestRecord {w} = {self.pick(f'gTest_aRecords[{self.index(4)}]', '*gTest_pFirst', f'fetch({e()})')};",
             f"    {w}.{self.pick('a', 'b', 'c', 'd', 'low', 'high', 'at[1].y')} {self.pick('+=', '-=', '=')} {e()};",
             f"    {self.counter} += {w}.d / 3 + {w}.a / 2 + {w}.b + {w}.list[{self.index(4)}];", self.pick(f"    {t} = weigh({w});", f"    gTest_aRecords[{self.index(4)}].at[0] = {w}.at[1];"), "}"],
            [f"{t} = weigh(gTest_aRecords[{self.index(4)}]) + fetch({e()}).c / 3;"],
            ["{", f"    TestRecord {w}[2];", f"    {w}[1] = gTest_aRecords[{self.index(4)}], {w}[0] = {w}[1];", f"    {t} = {w}[a & 1].d / 7 + {w}[0].c;", "}"],
            [f"*saved_n {self.pick('+=', '^=')} {e()};", f"{t} = saved.n / 3;"], [f"saved_row[{self.index(4)}] -= {e()};", f"{self.counter} += saved.row[{self.index(4)}] / 2;"],
            [f"saved_spot = &saved.spots[{self.index(3)}];", f"saved_spot->x += {e()};"], [f"saved_spot->y += {e()};", f"{t} = saved.spots[1].y + saved_spot->x / 3;"],
            [f"*saved_lines[{self.index(2)}].at += {e()};", f"{t} = saved.small + saved.spots[2].y;"], [f"saved_spot->z[{self.index(2)}] = (s8){e()}, saved.n--;"],
            ["{", f"    {kind} {w} = {e()};", f"    if ({w} > {low} && ({w} {less} {r.randrange(1, 90)}) < {high}) {t} = {w} / 3;", f"    else {self.counter} += {w} / 2;", "}"],
            ["{", f"    {kind} {w} = {e()};", f"    if ({w} <= {low} || ({w} {less} {e()}) > {high}) {self.counter} -= {w} / 3;", f"    else {t} = {w} / 7 + (u8){w};", "}"],
            ["{", f"    s32 {w} = {e()} & 63;", f"    while ({w} > {max(low, 0)} && ({w} -= {r.randrange(1, 40)}) != 20) {self.counter} += {w} / 4;", f"    {t} = {w} < 0 && {w}++ < -2 ? {w} / 2 : {w};", "}"],
            [f"{t} = (s16)(hh->setting(hh, \"k_{w}\", {self.pick('0xFF8040', '-70000', '0x7FFFFFFF', '12', '2000000000')}) {self.pick('>> 8', '<< 3', '* 3', '')});"],
            [f"{t} = (u32)hh->setting(hh, \"k_{w}\", {self.pick('0xC0C0C0', '1 << 30', '-5')}) * 1103u >> {self.pick('1', '16')};"],
            [f"{t} = (s16)({e()} {self.pick('<<', '>>')} {r.randrange(1, 9)}) / 3 + (u8)({e()} >> 4);"],
            ['hh->log(hh, "' + "\\n".join(self.pick(words) for _ in range(r.randrange(3, 7))).replace("%d", "%%") + f'%d\\n", {e()});'],
            ["{", f"    struct Level *{w} = {self.pick('&levels[1]', '&levels[b & 3]', '&stage.level')};", f"    s32 {i};", f"    for ({i} = 0; {i} < {w}->n; {i}++) {{",
             f"        if ({i} == {r.randrange(4)}) {self.pick(f'set_level({w}, {e()})', f'copy_level({w}, {e()})', f'next_stage(&stage, {e()})', f'levels[{self.index(4)}].n = {e()} & 7')};",
             f"        {self.counter} += {i} + {w}->step;", f"        if ({i} > 20) break;", "    }", "}"],
            [f"{t} = (const {kind}[]){{{', '.join(str(r.randrange(-128, 128) if kind != 'u8' else r.randrange(256)) for _ in range(4))}}}[{self.index(4)}] / 2;"],
            [f"{t} = total((const s16[]){{-100, 200, {r.randrange(-3000, 3000)}}}, 3);"],
            [f"{self.counter} += (const char *const[]){{\"one\", \"two\", \"three\"}}[{self.index(3)}][{self.index(3)}];"],
            ["{", f"    char {w}[40];", f"    snprintf({w}, sizeof {w}, \"%d\\xE9%d\", {e()}, {e()});", f"    strncat({w}, \"abcdef\", {self.index(8)});", f"    {t} = (s32)hash({w});", "}"],
            ["{", f"    FILE *{w} = hh->open_data(hh, \"r.bin\", \"wb\");", f"    same_here.x = (u8){e()}, saved.n ^= {e()};",
             f"    if ({w}) {{", f"        {self.counter} += (s32)fwrite(&saved.spots[{self.index(3)}].x, 2, 1, {w}) + (s32)fwrite(&same_here.x, 1, 1, {w});",
             f"        fwrite(saved_n, sizeof saved.n, 1, {w}), fwrite(&stage.level.step, 1, {r.randrange(1, 3)}, {w}), fwrite(saved.row, 2, 1 + ({self.index(4)}), {w});",
             f"        fclose({w});", "    }", f"    {w} = hh->open_data(hh, \"r.bin\", \"rb\");", f"    if ({w}) {{",
             f"        {self.counter} += (s32)fread(&saved_spot->x, 2, 1, {w}), fseek({w}, {r.randrange(0, 4)}, SEEK_SET);",
             f"        {self.counter} += (s32)fread(&same_here.y, 1, {r.randrange(1, 5)}, {w}) + (s32)fread(&saved.small, 1, 1, {w}) + (s32)fread(saved_row, 2, 2, {w});",
             f"        fclose({w});", "    }", f"    {t} = same_here.y / 3 + saved_spot->x / 5;", "}"],
            [f"{t} = (toupper('a' + ({e()} & 31)) - 'q') / 5 + (tolower({e()} & 127) - 'Q') / 3;"], [f"{t} = abs({e()}) / 3 + __builtin_popcount((u32){e()});"],
            ["{", f"    char {w}[8] = {{(char){e()}, 'k', (char){e()}}}, *{i} = strchr({w}, {e()});", f"    {t} = {i} ? (s32)({i} - {w}) : -1;", "}"])

    def jumps(self, scope):
        """goto over a few statements, or back to them."""
        label, inside = self.name("done"), list(scope)
        some = [line for _ in range(self.r.randrange(1, 4)) for line in self.statement(inside, 1, 0, 1)]
        if self.chance(.6):
            return [f"    if ({self.expression(scope, 1)}) goto {label};", "    {", *some, "    }", f"{label}:", "    BUMP;"]
        turns = self.name("turns")
        return [f"    s32 {turns} = 0;", f"{label}: ;", "    {", *some, "    }", f"    if ({turns}++ < (b & 3)) goto {label};"]

    def loop(self, scope, depth, loops, pad):
        i, n = self.name("i"), self.r.randrange(2, 7)
        t = self.pick("s32", "s32", "u8", "u32", "int", "s16")
        inner = scope + [(i, t, None, True)]
        self.fixed.add(i)
        kept, self.in_loop = self.in_loop, True
        body = self.block(inner, depth - 1, loops + 1, pad)
        self.in_loop = kept
        k = self.r.random()
        limit = self.pick(str(n), f"(b & 3) + {n - 1}", str(n))
        if k < .35:
            out = [f"for ({t} {i} = 0; {i} < {limit}; {i}++) {{", *body, "}"]
        elif k < .5:
            out = [f"{t} {i};", f"for ({i} = {self.r.randrange(3)}; {i} < {n}; {i} += 2) {{", *body, "}", f"{self.counter} += {i};"]
            scope.append((i, t, None, True))
        elif k < .62:
            out = [f"for (s32 {i} = {n}; {i} >= 0; {i}--) {{", *body, "}"]
        elif k < .8:
            out = [f"{t} {i} = 0;", "do {", *body, f"}} while (++{i} < {limit});"]
            scope.append((i, t, None, True))
        else:
            out = [f"{t} {i} = {n};", f"while ({i}--) {{", *body, "}"]
            scope.append((i, t, None, True))
        if k >= .35 and not .5 <= k < .62:
            self.fixed.add(i)
        return out

    def switch(self, scope, depth, loops, pad):
        out = [f"switch (({self.expression(scope, 1)}) & 7) {{"]
        cases = self.r.sample(range(8), self.r.randrange(2, 5))
        default = self.r.randrange(len(cases) + 1)
        for i, case in enumerate(cases):
            if i == default:
                out += ["default:", *(["{", *self.block(scope, 0, 0, pad), "}"] if self.chance(.5) else self.statement(list(scope), 0, 0, pad + 1)), "    break;" if self.chance(.7) else "    ;"]
            out.append(f"case {case}:")
            if self.chance(.85):
                out += ["{", *self.block(scope, depth - 1, 0 if True else loops, pad), "}"]
            if self.chance(.7):
                out.append("    break;")
        return out + ["    ;", "}"]

    def structures(self, scope):
        """Copies, memset and memcpy of structures and arrays."""
        some = [one for one in scope if self.struct_named(one[1]) and not one[3]]
        plain = [(n + (f"[{self.index(d[0])}]" if d else ""), t) for n, t, d, _ in some if not d or len(d) == 1]
        k = self.r.random()
        if k < .4 and plain:
            to, t = self.pick(plain)
            same = [one for one, other in plain if other == t] + [f"{n}[{self.index(d[0])}]" if d else n for n, vt, d, c in scope if vt == t and c and (not d or len(d) == 1)]
            calls = [f for f, params, gives in self.helpers if gives == t]
            return [f"{to} = {self.pick(same)};"] if not calls or self.chance(.6) else [f"{to} = {self.whole_call(scope, t) or self.pick(same)};"]
        if k < .5 and plain:
            to, t = self.pick(plain)
            return [f"memset(&{to}, 0, sizeof {to});"]
        if k < .6 and plain:
            to, t = self.pick(plain)
            return [f"{to} = ({t}){self.initializer(t)};"]
        arrays = [one for one in scope if one[2] and not one[3] and one[1] in INTS and one[1] != "bool" and not one[1].endswith("*") and not one[0].startswith("gTest")]
        if not arrays:
            return []
        n, t, d, _ = self.pick(arrays)
        size = INTS[t][0] // 8
        total = size * d[0] * (d[1] if len(d) > 1 else 1)
        if k < .7:
            return [f"memset({n}, {self.pick('0', '0', 'a' if size == 1 else '0')}, sizeof {n});"]
        fit = [one for one in scope if one[2] and one[1] in INTS and one[1] != "bool" and one[0] != n and not one[1].endswith("*") and
               INTS[one[1]][0] // 8 * one[2][0] * (one[2][1] if len(one[2]) > 1 else 1) >= total]
        if k < .88 and fit:
            return [f"memcpy({n}, {self.pick(fit)[0]}, sizeof {n});"]
        if len(d) == 2:
            return [f"memmove(&{n}[0], &{n}[1], {d[0] - 1} * sizeof {n}[0]);"] if self.chance(.5) else [f"memmove(&{n}[1], &{n}[0], sizeof {n}[0]);"]
        return [f"memmove({n} + 1, {n}, {d[0] - 1} * sizeof {n}[0]);"] if self.chance(.5) else [f"memmove({n}, &{n}[1], {(d[0] - 1)} * sizeof({t}));"]

    def whole_call(self, scope, t):
        for f, params, gives in self.r.sample(self.helpers, len(self.helpers)):
            if gives == t:
                given = [self.argument(scope, *one, 2, ()) for one in params]
                if None not in given:
                    return f"{f}({', '.join(given)})"
        return None

    def pointers(self, scope, depth, loops, pad):
        """A pointer to something here, used in a block of its own."""
        p = self.name("p")
        some = []
        for n, t, d, const in scope:
            if const or n in self.fixed or n.startswith("gTest") or t.endswith("*") or t == "enum Mode":
                continue
            if not d:
                some.append((t, f"&{n}", 1))
            elif len(d) == 1:
                at = self.r.randrange(d[0])
                some += [(t, n, d[0]), (t, f"&{n}[{at}]", d[0] - at), (t, f"{n} + {at}", d[0] - at)]
                if t in INTS and t not in ("bool", "char"):
                    other = ("u" if t[0] == "s" else "s") + t[1:]
                    if other in INTS:
                        some.append((other, f"({other} *){n}", d[0]))
                    some.append(("u8", f"(u8 *){n}", d[0] * INTS[t][0] // 8))
            elif t in INTS:
                some += [(t, f"{n}[{self.r.randrange(d[0])}]", d[1]), (t, f"{n}[0]", d[0] * d[1]), (t, f"&{n}[0][0]", d[0] * d[1])]
            s = self.struct_named(t)
            if s and not d:
                some += [(ft, f"&{n}.{f}", 1) for f, ft, fd, bits in s["fields"] if not fd and not bits]
                some += [(ft, f"{n}.{f}", fd[0]) for f, ft, fd, bits in s["fields"] if fd and len(fd) == 1]
        if not some:
            return []
        t, given, n = self.pick(some)
        inner = [one for one in scope if one[0] != p] + [(p, f"{t} *", (n,), False)]
        self.fixed.add(p)
        out = ["{", f"    {t} *{p} = {given};"]
        for _ in range(self.r.randrange(1, 4)):
            out += self.statement(inner, 0, loops, 1)
        if n > 1 and self.chance(.5):
            i = self.name("i")
            if not self.struct_named(t) and t != "float":
                out.append(self.pick(f"    for (s32 {i} = 0; {i} < {n}; {i}++) {self.counter} = {self.counter} * 3 + (s32){p}[{i}];",
                                     f"    for (const {t} *{i} = {p}; {i} < {p} + {n}; {i}++) {self.counter} = {self.counter} * 5 ^ (s32)*{i};",
                                     f"    {{ s32 {i} = {n}; while ({i}-- > 0) {self.counter} += (s32)*{p}++; }}"))
        return out + ["}"]

    def texts(self, scope):
        """Characters, in an array of their own."""
        s, q, e = self.name("s"), self.name("q"), lambda: f"(s32)({self.expression(scope, 1)})"
        n = self.r.randrange(5, 20)
        out = ["{", f"    char {s}[{n}] = {self.pick(chr(34) + 'ab' + chr(34), chr(34) * 2, chr(34) + 'Xy!' + chr(34), '{0}')};"]
        for _ in range(self.r.randrange(1, 4)):
            out.append("    " + self.pick(
                f"snprintf({s}, sizeof {s}, \"%d-%s\", {e()}, {self.pick(chr(34) + 'q' + chr(34), 'a & 1 ? ' + chr(34) + 'one' + chr(34) + ' : ' + chr(34) + chr(34))});",
                f"{self.counter} += snprintf({s}, {self.pick('sizeof ' + s, str(self.r.randrange(1, n + 1)), '(size_t)(b & 3)')}, \"%u%c%hhx\", (u32){e()}, 'a' + (a & 7), {e()});",
                f"strcpy({s}, {self.pick(chr(34) + 'cat' + chr(34), chr(34) * 2, chr(34) + 'a' + chr(34))});", f"{s}[{self.index(4)}] = {self.pick('0', chr(39) + 'k' + chr(39), '(char)a')};",
                f"strncpy({s}, \"abcdefghijklmnopqrstuvwxyz\", {self.pick(n - 1, n - 1, 2)}); {s}[{n - 1}] = 0;", f"{self.counter} += {s}[{self.index(4)}];",
                f"{self.counter} += strcmp({s}, \"ab\") {self.pick('<', '==', '>')} 0;"))
        out.append(f"    {s}[{n - 1}] = 0;")
        out.append(self.pick(f"    {self.counter} += (s32)strlen({s}) * 3 + {s}[0];", f"    hh->log(hh, \"%s|%.2s\", {s}, {s});",
                             f"    for (const char *{q} = {s}; *{q}; {q}++) {self.counter} = {self.counter} * 7 + (u8)*{q};",
                             f"    {{ char *{q} = strchr({s}, 'c'); if ({q}) *{q} = 'd'; {self.counter} += {q} ? (s32)({q} - {s}) : -1; }}"))
        return out + ["}"]

    # --- functions

    def body(self, scope, statements, result):
        self.fixed, self.in_loop = set(), False
        out = []
        for _ in range(self.r.randrange(1, 5)):
            out += self.local(scope, 1)
        for _ in range(statements):
            out += self.jumps(scope) if self.chance(.06) else self.statement(scope, 2, 0, 1)
        names = [one for one in self.places([one for one in scope if one[0] not in [g[0] for g in self.globals]]) if one[1] != "float"]
        total = " + ".join(f"(s32){one[0]}{self.pick('', ' * 3', ' / 2')}" for one in names[:6]) or "a"
        out.append(f"    return {result or '(s32)(' + total + ')'};")
        return out

    def helper(self):
        r, f = self.r, self.name("h")
        params, scope, written = [], [one for one in self.globals], []
        for i in range(r.randrange(0, 4)):
            k, p = r.random(), self.name("x")
            if k < .5:
                t = self.pick(COMMON)
                params.append((t, None))
                scope.append((p, t, None, False))
                written.append(f"{t} {p}")
            elif k < .75 or not self.structs:
                t = self.pick(COMMON[:9] + [one["name"] for one in self.structs])
                n = self.pick(1, 2, 3)
                params.append((f"{t} *", (n,)))
                scope.append((p, f"{t} *", (n,), False))
                written.append(f"{t} *{p}")
            else:
                t = self.pick(self.structs)["name"]
                params.append((t, None))
                scope.append((p, t, None, False))
                written.append(f"{t} {p}")
        gives = self.pick(["s32", "s32", "u8", "s16", "u32", "bool"] + [one["name"] for one in self.structs])
        known, self.gives = len(self.helpers), gives
        head = f"static {gives} {f}({', '.join(written) or 'void'})"
        ints = "    const s32 a = " + (next((one[0] for one in scope if one[1] in INTS and one[0] not in [g[0] for g in self.globals]), "3")) + ", b = " + self.counter + ";"
        scope += [("a", "s32", None, True), ("b", "s32", None, True)]
        result = None
        if self.struct_named(gives):
            same = [n + (f"[{self.index(d[0])}]" if d else "") for n, t, d, _ in scope if t == gives and (not d or len(d) == 1)]
            result = self.pick(same) if same else f"({gives}){self.initializer(gives)}"
        self.fixed = set()
        body = self.body(scope, r.randrange(1, 4), result)
        del self.helpers[known:]
        self.functions.append((head, [ints, *body], gives))
        self.helpers.append((f, params, gives))

    def piece(self, n):
        used, self.gives = set(self.used), "s32"
        scope = [*self.globals, ("a", "s32", None, True), ("b", "s32", None, True)]
        self.functions.append((f"static s32 piece{n}(s32 a, s32 b)", self.body(scope, self.r.randrange(3, 8), None), "s32"))
        self.used = used

    def make(self, pieces=16):
        self.top()
        self.lines.append("#define SMALL(x) ((x) > -30000.0f && (x) < 30000.0f ? (s32)(x) : 7)")
        for _ in range(self.r.randrange(2, 7)):
            used = set(self.used)
            self.helper()
            self.used = used | {self.helpers[-1][0]}
        for n in range(pieces):
            self.piece(n)
        self.pieces = pieces

    def text(self, without=()):
        """The source, and the lines of each function."""
        lines, where = list(self.lines), []
        for i, (head, body, gives) in enumerate(self.functions):
            first = len(lines) + 1
            stub = ["    return 0;" if gives in INTS else f"    return ({gives}){{0}};"]
            lines += [head, "{", *(stub if i in without else body), "}"]
            where.append((first, len(lines)))
        names = ", ".join(f"piece{n}" for n in range(self.pieces))
        globals_ = " + ".join(f"(s32){one[0]}" for one in self.places([one for one in self.globals if not one[0].startswith("gTest")]) if one[1] != "float")
        lines += [f"static s32 (*const all_pieces[])(s32, s32) = {{{names}}};", "static s32 every(s32 which, s32 a, s32 b)", "{",
                  f"    s32 n = all_pieces[which](a, b);", f"    return n / 2 + (n & 1) + (n > 1000) * 7 + ({globals_ or '0'}) + saved.n + saved.row[1] * 3 + saved.spots[1].x + stage.level.n;", "}",
                  "const int piece_counts[] = {%d, 0, 0, 0, 0};" % self.pieces,
                  "int MemoriesModInit(const MemoriesModHost *from, MemoriesMod *mod)", "{", "    hh = from;", "    mod->api = MEMORIES_MOD_API;", "    hh->register_state(hh, &saved, sizeof saved, 1);",
                  "    return hh->hook(hh, (void *)Color_HslToBgr555Pixel, (void *)every, NULL);", "}", ""]
        return "\n".join(lines), where


TOO_LONG = "(the whole program, which takes more instructions than a script has: nothing of it was compared)"


def run_one(job):
    seed, bits, work, objects = job
    folder = os.path.join(work, str(seed))
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    shutil.copyfile(os.path.join(HERE, "pieces", "pieces.h"), os.path.join(folder, "pieces.h"))
    with open(os.path.join(folder, "mod.json"), "w") as handle:
        handle.write('{"id": "random", "library": "random"}')
    program = Program(seed)
    program.make()
    without, reasons = set(), []
    for _ in range(8):
        text, where = program.text(without)
        if 32 in bits:  # size_t has the 64 bits of the other games in a script: the report says where that shows
            text = re.sub(r"([/%]=?) sizeof\(", r"\1 (u32)sizeof(", text)
        with open(os.path.join(folder, "random.c"), "w") as handle:
            handle.write(text)
        with open(os.path.join(folder, "other.c"), "w") as handle:
            handle.write(program.other)
        try:
            converter, _ = test.convert(os.path.join(folder, "lua"), folder, once=False)
        except mod_to_lua.c_side.Problem as error:
            return seed, "bad C", str(error)[-600:], reasons
        except Exception:  # noqa: BLE001 - whatever it is, it is a mistake
            import traceback
            return seed, "stopped", traceback.format_exc()[-900:], reasons
        if not converter.report.gaps:
            break
        new = set()
        for file, line, why, *_ in converter.report.gaps:
            reasons.append(re.sub(r"\b\w*\d\w*\b", "N", why))
            new |= {i for i, (first, last) in enumerate(where) if first <= line <= last and file == "random.c"}
        if not new - without:
            return seed, "left to do at the top", converter.report.gaps[0][2], reasons
        without |= new
    for width in bits:
        try:
            executable = test.build_with(objects[width], folder, width)
        except SystemExit as error:
            return seed, "bad C", str(error)[-600:], reasons
        try:
            code, said = test.run(executable, os.path.join(folder, "lua"), 60)
        except Exception as error:  # noqa: BLE001
            return seed, "no end", str(error)[-300:], reasons
        if code and "instructions" in said:
            shutil.rmtree(folder)
            return seed, "", 0, reasons + [TOO_LONG]
        if code:
            return seed, f"NOT the same with {width} bits", said[:500], reasons
    shutil.rmtree(folder)
    return seed, "", len(program.functions) - len(without), reasons


def many(first, count, bits, work, jobs, quiet=False):
    """Runs them: (the mistakes, how many functions were compared, what was left to do and how often)."""
    objects = {width: test.build_objects(test.find_clang(), work, width) for width in bits}
    bad, compared, reasons = [], 0, collections.Counter()
    with concurrent.futures.ProcessPoolExecutor(jobs) as pool:
        jobs_ = [(seed, bits if len(bits) == 1 or seed % 2 else (64,), work, objects) for seed in range(first, first + count)]
        for seed, what, said, why in pool.map(run_one, jobs_):
            reasons.update(set(why))
            if what:
                if what != "left to do at the top":
                    bad.append((seed, what, said))
                    if not quiet:
                        print(f"--- {seed}: {what}\n{said}", flush=True)
            else:
                compared += said
    return bad, compared, reasons


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("first", type=int)
    parser.add_argument("count", type=int)
    parser.add_argument("--bits", choices=("64", "32", "both"), default="64", help="both: every program with 64, every other one with 32 as well")
    parser.add_argument("--jobs", type=int, default=4, help="4 without it")
    parser.add_argument("--keep")
    options = parser.parse_args()
    folder_ = os.path.abspath(options.keep or tempfile.mkdtemp(prefix="random-c-"))
    os.makedirs(folder_, exist_ok=True)
    bad_, compared_, reasons_ = many(options.first, options.count, {"64": (64,), "32": (32,), "both": (64, 32)}[options.bits], folder_, options.jobs)
    print(f"{options.count} programs, {options.bits} bits: {compared_} functions the same, {len(bad_)} programs wrong")
    for why_, times in reasons_.most_common(25):
        print(f"  left to do in {times}: {why_}")
    if not options.keep and not bad_:
        shutil.rmtree(folder_, ignore_errors=True)
    raise SystemExit(bool(bad_))
