#!/usr/bin/env python3
"""
Authoritative per-module CMakeLists generator for the Source Engine fork.

Sources:
  * normal modules  -> the module's own wscript `source` list (module-relative,
    references ../game/shared, ../public, ../common correctly).  This is what
    waf actually builds for that module.
  * vpc modules     -> game/client, game/server: file list from
    compile_commands.json (they are pulled from .vpc files, not wscript).
  * Every source file that appears in compile_commands.json but is NOT covered
    by a normal module's wscript source list is assigned to the module whose
    compile command flags it (-DCLIENT_DLL -> client, -DSWDS -> server,
    -DENGINE_DLL -> engine).

Compile definitions/includes/libs are taken from wscript configure()/build()
(conf.define, conf.env.append_unique DEFINES, source/includes/libs variables).
"""
import ast
import json
import os
import re
import sys

ROOT = "/data/data/com.termux/files/home/source-engine"
CCDB = os.path.join(ROOT, "build_dxvk", "compile_commands.json")

MODULES = [
 "appframework","scripting/lua","bitmap","choreoobjects","datacache","datamodel",
 "dmxloader","engine","engine/voice_codecs/minimp3","filesystem","game/client",
 "game/server","gameui","inputsystem","vphysics_jolt","launcher","launcher_main",
 "materialsystem","materialsystem/shaderapidx9","materialsystem/shaderlib",
 "materialsystem/stdshaders","mathlib","particles","scenefilecache","serverbrowser",
 "soundemittersystem","studiorender","stub_steam","tier0","tier1","tier2","tier3",
 "vgui2/matsys_controls","vgui2/src","vgui2/vgui_controls","vgui2/vgui_surfacelib",
 "vguimatsurface","video","vpklib","vstdlib","vtf","utils/vtex",
 "engine/voice_codecs/opus",
]

VPC_MODULES = {"game/client", "game/server"}

EXTRA_DIRS = {
  "vphysics_jolt": ["VPhysics-Jolt/vphysics_jolt", "VPhysics-Jolt/joltphysics/src"],
  "scripting/lua": ["external/lua-5.1.5/src"],
}

# ---------------------------------------------------------------------------
# wscript parsing
# ---------------------------------------------------------------------------
class EvalEnv:
    def __init__(self):
        self.vars = {}
        self.source = []
        self.includes = []
        self.defines = []
        self.libs = []
        self.kind = None
        self.name = None
    def _sym(self, n):
        if isinstance(n, ast.Constant) and isinstance(n.value, str):
            return n.value
        if isinstance(n, ast.Name):
            return n.id
        return None
    def _list(self, node):
        if isinstance(node, ast.List):
            return [self._sym(e) for e in node.elts if self._sym(e) is not None]
        if isinstance(node, ast.BinOp) and isinstance(node.op, ast.Add):
            return self._list(node.left) + self._list(node.right)
        if isinstance(node, ast.Name) and node.id in self.vars:
            v = self.vars[node.id]
            if isinstance(v, list):
                return v
            if isinstance(v, str):
                return [v]
            return []
        return []
    def _cond(self, test):
        # bld.env.<NAME> / conf.env.<NAME> member conditions; SDL/DXVK on
        # android build are enabled, win32/darwin/freebsd etc. are not.
        if isinstance(test, ast.Attribute):
            # The real DXVK/android build has SDL, DXVK, GL (use-togl default),
            # POSIX/LINUX/ANDROID enabled; DEDICATED is off.
            attr = getattr(test, "attr", "")
            if attr == "DEDICATED":
                return False
            return attr in ("SDL", "DXVK", "TOGLES", "GL", "OPUS", "POSIX", "LINUX", "ANDROID")
        if isinstance(test, ast.Compare):
            l = self._sym(test.left) or ''
            r = self._sym(test.comparators[0]) or ''
            op = test.ops[0]
            if isinstance(op, ast.Eq):
                return l == r
            if isinstance(op, ast.NotEq):
                return l != r
            return False
        if isinstance(test, ast.Name):
            return True
        if isinstance(test, ast.UnaryOp) and isinstance(test.op, ast.Not):
            sub = self._cond(test.operand)
            return not sub if isinstance(sub, bool) else False
        if isinstance(test, ast.BoolOp):
            vals = [self._cond(v) for v in test.values]
            if any(not isinstance(v, bool) for v in vals):
                return False
            return all(vals) if isinstance(test.op, ast.And) else any(vals)
        return False
    def run(self, body):
        for st in body:
            if isinstance(st, ast.Assign):
                t = st.targets[0]
                if isinstance(t, ast.Name):
                    self.vars[t.id] = self._list(st.value)
            elif isinstance(st, ast.AugAssign) and isinstance(st.target, ast.Name):
                n = st.target.id
                self.vars[n] = self.vars.get(n, []) + self._list(st.value)
            elif isinstance(st, ast.If):
                if self._cond(st.test):
                    self.run(st.body)
                else:
                    for o in st.orelse:
                        if isinstance(o, ast.If):
                            if self._cond(o.test):
                                self.run(o.body)
                            else:
                                self.run(o.orelse if isinstance(o.orelse, list) else [])
                        else:
                            self.run([o])
            elif isinstance(st, ast.Expr) and isinstance(st.value, ast.Call):
                c = st.value
                if isinstance(c.func, ast.Attribute) and c.func.attr in ("shlib", "stlib"):
                    self.kind = "shlib" if c.func.attr == "shlib" else "stlib"
                    for k in c.keywords:
                        if k.arg in ("name", "target") and isinstance(k.value, ast.Constant):
                            self.name = k.value.value
    def post(self):
        self.source = [s for s in self.vars.get("source", []) if isinstance(s, str)]
        self.includes = [i for i in self.vars.get("includes", []) if isinstance(i, str)]
        self.defines = [d for d in self.vars.get("defines", []) if isinstance(d, str)]
        self.libs = [l for l in self.vars.get("libs", []) if isinstance(l, str)]


