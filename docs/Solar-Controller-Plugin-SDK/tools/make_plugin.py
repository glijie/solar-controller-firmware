#!/usr/bin/env python3
"""Create a hardware-free source scaffold. Never overwrite files or change a Core."""
import argparse, json, re, shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("--id",required=True,help="Stable unique lower-case plugin ID")
p.add_argument("--name",required=True,help="Friendly name")
p.add_argument("--out",type=Path,required=True,help="Destination parent directory")
a=p.parse_args()
if not re.fullmatch(r"[a-z0-9_]{1,32}",a.id) or a.id in {"none","sdk_demo","sdk_fixture_a","sdk_fixture_b","kemo_m240","robotdyn","gp8630n"}:
    p.error("Choose a unique new ID, 1–32 lower-case letters, digits or underscores, not reserved.")
if not a.name.strip() or any(ord(c)<32 or ord(c)==127 for c in a.name) or len(a.name)>80:
    p.error("Friendly name must be 1–80 printable characters.")
dest=a.out.resolve()/a.id
if dest.exists(): p.error(f"Destination already exists: {dest}")
shutil.copytree(ROOT/"templates"/"sdk_demo",dest)
src=dest/"SdkDemo.cpp"
s=src.read_text(encoding="utf-8").replace('constexpr char ID[]="sdk_demo";',f'constexpr char ID[]={json.dumps(a.id)};').replace('"SDK DEMO (GEEN hardware)"',json.dumps(f"{a.name} (DEMO — GEEN hardware)",ensure_ascii=False))
src.write_text(s,encoding="utf-8");src.rename(dest/"Plugin.cpp")
(dest/"README.md").write_text(f"# {a.name} — hardwareloze ontwikkelaarsbasis\n\nPlugin-ID: {a.id}. Deze broncode is een DEMO; hij reserveert GPIO's maar stuurt of leest geen echte hardware. Pas uitsluitend de plugin aan, aan de hand van de datasheet en Solar Controller Plugin SDK.\n\nInstalleer alleen de map {a.id} onder src/plugins van Core .04 (2027) en compileer opnieuw. Verwijder DEMO zichtbaar pas nadat de echte driver veilig is gevalideerd. Gebruik alleen de centrale Config voor permanente instellingen (exacte payloadlengte, max 128 bytes per slot); geen eigen NVS/Preferences/EEPROM/bestandssysteemopslag. Zie docs/CONFIGURATIEOPSLAG.md in de volledige SDK-map.\n",encoding="utf-8")
(dest/"CHANGELOG.md").write_text("# Changelog\n\n- Initiële 1.0.0 hardwareloze scaffold. Geen hardwaredriver.\n",encoding="utf-8")
print(f"Created {dest} (DEMO, no physical output)")
