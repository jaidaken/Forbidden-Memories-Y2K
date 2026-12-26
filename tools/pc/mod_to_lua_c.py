"""The C side of mod_to_lua.py: a mod's sources as clang reads them. Types, casts, what a macro came to and where a structure's fields
are come from clang (its AST as JSON and its record layouts, with build_mod.py's own flags), never from a parser of ours."""
from __future__ import annotations

import functools
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # an embeddable Python does not look there by itself
import build_mod  # noqa: E402

# The one AST is a 64-bit target's: only there is a pointer the game stores (G32, 4 bytes) another type than one of C's own.
TARGET = "x86_64-linux"


class Type:
    """k: int, float, void, ptr, array, func, rec, or unknown for one the tool has no rule for (`name` says which). w: bytes. s: signed. to: what it points to, or its elements. g32: a stored pointer."""
    __slots__ = ("k", "w", "s", "to", "n", "args", "variadic", "rec", "g32", "const", "name")

    def __init__(self, k, w=0, s=False, to=None, n=0, rec=None, name=""):
        self.k, self.w, self.s, self.to, self.n, self.rec, self.name = k, w, s, to, n, rec, name
        self.args, self.variadic, self.g32, self.const = [], False, False, False

    def copy(self):
        other = Type(self.k, self.w, self.s, self.to, self.n, self.rec, self.name)
        other.args, other.variadic, other.g32, other.const = self.args, self.variadic, self.g32, self.const
        return other

    @property
    def range(self):
        if self.k != "int":
            return None
        if self.name == "_Bool":
            return 0, 1
        bits = self.w * 8
        return (-(1 << bits - 1), (1 << bits - 1) - 1) if self.s else (0, (1 << bits) - 1)

    @property
    def unknown(self):
        """The name of a type in it that has no rule, or ""."""
        if self.k == "unknown":
            return self.name
        if self.k in ("ptr", "array") and self.to is not self:
            return self.to.unknown
        return next((one.unknown for one in (self.to, *self.args) if one.unknown), "") if self.k == "func" else ""

    @property
    def element(self):
        """An array's element after all its dimensions; anything else itself."""
        return self.to.element if self.k == "array" else self

    def size(self):
        if self.k == "array":
            return self.n * self.to.size()
        if self.k == "rec":
            return self.rec.size
        if self.k == "ptr":
            return 4 if self.g32 else 8
        return self.w


BASIC = {
    "void": ("void", 0, False), "_Bool": ("int", 1, False), "bool": ("int", 1, False), "char": ("int", 1, True),
    "signed char": ("int", 1, True), "unsigned char": ("int", 1, False), "short": ("int", 2, True),
    "unsigned short": ("int", 2, False), "int": ("int", 4, True), "unsigned int": ("int", 4, False),
    "__size_t": ("int", 8, False), "__ptrdiff_t": ("int", 8, True), "__signed_size_t": ("int", 8, True),  # as a newer clang calls them
    "unsigned": ("int", 4, False), "long": ("int", 8, True), "unsigned long": ("int", 8, False),
    "long long": ("int", 8, True), "unsigned long long": ("int", 8, False), "float": ("float", 4, True),
    "double": ("float", 8, True),
}
# What these say changes nothing that a script would see. Any other attribute is one the tool does not know.
HARMLESS = {"AlignedAttr", "PackedAttr", "UnusedAttr", "UsedAttr", "SectionAttr", "FormatAttr", "FormatArgAttr", "NoInlineAttr", "AlwaysInlineAttr", "ConstAttr",
            "PureAttr", "VisibilityAttr", "DeprecatedAttr", "UnavailableAttr", "WarnUnusedResultAttr", "NonNullAttr", "ReturnsNonNullAttr", "NoThrowAttr", "HotAttr",
            "ColdAttr", "AllocSizeAttr", "RestrictAttr", "FallThroughAttr", "BuiltinAttr", "MaxFieldAlignmentAttr", "NoStackProtectorAttr", "FlattenAttr",
            "LeafAttr", "NoEscapeAttr", "MinSizeAttr", "OptimizeNoneAttr", "AnyX86NoCallerSavedRegistersAttr"}