def parse_wscript(rel):
    wp = os.path.join(ROOT, rel, "wscript")
    if not os.path.isfile(wp):
        return None
    txt = open(wp, encoding="utf-8", errors="replace").read()
    try:
        tree = ast.parse(txt)
    except SyntaxError:
        return None
    env = EvalEnv()
    for n in tree.body:
        if isinstance(n, ast.FunctionDef) and n.name == "build":
            env.run(n.body)
            env.post()
            break
    m = re.search(r"PROJECT_NAME\s*=\s*'([^']+)'", txt)
    if not env.name and m:
        env.name = m.group(1)
    if not env.name:
        env.name = os.path.basename(rel)
    if env.kind is None:
        return None
    return {"rel": rel, "name": env.name, "kind": env.kind,
            "includes": env.includes, "defines": env.defines,
            "libs": env.libs, "source": env.source}


def module_conf_defines(rel):
    """conf.define(...) / conf.env.append_unique('DEFINES', [...]) from
    configure(), only top-level statements (not inside if DEDICATED etc.)."""
    wp = os.path.join(ROOT, rel, "wscript")
    defs = []
    if not os.path.isfile(wp):
        return defs
    try:
        tree = ast.parse(open(wp, encoding="utf-8", errors="replace").read())
    except Exception:
        return defs
    for node in ast.walk(tree):
        if isinstance(node, ast.FunctionDef) and node.name == "configure":
            for sub in node.body:
                if not isinstance(sub, ast.Expr) or not isinstance(sub.value, ast.Call):
                    continue
                call = sub.value
                if not isinstance(call.func, ast.Attribute):
                    continue
                if call.func.attr == "define" and call.args:
                    n = call.args[0]
                    if isinstance(n, ast.Constant):
                        name = n.value
                        if "CFLAGS" in name or "LDFLAGS" in name:
                            defs.append(name + '=""')
                        elif len(call.args) > 1 and isinstance(call.args[1], ast.Constant):
                            defs.append(name + "=" + str(call.args[1].value))
                        else:
                            defs.append(name)
                elif call.func.attr == "append_unique" and isinstance(call.func.value, ast.Attribute) \
                        and call.func.value.attr == "env":
                    if call.args and isinstance(call.args[0], ast.Constant) and call.args[0].value == "DEFINES":
                        if len(call.args) > 1 and isinstance(call.args[1], ast.List):
                            for elt in call.args[1].elts:
                                if isinstance(elt, ast.Constant) and isinstance(elt.value, str):
                                    defs.append(elt.value)
    return [d for d in defs if d not in ("USE_ACTUAL_DX",)]


# ---------------------------------------------------------------------------
# compile_commands.json
# ---------------------------------------------------------------------------
def load_cc():
    data = json.load(open(CCDB))
    out = []
    for e in data:
        f = e.get("file", "")
        if not f:
            continue
        absf = os.path.normpath(os.path.join(e.get("directory", ROOT + "/build_dxvk"), f))
        try:
            rel = os.path.relpath(absf, ROOT).replace(os.sep, "/")
        except ValueError:
            continue
        if rel.startswith(".."):
            continue
        args = e.get("arguments") or []
        tag = "other"
        if "-DCLIENT_DLL" in args:
            tag = "client"
        elif "-DSWDS" in args:
            tag = "server"
        elif "-DENGINE_DLL" in args:
            tag = "engine"
        out.append({"rel": rel, "args": args, "tag": tag})
    return out


