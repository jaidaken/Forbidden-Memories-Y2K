"""Whether Lua 5.4 would load a script, for mod_to_lua.py: a modder's machine has no Lua. Its grammar, its rules for goto, <const>, `...` and
break, its 200 locals and 255 upvalues of a function, and one thing Lua finds out only as it runs: a global name that nothing defines.
test_mod_to_lua.py holds it against the port's own Lua."""
import re

LEXEME = re.compile(r"""
    (?P<space>\s+)
  | (?P<comment>--(?:\[(?P<c>=*)\[.*?\](?P=c)\]|(?!\[=*\[)[^\n]*))
  | (?P<long>\[(?P<l>=*)\[.*?\](?P=l)\])
  | (?P<string>"(?:\\(?:z\s*|\r\n|[\s\S])|[^"\\\n])*"|'(?:\\(?:z\s*|\r\n|[\s\S])|[^'\\\n])*')
  | (?P<number>0[xX](?:[0-9a-fA-F]*\.?[0-9a-fA-F]*)(?:[pP][+-]?\d+)?|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)
  | (?P<name>[A-Za-z_]\w*)
  | (?P<sign>\.\.\.|<<|>>|//|==|~=|<=|>=|::|\.\.|[-+*/%^\#&~|<>=(){}\[\];:,.])
""", re.X | re.S | re.A)
ESCAPE = re.compile(r"\\(?:[abfnrtv\\\"'\n\r]|x[0-9a-fA-F]{2}|z\s*|\d{1,3}|u\{[0-9a-fA-F]+\})")
KEYWORDS = set("and break do else elseif end false for function goto if in local nil not or repeat return then true until while".split())
BINARY = {"or": (1, 1), "and": (2, 2), **dict.fromkeys(("<", ">", "<=", ">=", "~=", "=="), (3, 3)), "|": (4, 4), "~": (5, 5), "&": (6, 6), "<<": (7, 7), ">>": (7, 7),
          "..": (9, 8), "+": (10, 10), "-": (10, 10), **dict.fromkeys(("*", "/", "//", "%"), (11, 11)), "^": (14, 13)}
UNARY = 12
MOST_LOCALS, MOST_UPVALUES, DEEPEST = 200, 255, 190


class LuaError(Exception):
    def __init__(self, line, why):
        super().__init__(f"line {line}: {why}")
        self.line, self.why = line, why


class Function:
    def __init__(self, above, variadic):
        self.above, self.variadic, self.locals, self.upvalues, self.blocks = above, variadic, [], set(), []


class Block:
    def __init__(self, first, loop):
        self.first, self.loop, self.labels, self.gotos = first, loop, {}, []