QUALIFIERS = {"const", "volatile", "restrict", "__restrict", "__ptr32", "__uptr", "__sptr", "__ptr64", "_Nonnull", "_Nullable"}
UNNAMED = r"\((?:unnamed|anonymous)\b.*?:\d+:\d+\)"
TOKEN = re.compile(UNNAMED + r"|\.\.\.|[A-Za-z_]\w*|\d+|[*()\[\],]")


def spot(text):
    """Where a record without a name is written, from what clang calls it: the one name it has in types, layouts and the AST."""
    found = re.search(r" at (.*):(\d+):(\d+)\)$", text)
    return f"{os.path.normcase(os.path.normpath(found[1]))}:{found[2]}:{found[3]}" if found else None


class Record:
    def __init__(self, key, name, union):
        self.key, self.name, self.union, self.fields, self.size, self.differing = key, name, union, [], 0, None
        self.known = False
        self.said = self.written = None  # what its definition says, by the meaning of its types and by their names; None while there is none
        self.nested = []  # the structures defined in it

    @property
    def differs(self):
        """Whether the 32-bit game has it laid out otherwise: asked only of what is in memory."""
        return self.differing() if self.differing else ""


class Field:
    __slots__ = ("name", "type", "bits", "offset", "first_bit", "rec")

    def __init__(self, rec, name, type_, bits):
        self.rec, self.name, self.type, self.bits, self.offset, self.first_bit = rec, name, type_, bits, 0, 0


def constant_of(data):
    """The number that clang says an expression is, under the casts it is in."""
    while data.get("kind") != "ConstantExpr" and len(data.get("inner", [])) == 1:
        data = data["inner"][0]
    return int(data["value"]) if data.get("kind") == "ConstantExpr" and "value" in data else None


class Node:
    __slots__ = ("kind", "d", "file", "line", "at", "end", "macro", "inner", "type", "range", "unit", "parent")

    def __repr__(self):
        return f"<{self.kind} {os.path.basename(self.file or '?')}:{self.line}>"


class Symbol:
    """A variable or a function."""

    def __init__(self, name, type_, kind, unit, own):
        self.name, self.type, self.kind, self.unit, self.own = name, type_, kind, unit, own
        self.function = None      # the function a local belongs to
        self.param = self.static = self.local = False
        self.node = self.init = self.body = None
        self.params, self.lua = [], name

    def __repr__(self):
        return f"<{self.kind} {self.name}>"


class Problem(Exception):
    pass


def run(command):
    done = subprocess.run(command, capture_output=True)
    if done.returncode:
        raise Problem(done.stderr.decode("utf-8", "replace").strip()[-4000:] or f"{command[0]} failed")
    return done.stdout


class Program:
    """Every .c of a mod."""

    def __init__(self, directory):
        self.directory = os.path.abspath(directory)
        self.sources = sorted(name for name in os.listdir(directory) if name.endswith(".c"))
        self.records, self.symbols, self.units, self.texts = [], {}, [], {}  # (records: those of a file as a whole, not of a function)
        self.signed_enums, self.strange = set(), []
        command, flags, _ = build_mod.compiler(TARGET)
        self.command = command + build_mod.target_flags(TARGET, flags)
        self.narrow = None
        try:
            command, flags, _ = build_mod.compiler("i386")
            if "clang" in os.path.basename(command[0]):
                self.narrow = command + build_mod.target_flags("i386", flags)
        except SystemExit:
            pass
        for name in self.sources:
            self.units.append(Unit(self, os.path.join(self.directory, name)))
        for unit in self.units:
            for name, symbol in unit.scope.items():
                if symbol.own and not symbol.static:
                    self.symbols[name] = symbol
        for unit in self.units:  # one that another .c of the mod defines
            for name, symbol in unit.scope.items():
                if not symbol.own and name in self.symbols:
                    if not alike(symbol.type, self.symbols[name].type, True):
                        self.strange.append((self.symbols[name].node, f"{name} is declared as another type in {unit.name}"))
                    unit.scope[name] = self.symbols[name]

    def text(self, path):
        if path not in self.texts:
            mine = self.ours(path)
            with open(os.path.join(self.directory, mine) if mine else path, "rb") as handle:
                self.texts[path] = handle.read()
        return self.texts[path]

    def ours(self, path):
        """The name of one of the mod's own files, or "". By bytes: clang writes a path as it is on the disk, whatever Python's locale is."""
        if not path:
            return ""
        folder, name = os.path.split(path.encode("utf-8", "surrogateescape"))
        mine = os.fsencode(self.directory)
        same = os.path.normcase(os.path.normpath(folder)) == os.path.normcase(os.path.normpath(mine))
        return os.fsdecode(name) if same else ""

    def is_ours(self, path):
        return bool(self.ours(path))

    def functions(self):
        return [one for unit in self.units for one in unit.functions]


