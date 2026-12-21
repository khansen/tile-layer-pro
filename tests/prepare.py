"""Verify the C++Builder project and compile selected routines without Windows."""
from pathlib import Path
import re


def check_form(path, instance, header, source):
    data = path.read_bytes()
    start = data.index(b"TPF0")
    if int.from_bytes(data[start-4:start], "little") != len(data) - start:
        raise ValueError(f"Invalid form length in {path}")
    cls = "T" + instance
    prefix = bytes([len(cls)]) + cls.encode() + bytes([len(instance)]) + instance.encode()
    if not data.startswith(prefix, start + 4):
        raise ValueError(f"Unexpected form class or instance in {path}")
    declarations = header.read_text(encoding="latin-1")
    definitions = source.read_text(encoding="latin-1")
    # Event bindings store a length-prefixed identifier following vaIdent.
    for event in re.finditer(rb"On[A-Z]\w+\x07", data):
        if data[event.start() - 1] != len(event.group()) - 1:
            continue  # Ignore suffixes of enum names such as fsStayOnTop.
        pos = event.end()
        name = data[pos+1:pos+1+data[pos]].decode("ascii")
        if not name or name + "(" not in declarations or f"{cls}::{name}(" not in definitions:
            raise ValueError(f"Missing {name} handler for {path}")


def check_project(project, *directories):
    # The Borland toolchain resolves filenames without regard to case.
    files = {p.name.lower(): p for folder in directories for p in Path(folder).iterdir() if p.is_file()}
    bpr = files[project.lower() + ".bpr"].read_text(encoding="latin-1").replace("\\\n", " ")
    fields = dict(re.findall(r"^(\w+) = (.*)$", bpr, re.M))
    main = files[project.lower() + ".cpp"].read_text(encoding="latin-1")
    resource = fields["RESFILES"].lower()
    if f'useres("{resource}")' not in main.lower() or not files[resource].stat().st_size:
        raise ValueError(f"Missing resource for {project}")
    forms = re.findall(r'USEFORM\("(\w+)\.cpp",\s*(\w+)\)', main, re.I)
    sources = [project.lower()]
    deps = ["$(resfiles)"]
    for stem, instance in forms:
        stem = stem.lower()
        sources.append(stem)
        deps.append(stem + ".dfm")
        check_form(files[stem + ".dfm"], instance, files[stem + ".h"], files[stem + ".cpp"])
    for name in re.findall(r'USEASM\("([^"]+)"\)', main, re.I):
        sources.append(files[name.lower()].stem.lower())
    if not forms or sorted(deps) != sorted(fields["RESDEPEN"].lower().split()):
        raise ValueError(f"Form dependencies disagree with USEFORM in {project}")
    if sorted(s + ".obj" for s in sources) != sorted(fields["OBJFILES"].lower().split()):
        raise ValueError(f"Source files disagree with OBJFILES in {project}")


def extract(filename, *names):
    """Use definitions with a closing brace in column one, as in the original sources."""
    code = Path(filename).read_text(encoding="latin-1")
    parts = []
    for name in names:
        pattern = rf"^[\w *]+{re.escape(name)}\([^)]*\)\s*\{{.*?^\}}"
        match = re.search(pattern, code, re.M | re.S)
        if not match:
            raise ValueError(f"Cannot locate {name} in {filename}")
        line = code.count("\n", 0, match.start()) + 1
        parts.append(f'#line {line} "{filename}"\n{match.group()}\n')
    return "".join(parts)


build = Path("build")
build.mkdir(exist_ok=True)
check_project("tilepro", ".")

source = Path("main.cpp").read_text(encoding="latin-1")
start = source.index("// Create bit patterns")
end = source.index("// Create DragBitmap", start)
line = source.count("\n", 0, start) + 1
init = f'#line {line} "main.cpp"\n' + source[start:end]
(build / "patterns.inc").write_text(init, encoding="utf-8")
methods = extract("child.cpp", "TChildForm::DecodeToBitmap",
                  "TChildForm::EncodeFromBitmap", "TChildForm::GetBP")
(build / "tiles.inc").write_text(methods, encoding="utf-8")