def mod_of(rel, modules):
    best, bestlen = None, -1
    for m in modules:
        if rel.startswith(m + "/") and len(m) > bestlen:
            best, bestlen = m, len(m)
    return best


def main():
    modules = [m for m in MODULES if m != "launcher_main"]
    cc = load_cc()

    # module -> sources, from wscript (normal) or ccdb (vpc)
    sources = {m: [] for m in modules}
    extra = {m: [] for m in modules}   # leftover ccdb files assigned by flag

    for m in modules:
        mod = parse_wscript(m)
        if mod and m not in VPC_MODULES and mod["source"]:
            sources[m] = list(mod["source"])
        else:
            sources[m] = []   # will fill from ccdb below

    # extra dirs (submodule trees)
    for m in modules:
        for d in EXTRA_DIRS.get(m, []):
            for c in cc:
                if c["rel"].startswith(d + "/"):
                    if c["rel"] not in sources[m]:
                        sources[m].append(c["rel"])

    # wscript source lists reference ../game/shared etc. — build a lookup from
    # ROOT-relative path -> module so orphan files match their owning module.
    ws_by_root = {}
    for m in modules:
        mod = parse_wscript(m)
        if not mod:
            continue
        for s in mod["source"]:
            p = os.path.normpath(os.path.join(ROOT, m, s))
            try:
                rel = os.path.relpath(p, ROOT).replace(os.sep, "/")
            except ValueError:
                continue
            ws_by_root[rel] = m

    # vpc modules + leftover assignment
    for c in cc:
        tgt = {"client": "game/client", "server": "game/server",
               "engine": "engine"}.get(c["tag"])
        # A file that was compiled into a vpc/engine DLL with its tag belongs
        # there, even if its path prefix also matches a normal module.
        if tgt and c["tag"] in ("client", "server") and tgt in VPC_MODULES:
            if c["rel"] not in sources[tgt]:
                sources[tgt].append(c["rel"])
            continue
        ws_owner = ws_by_root.get(c["rel"])
        o = mod_of(c["rel"], modules)
        if ws_owner and ws_owner not in VPC_MODULES:
            if c["rel"] not in sources[ws_owner]:
                sources[ws_owner].append(c["rel"])
        elif o in VPC_MODULES:
            if c["rel"] not in sources[o]:
                sources[o].append(c["rel"])
        elif o and o not in VPC_MODULES:
            # only take ccdb files for normal modules if wscript is empty
            # (e.g. DXVK additions); otherwise ignore (wscript is authority)
            if not sources[o]:
                if c["rel"] not in sources[o]:
                    sources[o].append(c["rel"])
        else:
            if tgt:
                if c["rel"] not in sources[tgt]:
                    sources[tgt].append(c["rel"])
            elif c["rel"].startswith("external/lua-5.1.5/src"):
                if c["rel"] not in sources["scripting/lua"]:
                    sources["scripting/lua"].append(c["rel"])
            else:
                extra["appframework"].append(c["rel"])

    for m in modules:
        for r in extra[m]:
            if r not in sources[m]:
                sources[m].append(r)
        sources[m].sort()

    # per-module defines/includes/libs/kind from wscript
    for m in modules:
        mod = parse_wscript(m)
        conf_defs = module_conf_defines(m)
        if not mod:
            print(f"!! {m}: no wscript build info, skipped")
            continue
        moddir = os.path.join(ROOT, m)
        rel_srcs = []
        seen_abs = set()
        for s in sources[m]:
            if os.path.isabs(s):
                abs_norm = os.path.normpath(s)
            elif s.startswith("../") or s.startswith("..\\"):
                # module-relative ../reference (wscript style)
                abs_norm = os.path.normpath(os.path.join(ROOT, m, s))
            else:
                # try module-relative first, then ROOT-relative (ccdb style)
                cand1 = os.path.normpath(os.path.join(ROOT, m, s))
                if os.path.exists(cand1):
                    abs_norm = cand1
                else:
                    abs_norm = os.path.normpath(os.path.join(ROOT, s))
            if abs_norm in seen_abs:
                continue
            seen_abs.add(abs_norm)
            rs = os.path.relpath(abs_norm, moddir).replace(os.sep, "/")
            if rs.split(".")[-1] in ("cpp", "cc", "c", "cxx"):
                rel_srcs.append(rs)

        defs = list(mod["defines"])
        for d in conf_defs:
            if d not in defs:
                defs.append(d)
        # vpc modules (client/server): their compile flags (CLIENT_DLL, etc.)
        # come from the .vpc files, so harvest them from compile_commands.json.
        if m in VPC_MODULES:
            cc_defs = []
            cc_incs = []
            wanted_tags = {"game/client": ("client",), "game/server": ("server",)}[m]
            for c in cc:
                if c["tag"] not in wanted_tags:
                    continue
                if mod_of(c["rel"], modules) != m and not c["rel"].startswith("game/shared/"):
                    continue
                for a in c["args"]:
                    if a.startswith("-D") and len(a) > 2:
                        d = a[2:]
                        if d and d not in cc_defs:
                            cc_defs.append(d)
                    elif a.startswith("-I") and len(a) > 2:
                        inc_path = a[2:]
                        if inc_path and inc_path not in cc_incs:
                            cc_incs.append(inc_path)
            # include paths from ccdb are relative to build_dxvk; convert to
            # module-relative CMake entries
            mod_includes = list(mod["includes"])
            for inc_path in cc_incs:
                if os.path.isabs(inc_path):
                    continue
                abs_inc = os.path.normpath(os.path.join(ROOT + "/build_dxvk", inc_path))
                try:
                    rel2 = os.path.relpath(abs_inc, os.path.join(ROOT, m)).replace(os.sep, "/")
                except ValueError:
                    continue
                if rel2.startswith(".."):
                    rel2 = "${SE_SRC_ROOT}/" + os.path.relpath(abs_inc, ROOT).replace(os.sep, "/")
                if rel2 not in mod_includes:
                    mod_includes.append(rel2)
            # keep only non-global defines (we already set platform ones)
            skip = {"ANDROID","__ANDROID__","NO_STD_REGEX","DX_TO_GL_ABSTRACTION",
                    "GL_GLEXT_PROTOTYPES","BINK_VIDEO","DXVK_NATIVE",
                    "DXVK_USE_ENGINE_WINDOWS_TYPES","USE_SDL","SDL_ENABLE_OLD_NAMES",
                    "PLATFORM_64BITS","LINUX","_LINUX","POSIX","_POSIX","GNUC",
                    "NO_HOOK_MALLOC","_DLL_EXT","NO_MEMOVERRIDE_NEW_DELETE","NDEBUG",
                    "GIT_COMMIT_HASH","HAVE_JPEG","HAVE_PNG","HAVE_CURL","HAVE_ZLIB",
                    "VECTOR","VERSION_SAFE_STEAM_API_INTERFACES",
                    "strncpy","_snprintf","DEDICATED"}
            if m == "game/client":
                skip.add("SWDS")
            else:
                skip.add("CLIENT_DLL")
            for d in cc_defs:
                name = d.split("=")[0]
                if name in skip:
                    continue
                if d not in defs:
                    defs.append(d)
        lines = ["# Generated by waf2cmake (wscript sources + compile_commands.json)", ""]
        lines.append("set(_SE_MOD_SOURCES")
        lines.extend("    " + s for s in rel_srcs)
        lines.append(")")
        lines.append("set(_SE_MOD_INCLUDES")
        inc_list = mod_includes if m in VPC_MODULES else mod["includes"]
        lines.extend("    " + i for i in inc_list)
        lines.append(")")
        lines.append("set(_SE_MOD_DEFINES")
        lines.extend("    " + d for d in defs)
        lines.append(")")
        lines.append("set(_SE_MOD_LIBS")
        lines.extend("    " + l for l in mod["libs"])
        lines.append(")")
        lines.append("")
        lines.append(f"se_module({mod['kind']} {mod['name']} \"${{_SE_MOD_SOURCES}}\" \"${{_SE_MOD_INCLUDES}}\" \"${{_SE_MOD_DEFINES}}\" \"${{_SE_MOD_LIBS}}\")")
        lines.append("")
        os.makedirs(moddir, exist_ok=True)
        open(os.path.join(moddir, "CMakeLists.txt"), "w").write("\n".join(lines) + "\n")
        print(f"gen {m:42s} {mod['name']:20s} {mod['kind']:6s} src={len(rel_srcs)} defs={len(defs)}")


if __name__ == "__main__":
    main()