class Unit:
    def __init__(self, program, path):
        self.program, self.path, self.name = program, path, os.path.basename(path)
        self.typedefs, self.scope, self.by_id, self.fields, self.enums = {}, {}, {}, {}, {}
        self.types, self.record_ids, self.positions, self.functions = {}, {}, {}, []
        self.tags, self.places, self.order = {}, {}, {}  # tag: Record, as the place that is read sees them; the key of each one's layout
        self.top, self.enum_types, self.enum_ids = [], {}, {}
        self.file = self.line = None
        command = program.command + ["-I", program.directory, "-w"]
        tree = json.loads(run(command + ["-fsyntax-only", "-Xclang", "-ast-dump=json", path]).decode("utf-8", "surrogateescape"))
        defined = run(command + ["-E", "-dM", path]).decode("utf-8", "replace")
        self.macros = dict(re.findall(r"^#define (\w+) (.*)$", defined, re.M))
        self.calls = set(re.findall(r"^#define (\w+)\(", defined, re.M))
        layouts = self.layouts(command)
        self.narrow_layouts = None
        self.count_records(tree, {})
        self.whole = []  # the structures of the file as a whole
        self.pending = []
        for declaration in tree.get("inner", []):
            self.declaration(declaration, True)
        self.join()
        for id_, inner in self.pending:
            self.record_fields(id_, inner)
        self.lay_out(layouts)
        for symbol in list(self.scope.values()):  # the types may name what comes later
            self.finish(symbol, symbol.node)
        self.lay_out(layouts)  # the structures that functions declare inside

    # --- places --------------------------------------------------------
    #
    # clang writes a place's file and line only where they are not the last one's, so every place is looked at, in order.

    def place(self, where):
        if not where:
            return None
        if "spellingLoc" in where:
            self.place(where["spellingLoc"])
            return self.place(where["expansionLoc"])
        if "offset" not in where:
            return None
        self.file, self.line = where.get("file", self.file), where.get("line", self.line)
        return self.file, self.line, where["offset"], where.get("tokLen", 0), where.get("col", 0)

    def node(self, data, parent=None):
        """The tree of a declaration of the mod's own."""
        if data.get("kind") == "PredefinedExpr" and data.get("inner", [{}])[0].get("kind") == "StringLiteral":
            data = dict(data["inner"][0], range=data["range"])  # __func__: the text it is
        node = Node()
        node.kind, node.d, node.unit, node.parent, node.type, node.range = data.get("kind"), data, self, parent, None, None
        self.place(data.get("loc"))
        area = data.get("range", {})
        begin, end = self.place(area.get("begin")), self.place(area.get("end"))
        node.file, node.line, node.at = begin[:3] if begin else (None, 0, 0)
        node.end = end[2] + end[3] if end else node.at
        node.macro = ""
        first, last = area.get("begin", {}).get("expansionLoc"), area.get("end", {}).get("expansionLoc")
        if first and last and begin[2] == end[2] and not area["begin"].get("isMacroArgExpansion"):
            name = self.program.text(node.file)[node.at:node.at + begin[3]].decode("utf-8", "replace")
            node.macro = name if name in self.macros and name not in self.calls else ""
        # An array's initialiser with holes comes as what fills it, then what is given, the holes in their places.
        filled = [self.node(one, node) for one in data.get("array_filler", [])]
        node.inner = [one for one in filled[1:] + [self.node(one, node) for one in data.get("inner", [])] if not (one.kind or "").endswith("Comment")]
        return node

    def skim(self, data):
        """The places of what is not the mod's, only to keep count."""
        self.place(data.get("loc"))
        area = data.get("range")
        if area:
            self.place(area.get("begin"))
            self.place(area.get("end"))
        for one in (*data.get("array_filler", ()), *data.get("inner", ())):
            self.skim(one)

    # --- declarations ---------------------------------------------------

    def declaration(self, data, top):
        kind = data.get("kind")
        file, line = self.file, self.line
        where = self.place(data.get("loc")) or (self.file, self.line, 0, 0, 0)
        ours = self.program.is_ours(where[0])
        self.file, self.line = file, line
        if kind in ("FunctionDecl", "VarDecl"):
            name, body = data["name"], None
            node = self.node(data) if ours else self.skim(data)
            if ours:
                body = next((one for one in node.inner if one.kind == "CompoundStmt"), None) if kind == "FunctionDecl" else None
            defined = ours and (body is not None if kind == "FunctionDecl" else data.get("storageClass") != "extern" or "init" in data)
            symbol = self.scope.get(name)
            if symbol is None:
                symbol = self.scope[name] = Symbol(name, None, "function" if kind == "FunctionDecl" else "variable", self, False)
                symbol.type = data["type"]["qualType"]
            if data.get("storageClass") == "static":
                symbol.static = True
            if defined:
                symbol.own, symbol.node, symbol.body, symbol.type = True, node, body, data["type"]["qualType"]
                if "init" in data:
                    symbol.init = next((one for one in node.inner if not one.kind.endswith("Attr")), None)
                if body is not None:
                    self.functions.append(symbol)
            elif not symbol.own:
                symbol.type = data["type"]["qualType"]
            if ours:
                self.top.append(node)
            return
        inner = data.get("inner", [])
        if kind == "TypedefDecl":
            self.new_names(top)
            self.typedefs[data["name"]] = data["type"]["qualType"]
            record = next((one["decl"]["id"] for one in self.type_nodes(inner) if one.get("kind") == "RecordType" and "decl" in one), None)
            if record and "*" not in data["type"]["qualType"] and "[" not in data["type"]["qualType"] and "(" not in \
                    data["type"]["qualType"].replace("(unnamed", "").replace("(anonymous", ""):
                self.typedefs[data["name"]] = ("record", record)
                if record in self.record_ids:
                    self.record_ids[record].name = self.record_ids[record].name or data["name"]
            enum = next((one["decl"]["id"] for one in self.type_nodes(inner) if one.get("kind") == "EnumType" and "decl" in one), None)
            if enum in self.enum_ids and re.fullmatch(r"(enum )?\w+", data["type"]["qualType"]):
                self.typedefs[data["name"]] = ("enum", self.enum_ids[enum])
        elif kind == "RecordDecl":
            self.record(data, where, top)
            return
        elif kind == "EnumDecl":
            self.new_names(top)
            value = -1
            key = spot(f" at {where[0]}:{where[1]}:{where[4]})")
            if "name" in data:
                self.tags["enum " + data["name"]] = key = self.enum_ids.get(data.get("previousDecl"), key)
            self.enum_ids[data["id"]] = key
            fixed = data.get("fixedUnderlyingType")
            if fixed:
                self.enum_types[key] = fixed["qualType"]
            for one in inner:
                if one.get("kind") == "EnumConstantDecl":
                    given = [c for c in one.get("inner", []) if not c.get("kind", "").endswith(("Comment", "Attr"))]
                    found = constant_of(given[0]) if given else value + 1
                    if found is None:
                        self.program.strange.append((self.node(one), f"what the constant {one.get('name')} is"))
                    value = found or 0
                    self.enums[one["id"]] = (one["name"], value)
                    if value < 0:
                        self.program.signed_enums.add(key)
        elif ours and kind not in ("StaticAssertDecl", "EmptyDecl", "PragmaCommentDecl"):
            node = self.node(data)
            self.program.strange.append((node, f"no rule for {kind}"))
            return
        self.skim(data)

    def type_nodes(self, inner):
        for one in inner:
            yield one
            yield from self.type_nodes(one.get("inner", []))

    def new_names(self, top):
        """Before a name for a type is taken in: inside a function it is that block's alone, and what a text meant until now may be another type."""
        if not top:
            self.types = {}

    def block(self, make):
        """What `make` does, with the names for types that are declared in it gone after it."""
        kept = self.types, self.tags, self.typedefs, self.enum_types
        self.tags, self.typedefs, self.enum_types = dict(self.tags), dict(self.typedefs), dict(self.enum_types)
        make()
        self.types, self.tags, self.typedefs, self.enum_types = kept

    def count_records(self, data, seen):
        """The how-manieth structure of its tag each definition is, in the order that clang finishes them: its layouts have only the tag."""
        for one in data.get("inner", ()):
            self.count_records(one, seen)
        if data.get("kind") == "RecordDecl" and data.get("completeDefinition") and "name" in data:
            seen[data["name"]] = seen.get(data["name"], 0) + 1
            self.order[data["id"]] = data["name"], seen[data["name"]] - 1

    def meaning(self, text):
        """A type's text with what its names stand for: the same for two files that say the same. What a pointer is to goes by its name alone: it may be
        defined further down in one of them (record_fields looks whether it is the same)."""
        if "*" in text:
            return text
        def word(found):
            name = found[0]
            if name.startswith("("):
                record = self.positions.get(spot(name))
                return str(record.said) if record else name
            target = self.typedefs.get(name)
            if isinstance(target, tuple):
                record = self.record_ids.get(target[1]) if target[0] == "record" else None
                return f"{name}={record.said if record else target}"
            return f"{name}={self.meaning(target)}" if target and target != name else name
        def tagged(found):
            record = self.tags.get(found[2])
            return f"{found[1]} {{{found[2]}={record.said if record else None}}}"
        return re.sub(UNNAMED + r"|(?<![{=\w])[A-Za-z_]\w*(?![=\w])", word, re.sub(r"\b(struct|union) (\w+)", tagged, text))

    def record(self, data, where, top):
        self.new_names(top)
        tag = data.get("name") or ""
        place = spot(f" at {where[0]}:{where[1]}:{where[4]})")
        whole = data.get("completeDefinition")
        record = self.record_ids.get(data.get("previousDecl"))
        if record is None:
            record = Record(place, tag, data.get("tagUsed") == "union")
            if top:
                self.whole.append(record)
        self.place(data.get("loc"))
        area = data.get("range", {})
        self.place(area.get("begin"))
        self.place(area.get("end"))
        self.record_ids[data["id"]] = self.positions[place] = record
        if tag:
            self.tags[tag] = record
        fields = []
        for one in data.get("inner", []):
            if one.get("kind") == "RecordDecl":
                file, line = self.file, self.line
                inside = self.place(one.get("loc")) or where
                self.file, self.line = file, line
                self.record(one, inside, top)
                record.nested.append(self.record_ids[one["id"]])
            elif one.get("kind") == "EnumDecl":
                self.declaration(one, top)
            else:
                if one.get("kind") == "FieldDecl":
                    fields.append(one)
                self.skim(one)
        if whole:
            record.said, record.written = (" ".join([data["tagUsed"], tag, *(
                f"{one.get('name')}:{told(one['type']['qualType'])}:{next((c['value'] for c in one.get('inner', []) if 'value' in c), '') if one.get('isBitfield') else ''};"
                for one in fields)]) for told in (self.meaning, str))
            self.places[place] = self.order.get(data["id"], (place, 0))
            self.pending.append((data["id"], fields))

    def join(self):
        """One structure for all the files that define it alike or take it from one header. Two that have only their name in common stay two."""
        known = list(self.program.records)
        for mine in self.whole:
            if any(mine is one for one in self.record_ids.values()):
                same = [one for one in known if one.name == mine.name and one.union == mine.union]
                found = [one for one in same if mine.said and (one.said == mine.said and mine.name or one.key == mine.key and one.written == mine.written)] or \
                    [one for one in same if mine.name and not (one.said and mine.said)]  # one of them only names it
                if len(found) == 1 or found and mine.said:
                    self.stand_for(mine, found[0])
                else:
                    self.program.records.append(mine)

    def stand_for(self, mine, other):
        for table in (self.record_ids, self.positions, self.tags):
            for key, one in table.items():
                if one is mine:
                    table[key] = other
        if mine.said and not other.said:
            other.said, other.written, other.key, other.nested = mine.said, mine.written, mine.key, mine.nested
            return
        for one, its in zip(mine.nested, other.nested):
            self.stand_for(one, its)

    def record_fields(self, id_, inner):
        record = self.record_ids[id_]
        fresh = not record.fields
        for index, one in enumerate(inner):
            bits = next((int(c["value"]) for c in one.get("inner", []) if "value" in c), 0) if one.get("isBitfield") else 0
            type_ = self.type_of(one["type"]["qualType"])
            if fresh:
                record.fields.append(Field(record, one.get("name", ""), type_, bits))
            elif not alike(record.fields[index].type, type_):
                self.program.strange.append((self.node(one), f"{record.name} is defined twice, and {one.get('name')} is not the same in both"))
            self.fields[one["id"]] = record.fields[index]

    def finish(self, symbol, node):
        if isinstance(symbol.type, str):
            symbol.type = self.type_of(symbol.type)
        if node is None or symbol.kind != "function" or symbol.body is None or node is not symbol.node:
            if symbol.kind == "variable" and symbol.node is node and node is not None:
                self.typed(node, None)
            return
        for one in node.inner:
            if one.kind == "ParmVarDecl":
                param = Symbol(one.d.get("name", ""), self.type_of(one.d["type"]["qualType"]), "variable", self, True)
                param.param = param.local = True
                param.function, param.node = symbol, one
                self.by_id[one.d["id"]] = param
                symbol.params.append(param)
        self.typed(symbol.body, symbol)

    def typed(self, node, function):
        """Types for every expression, and a symbol for every local."""
        if node.kind == "VarDecl" and function:
            local = Symbol(node.d["name"], self.type_of(node.d["type"]["qualType"]), "variable", self, True)
            local.function, local.node = function, node
            local.static, local.local = node.d.get("storageClass") == "static", node.d.get("storageClass") != "static"
            if node.d.get("storageClass") == "extern":
                local = self.scope.get(local.name) or local
                local.own = local.own and local.function is None
            if "init" in node.d:
                local.init = next((one for one in node.inner if not one.kind.endswith("Attr")), None)
            self.by_id[node.d["id"]] = local
        elif node.kind in ("TypedefDecl", "RecordDecl", "EnumDecl") and function:
            self.pending, self.file, self.line = [], node.file, node.line
            self.declaration(node.d, False)
            for id_, inner in self.pending:
                self.record_fields(id_, inner)
            return
        given = node.d.get("type")
        if given and node.kind != "FunctionDecl":
            node.type = self.type_of(given["qualType"])
        if node.kind in ("CompoundStmt", "ForStmt"):
            self.block(lambda: [self.typed(one, function) for one in node.inner])
            return
        for one in node.inner:
            self.typed(one, function)

    def symbol(self, node):
        """What a DeclRefExpr names: a Symbol, or an enumerator's (name, value)."""
        data = node.d["referencedDecl"]
        if data["id"] in self.enums:
            return self.enums[data["id"]]
        if data["id"] in self.by_id:
            return self.by_id[data["id"]]
        if data["name"] not in self.scope:
            self.scope[data["name"]] = Symbol(data["name"], self.type_of(data["type"]["qualType"]),
                                              "function" if data["kind"] == "FunctionDecl" else "variable", self, False)
        return self.scope[data["name"]]

    # --- types ------------------------------------------------------------

    def type_of(self, text):
        found = self.types.get(text)
        if found is None:
            self.types[text] = found = self.parse_type(text)
        return found

    def named(self, name, position):
        if name in BASIC:
            kind, width, signed = BASIC[name]
            return Type(kind, width, signed, name="_Bool" if name == "bool" else name)
        target = self.typedefs.get(name)
        if name in ("__builtin_va_list", "va_list", "builtin fn type"):
            return Type("void", name=name)
        if isinstance(target, tuple) and target[0] == "enum":
            return self.named("enum", target[1])
        if isinstance(target, tuple):
            record = self.record_ids.get(target[1])
            if record is not None:
                record.name = record.name or name
                return Type("rec", rec=record)
        if target:
            return self.type_of(target)
        if name.startswith("enum"):
            key = position or self.tags.get(name, name)
            if key in self.enum_types:
                return self.type_of(self.enum_types[key])
            return Type("int", 4, key in self.program.signed_enums, name="enum")
        if not re.match(r"(struct|union)\b", name) and name not in self.tags and position is None:
            return Type("unknown", name=name)
        tag = re.sub(r"^(struct|union) ", "", name)
        record = self.positions.get(position) if position else self.tags.get(tag)
        if record is None:
            record = self.tags[tag] = Record(tag, tag, name.startswith("union"))
        return Type("rec", rec=record)

    def parse_type(self, text):
        tokens, at = TOKEN.findall(text), 0
        words, const, position = [], False, None
        while at < len(tokens) and (re.match(r"[A-Za-z_]", tokens[at]) or tokens[at].startswith(("(unnamed", "(anonymous"))):
            if tokens[at] == "const":
                const = True
            elif tokens[at].startswith("("):
                position = spot(tokens[at])
            elif tokens[at] not in QUALIFIERS:
                words.append(tokens[at])
            at += 1
        base = self.named(" ".join(words), position).copy()
        base.const = base.const or const
        found, at = self.declarator(tokens, at, base)
        return found

    def declarator(self, tokens, at, base):
        """The abstract declarator from `at` on, around `base`: (type, where it ended)."""
        while at < len(tokens) and tokens[at] == "*":
            base = Type("ptr", 8, to=base)
            at += 1
            while at < len(tokens) and tokens[at] in QUALIFIERS:
                base.g32 = base.g32 or tokens[at] == "__ptr32"
                base.const = base.const or tokens[at] == "const"
                at += 1
        inside = None
        if at < len(tokens) and tokens[at] == "(" and at + 1 < len(tokens) and tokens[at + 1] in ("*", "(", "["):
            depth, inside = 0, at + 1
            while True:
                depth += (tokens[at] == "(") - (tokens[at] == ")")
                at += 1
                if not depth:
                    break
        dimensions = []
        while at < len(tokens) and tokens[at] in ("[", "("):
            if tokens[at] == "[":
                number = int(tokens[at + 1]) if tokens[at + 1].isdigit() else 0
                if tokens[at + 1] != "]" and not tokens[at + 1].isdigit():
                    while tokens[at] != "]":
                        at += 1
                    dimensions.append(None)
                    at += 1
                    continue
                dimensions.append(number)
                at += 3 if tokens[at + 1] != "]" else 2
                continue
            function, at = Type("func", to=base), at + 1
            while tokens[at] != ")":
                if tokens[at] == ",":
                    at += 1
                    continue
                if tokens[at] == "...":
                    function.variadic, at = True, at + 1
                    continue
                words, const, position = [], False, None
                while re.match(r"[A-Za-z_]", tokens[at]) or tokens[at].startswith(("(unnamed", "(anonymous")):
                    if tokens[at] == "const":
                        const = True
                    elif tokens[at].startswith("("):
                        position = spot(tokens[at])
                    elif tokens[at] not in QUALIFIERS:
                        words.append(tokens[at])
                    at += 1
                one = self.named(" ".join(words), position).copy()
                one.const = one.const or const
                one, at = self.declarator(tokens, at, one)
                if one.k != "void":
                    function.args.append(one)
            base, at = function, at + 1
        for number in reversed(dimensions):
            base = Type("array", to=base, n=number) if number is not None else Type("unknown", name="an array whose size is worked out as it runs")
        if inside is not None:
            base, _ = self.declarator(tokens, inside, base)
        return base, at

    # --- layouts ----------------------------------------------------------

    def layouts(self, command):
        """Each record's size and its fields' places, in order: {(tag or place, the how-manieth of that tag): (size, [(offset, first bit)])}."""
        try:
            text = run(command + ["-fsyntax-only", "-Xclang", "-fdump-record-layouts-complete", self.path]).decode("utf-8", "replace")
        except Problem:
            return None
        found, seen = {}, {}
        for block in text.split("*** Dumping AST Record Layout")[1:]:
            lines = [re.match(r"^\s*(?:(\d+)(?::(\d+|-)(?:-\d+)?)?)? \|( +)(.*)$", line) for line in block.splitlines()]
            lines = [line for line in lines if line]
            if not lines:
                continue
            head = lines[0][4]
            key = spot(head) or re.sub(r"^(struct|union) ", "", head)
            size = re.search(r"sizeof=(\d+)", block)
            fields = [(int(line[1]), int(line[2]) if (line[2] or "-") != "-" else 0) for line in lines[1:]
                      if line[1] is not None and len(line[3]) == 3]
            found[key, seen.get(key, 0)] = (int(size[1]) if size else 0, fields)
            seen[key] = seen.get(key, 0) + 1
        return found

    def differs(self, key, wide):
        if self.program.narrow is None:
            return ""
        if self.narrow_layouts is None:
            self.narrow_layouts = self.layouts(self.program.narrow + ["-I", self.program.directory, "-w"]) or {}
        narrow = self.narrow_layouts.get(key)
        return "its layout is another in the 32-bit game" if narrow is not None and narrow != wide else ""

    def lay_out(self, wide):
        for position, record in list(self.positions.items()):
            key = self.places.get(position)
            if record.known or key not in (wide or {}):
                continue
            record.size, places = wide[key]
            if len(places) != len(record.fields):
                continue
            record.known = True
            for field, (offset, bit) in zip(record.fields, places):
                field.offset, field.first_bit = offset, bit
            record.differing = functools.lru_cache(maxsize=None)(functools.partial(self.differs, key, wide[key]))


