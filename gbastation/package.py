"""Package an installed WoPlay FCEUmm module for one host."""
import argparse
import json
from pathlib import Path
import tempfile
from zipfile import ZIP_DEFLATED, ZipFile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("host", choices=["windows", "switch"])
parser.add_argument("installed", type=Path)
parser.add_argument("output", type=Path)
args = parser.parse_args()
manifest = json.loads((args.installed / "module.json").read_text(encoding="utf8"))
if args.host == "windows":
    manifest.pop("nro")
    entry = manifest["executables"]["windows"]
    manifest["executables"] = {"windows": entry}
else:
    manifest.pop("executables")
    entry = manifest["nro"]
manifest["packagePlatform"] = args.host
for name in (entry, "settings.json", "lang/zh.json", "gamelists/nes.dat.gz", "LICENSE-FCEUmm.txt"):
    if not (args.installed / name).is_file():
        parser.error(f"incomplete installation: {name}")
args.output.parent.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(dir=args.output.parent) as tmp:
    archive = Path(tmp) / args.output.name
    with ZipFile(archive, "w", ZIP_DEFLATED) as package:
        for path in sorted(args.installed.rglob("*")):
            if not path.is_file():
                continue
            target = "fceumm/" + path.relative_to(args.installed).as_posix()
            if path == args.installed / "module.json":
                package.writestr(target, json.dumps(manifest, ensure_ascii=False, indent=2) + "\n")
            else:
                package.write(path, target)
    with ZipFile(archive) as package:
        bad = package.testzip()
        if bad:
            raise ValueError(f"corrupt entry: {bad}")
    archive.replace(args.output)
print(args.output)