class Script:
    """The parser. `read` and `defined`: the global names and the first lines they stand on."""

    def __init__(self, text):
        self.tokens, at, line = [], 0, 1
        while at < len(text):
            found = LEXEME.match(text, at)
            if not found:
                raise LuaError(line, f"{text[at:at + 12]!r} is no Lua")
            kind, word = found.lastgroup, found[0]
            if kind in ("c", "l"):
                kind = "comment" if word.startswith("--") else "long"
            if kind == "string":
                rest = ESCAPE.sub("", word[1:-1])
                if "\\" in rest:
                    raise LuaError(line, "an escape in a text that Lua does not know")
                for number in re.findall(r"\\(\d{1,3})", re.sub(r"\\\\", "", word)):
                    if int(number) > 255:
                        raise LuaError(line, "a byte over 255 in a text")
            if kind == "number" and re.match(r"\w", text[found.end():found.end() + 1]) or kind == "number" and word in ("0x", "0X"):
                raise LuaError(line, f"{word} is no number")
            if kind not in ("space", "comment"):
                self.tokens.append(("string" if kind == "long" else word if kind == "sign" or word in KEYWORDS and kind == "name" else kind, word, line))
            line += word.count("\n")
            at = found.end()
        self.tokens.append(("<eof>", "<eof>", line))
        self.at, self.deep, self.read, self.defined = 0, 0, {}, {}
        self.function = Function(None, True)
        self.block(None)
        if self.kind != "<eof>":
            self.fail(f"'<eof>' expected near '{self.word}'")

    # --- tokens

    @property
    def kind(self):
        return self.tokens[self.at][0]

    @property
    def word(self):
        return self.tokens[self.at][1]

    @property
    def line(self):
        return self.tokens[self.at][2]

    def fail(self, why, line=None):
        raise LuaError(line or self.line, why)

    def took(self, kind):
        if self.kind != kind:
            return False
        self.at += 1
        return True

    def expect(self, kind):
        word = self.word
        if not self.took(kind):
            self.fail(f"'{kind}' expected near '{self.word}'")
        return word

    # --- names

    def declare(self, name, constant=False):
        self.function.locals.append((name, constant))
        if len(self.function.locals) > MOST_LOCALS:
            self.fail("more than 200 local variables in a function")

    def find(self, name, write=False):
        """Marks a name's use: a local, an upvalue or a global."""
        here, passed = self.function, []
        while here is not None:
            for index in range(len(here.locals) - 1, -1, -1):
                if here.locals[index][0] == name:
                    if write and here.locals[index][1]:
                        self.fail(f"attempt to assign to const variable '{name}'")
                    for one in passed:
                        one.upvalues.add((id(here), index))
                        if len(one.upvalues) > MOST_UPVALUES:
                            self.fail("more than 255 upvalues in a function")
                    return
            passed.append(here)
            here = here.above
        for one in passed[:-1]:
            one.upvalues.add("_ENV")
        (self.defined if write else self.read).setdefault(name, self.line)

    # --- blocks

    def block(self, loop, prepare=None, until=False):
        function = self.function
        block = Block(len(function.locals), loop)
        function.blocks.append(block)
        if prepare:
            prepare()
        while self.kind not in ("<eof>", "end", "else", "elseif", "until"):
            if self.kind == "return":
                self.at += 1
                if self.kind not in ("<eof>", "end", "else", "elseif", "until", ";"):
                    self.expressions()
                self.took(";")
                break
            self.statement()
        if until:
            self.expect("until")
            self.expression()
        function.blocks.pop()
        for name, line, level in block.gotos:  # what this block has no label for
            if not function.blocks:
                self.fail("break outside a loop" if name == "break" else f"no visible label '{name}' for goto", line)
            above = function.blocks[-1]
            if name in above.labels:  # one that stands before the block
                continue
            above.gotos.append((name, line, min(level, block.first)))
        del function.locals[block.first:]

    def label(self, name, line):
        function, block = self.function, self.function.blocks[-1]
        if any(name in one.labels for one in function.blocks):
            self.fail(f"label '{name}' already defined", line)
        while self.kind == ";" or self.kind == "::":  # other labels behind it
            if self.took(";"):
                continue
            self.at += 1
            other, where = self.expect("name"), self.line
            self.expect("::")
            block.labels[name] = None
            self.label(other, where)
        last = self.kind in ("<eof>", "end", "else", "elseif")
        level = block.first if last else len(function.locals)
        block.labels[name] = level
        left = []
        for goto in block.gotos:
            if goto[0] != name:
                left.append(goto)
            elif goto[2] < level:
                self.fail(f"<goto {name}> jumps into the scope of local '{function.locals[goto[2]][0]}'", goto[1])
        block.gotos = left

    def statement(self):
        self.deep += 1
        if self.deep > DEEPEST:
            self.fail("too many blocks inside one another")
        kind, line = self.kind, self.line
        if self.took(";"):
            pass
        elif self.took("if"):
            self.expression()
            self.expect("then")
            self.block(None)
            while self.took("elseif"):
                self.expression()
                self.expect("then")
                self.block(None)
            if self.took("else"):
                self.block(None)
            self.closing("end", "if", line)
        elif self.took("while"):
            self.expression()
            self.expect("do")
            self.looped(lambda: self.block(True))
            self.closing("end", "while", line)
        elif self.took("do"):
            self.block(None)
            self.closing("end", "do", line)
        elif self.took("for"):
            names = [self.expect("name")]
            counts = self.took("=")
            if counts:
                self.expression()
                self.expect(",")
                self.expression()
                if self.took(","):
                    self.expression()
            else:
                while self.took(","):
                    names.append(self.expect("name"))
                self.expect("in")
                self.expressions()
            self.expect("do")
            hidden = ["(for state)"] * (3 if counts else 4)
            self.looped(lambda: self.block(True, lambda: [self.declare(name) for name in hidden + names]))
            self.closing("end", "for", line)
        elif self.took("repeat"):
            self.looped(lambda: self.block(True, until=True))
        elif self.took("function"):
            name = self.expect("name")
            method, plain = False, True
            while self.kind in (".", ":"):
                plain = False
                method = self.kind == ":"
                self.at += 1
                self.expect("name")
                if method:
                    break
            self.find(name, plain)
            self.body(line, method)
        elif self.took("local"):
            if self.took("function"):
                self.declare(self.expect("name"))
                self.body(line, False)
            else:
                names = []
                while True:
                    name, constant = self.expect("name"), False
                    if self.took("<"):
                        kind_of = self.expect("name")
                        if kind_of not in ("const", "close"):
                            self.fail(f"unknown attribute '{kind_of}'")
                        constant = True
                        self.expect(">")
                    names.append((name, constant))
                    if not self.took(","):
                        break
                if self.took("="):
                    self.expressions()
                for one in names:
                    self.declare(*one)
        elif self.took("::"):
            name = self.expect("name")
            self.expect("::")
            self.label(name, line)
        elif self.took("break"):
            self.jump("break", line)
        elif self.took("goto"):
            self.jump(self.expect("name"), line)
        else:
            target = self.suffixed()
            if self.kind in ("=", ","):
                targets = [target]
                while self.took(","):
                    targets.append(self.suffixed())
                if any(one == "call" for one in targets):
                    self.fail("syntax error: a call is assigned to")
                self.expect("=")
                self.expressions()
                for one in targets:
                    if isinstance(one, tuple):
                        self.find(one[1], True)
            elif target != "call":
                self.fail(f"syntax error near '{self.word}': no statement", line if kind == "name" else None)
        self.deep -= 1

    def closing(self, kind, opened, line):
        if self.kind != kind:
            self.fail(f"'{kind}' expected (to close '{opened}' at line {line}) near '{self.word}'")
        self.at += 1

    def looped(self, make):
        """A loop's block; the breaks in it end there."""
        make()
        block = self.function.blocks[-1]
        block.gotos = [one for one in block.gotos if one[0] != "break"]

    def jump(self, name, line):
        function = self.function
        if name != "break" and any(name in block.labels and block.labels[name] is not None for block in function.blocks):
            return  # back to one that is there
        function.blocks[-1].gotos.append((name, line, len(function.locals)))

    def body(self, line, method):
        self.function = Function(self.function, False)
        names = ["self"] if method else []
        self.expect("(")
        more = self.kind != ")"
        while more:
            if self.took("..."):
                self.function.variadic = True
                break
            names.append(self.expect("name"))
            more = self.took(",")
        self.expect(")")
        self.block(None, lambda: [self.declare(name) for name in names])
        self.closing("end", "function", line)
        self.function = self.function.above

    # --- expressions

    def expressions(self):
        self.expression()
        while self.took(","):
            self.expression()

    def expression(self, limit=0):
        self.deep += 1
        if self.deep > DEEPEST:
            self.fail("an expression with too many parts inside one another")
        if self.kind in ("not", "-", "~", "#"):
            self.at += 1
            self.expression(UNARY)
        elif self.kind in ("number", "string", "nil", "true", "false"):
            self.at += 1
        elif self.kind == "...":
            if not self.function.variadic:
                self.fail("cannot use '...' outside a vararg function")
            self.at += 1
        elif self.kind == "{":
            self.table()
        elif self.kind == "function":
            line = self.line
            self.at += 1
            self.body(line, False)
        else:
            self.read_of(self.suffixed())
        while self.kind in BINARY and BINARY[self.kind][0] > limit:
            right = BINARY[self.kind][1]
            self.at += 1
            self.expression(right)
        self.deep -= 1

    def table(self):
        self.expect("{")
        while self.kind != "}":
            if self.took("["):
                self.expression()
                self.expect("]")
                self.expect("=")
            elif self.kind == "name" and self.tokens[self.at + 1][0] == "=":
                self.at += 2
            self.expression()
            if not (self.took(",") or self.took(";")):
                break
        self.expect("}")

    def read_of(self, found):
        if isinstance(found, tuple):
            self.find(found[1])

    def suffixed(self):
        """A name with what stands behind it: ("name", it) for it alone, "place" or "call"."""
        if self.kind == "name":
            found = ("name", self.word)
            self.at += 1
        elif self.took("("):
            self.expression()
            self.expect(")")
            found = "value"
        else:
            self.fail(f"unexpected symbol near '{self.word}'")
        while True:
            if self.took("."):
                self.read_of(found)
                self.expect("name")
                found = "place"
            elif self.took("["):
                self.read_of(found)
                self.expression()
                self.expect("]")
                found = "place"
            elif self.kind in ("(", "string", "{", ":"):
                self.read_of(found)
                if self.took(":"):
                    self.expect("name")
                if self.took("("):
                    if self.kind != ")":
                        self.expressions()
                    self.expect(")")
                elif self.kind == "{":
                    self.table()
                else:
                    self.expect("string")
                found = "call"
            else:
                return found


STANDARD = set("yfm game assert error ipairs pairs next math string table utf8 coroutine pcall xpcall print select tonumber tostring type rawequal rawget rawlen rawset "
               "setmetatable getmetatable _G _VERSION load warn collectgarbage".split())


def problems(text):
    """(the line, what is wrong, the name if it is one that nothing defines) of each thing that keeps a script from running."""
    try:
        script = Script(text)
    except LuaError as error:
        return [(error.line, error.why, "")]
    return [(line, f"nothing defines the name '{name}'", name) for line, name in
            sorted((line, name) for name, line in script.read.items() if name not in script.defined and name not in STANDARD)]