def alike(a, b, loose=False):
    """Whether two files mean one type; loose: the one that is declared may leave out the size of an array or a function's parameters."""
    if a is b:
        return True
    if loose and a.k == b.k and (a.k == "array" and not a.n or a.k == "func" and not a.args):
        return alike(a.to, b.to)
    if (a.k, a.w, a.s, a.n, a.rec, a.g32, a.variadic, len(a.args)) != (b.k, b.w, b.s, b.n, b.rec, b.g32, b.variadic, len(b.args)):
        return False
    return (a.to is b.to or a.to is not None and b.to is not None and alike(a.to, b.to)) and all(alike(x, y) for x, y in zip(a.args, b.args))


# --- the source's comments --------------------------------------------------

LEXEME = re.compile(rb"/\*.*?\*/|//(?:\\\r?\n|[^\n])*|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)


class Comment:
    __slots__ = ("at", "end", "line", "own_line", "lines")


def comments(text):
    """Every comment of a source: where it is, whether it has its line to itself, and what it says."""
    found = []
    for one in LEXEME.finditer(text):
        if not one[0].startswith((b"/*", b"//")):
            continue
        comment = Comment()
        comment.at, comment.end = one.start(), one.end()
        comment.line = text.count(b"\n", 0, one.start()) + 1
        comment.own_line = not text[text.rfind(b"\n", 0, one.start()) + 1:one.start()].strip()
        said = one[0].decode("utf-8", "replace").replace("\r", "")
        said = said[2:-2] if said.startswith("/*") else said[2:]
        lines = [re.sub(r"^\s*\*( |$)", "", line).rstrip() if i else line.strip() for i, line in enumerate(said.split("\n"))]
        starless = [line for line in lines[1:] if line.strip()]  # one written without a column of stars: without its indent
        if starless and not re.search(r"\n\s*\*", said):
            edge = min(len(line) - len(line.lstrip()) for line in starless)
            lines[1:] = [line[edge:] for line in lines[1:]]
        while lines and not lines[-1].strip():
            lines.pop()
        while lines and not lines[0].strip():
            lines.pop(0)
        comment.lines = lines
        found.append(comment)
    return found


def code_lines(text):
    """The numbers of the lines with C on them: not blank, not a comment, not a directive."""
    bare = LEXEME.sub(lambda one: re.sub(rb"[^\n]", b" ", one[0]) if one[0][:1] == b"/" else one[0], text)
    lines, found, directive = bare.split(b"\n"), set(), False
    for number, line in enumerate(lines, 1):
        stripped = line.strip()
        if directive or stripped.startswith(b"#"):
            directive = stripped.endswith(b"\\")
        elif stripped:
            found.add(number)
    return found
