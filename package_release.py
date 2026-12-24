"""Verify all ROMs against the offline player and stage only the public deliverables."""
from base64 import b64encode
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
dest = root / "dist" / "release"
page = (root / "dist" / "PocketTable.html").read_bytes()
files = {"PocketTable.html": page}
for directory, style in (("games", "Types"), ("classic", "Classic")):
    for game in ("Euchre", "Cribbage"):
        path = root / directory / f"{game}.gbc"
        rom = path.read_bytes()
        if len(rom) != 32768 or rom[323] != 0xC0:
            raise ValueError(f"Invalid CGB cartridge: {path}")
        if (sum(rom[308:334]) + 25) % 256:
            raise ValueError(f"Bad header checksum: {path}")
        if sum(rom[:334] + rom[336:]) % 65536 != int.from_bytes(rom[334:336], "big"):
            raise ValueError(f"Bad global checksum: {path}")
        if b64encode(rom) not in page:
            raise ValueError(f"Player does not contain {path}")
        files[f"{game}-{style}.gbc"] = rom

dest.mkdir(parents=True, exist_ok=True)
for name, data in files.items():
    (dest / name).write_bytes(data)
archive = dest / "PocketTable.zip"
with ZipFile(archive, "w", compression=ZIP_DEFLATED) as bundle:
    for name, data in files.items():
        bundle.writestr(name, data)
    for name in ("games/Readme.txt", "LICENSE.binjgb"):
        bundle.write(root / name, Path(name).name)
with ZipFile(archive) as bundle:
    if bundle.testzip():
        raise ValueError("Invalid ZIP archive")
(dest / "SHA256SUMS").write_text("".join(
    f"{sha256((dest / name).read_bytes()).hexdigest()}  {name}\n"
    for name in sorted([*files, archive.name])
))
