"""Local paths for the Frozen Wasteland tools. No game data is stored here."""
import os
import shutil
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]


def path_env(name, default=None):
    value = os.environ.get(name)
    if value:
        return Path(value).expanduser().resolve()
    return Path(default).expanduser().resolve() if default is not None else None


def fo2_dir(required=True):
    p = path_env("FO2_DIR")
    if p is None and required:
        raise SystemExit('Set FO2_DIR to your own Fallout 2 folder (the one containing master.dat).')
    return p


def patch():
    return path_env("MFW_PATCH", REPO / "coastal" / "Game-Data" / "patch001.dat")


def work():
    p = path_env("MFW_WORK", Path.home() / "mfw-work")
    return p


def need(p):
    if not p.is_file():
        raise SystemExit(f"File not found: {p}")
    return p


def gecko():
    explicit = os.environ.get("GECKO_CLI")
    if explicit:
        return str(Path(explicit).expanduser())
    found = shutil.which("gecko-cli")
    if found:
        return found
    fallback = Path.home() / ".local" / "bin" / "gecko-cli"
    if fallback.is_file():
        return str(fallback)
    raise SystemExit("gecko-cli not found. Install it or set GECKO_CLI (see coastal/TOOLS-LOCAL-LINUX.md).")


def gecko_data(dat=None):
    f = fo2_dir()
    files = [f / "critter.dat", f / "master.dat"]
    if (f / "patch000.dat").is_file():
        files.append(f / "patch000.dat")
    mod = need(Path(dat) if dat else patch())
    if os.environ.get("MFW_GECKO_COMPAT") == "1":
        from gecko_compat import compatible_copy
        mod = compatible_copy(mod, f)
    files.append(mod)
    out = []
    for p in files:
        out += ["--data", str(need(p))]
    return out


def check_output(out, protected=()):
    """Refuse existing outputs and anything inside the original Fallout 2 folder."""
    p = Path(out).expanduser()
    resolved = p.resolve()
    f = fo2_dir(required=False)
    if f is not None and (resolved == f or f in resolved.parents):
        raise ValueError(f"refusing to write inside the original Fallout 2 folder: {p}")
    if resolved.name.lower() in ("master.dat", "critter.dat", "patch000.dat", "color.pal"):
        raise ValueError(f"refusing to write protected file: {p}")
    for q in protected:
        if Path(q).expanduser().resolve() == resolved:
            raise ValueError(f"output must differ from input: {p}")
    if p.exists() or p.is_symlink():
        raise FileExistsError(f"output already exists; choose a new path: {p}")
    return p
