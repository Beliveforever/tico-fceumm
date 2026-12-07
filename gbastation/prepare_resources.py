"""Combine the NES option definitions with the WoPlay host controls and translations."""
import json
import sys
from copy import deepcopy
from pathlib import Path

nes, host, output = map(Path, sys.argv[1:])
output.mkdir(parents=True, exist_ok=True)

def read(path):
    return json.loads(path.read_text(encoding="utf8"))

def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf8")

settings = read(nes/"module/settings.json")
shared = read(host/"module/settings.json")
groups = {section["title"]: section for tab in shared["tabs"] for section in tab["sections"]}
tabs = {tab["name"]: tab for tab in settings["tabs"]}
controls = tabs["settings_fceumm_tab_controls"]["sections"]
player_one = controls[0]
axes = [o for o in player_one["options"] if o["key"] == "analog_dpad"]
player_one["options"] = [o for o in player_one["options"] if o["key"].startswith("map_")]
player_two = deepcopy(player_one)
tabs["settings_fceumm_tab_input"]["sections"][-1]["options"].extend(axes)
for player, section in enumerate((player_one, player_two), start=1):
    section["title"] = f"P{player}"
    for option in section["options"]:
        option["type"] = "binding"
        option.pop("choices", None)
        if player == 2:
            option["key"] = "p2_" + option["key"]
    if player == 2:
        section["options"] = [o for o in section["options"] if o["key"] not in ("p2_map_fds_side", "p2_map_fds_insert", "p2_map_coin")]
controls.extend([player_two, groups["settings_mgba_section_hotkeys"]])
for section in tabs["settings_fceumm_tab_display"]["sections"]:
    section["options"] = [o for o in section["options"] if o["key"] != "fast_forward_hotkey"]
system = tabs["settings_fceumm_tab_system"]["sections"]
for name in ("rewind", "rapid_fire", "vibration"):
    system.append(groups["settings_mgba_section_" + name])
settings["tabs"].append(next(tab for tab in shared["tabs"] if tab["name"] == "settings_mgba_tab_game"))
settings["choice_sets"] = {**shared["choice_sets"], **settings.get("choice_sets", {})}
write(output/"settings.json", settings)

(output/"lang").mkdir(exist_ok=True)
for lang in (nes/"lang").glob("*.json"):
    source = host/"lang"/lang.name
    locale = {k: v for k, v in read(source).items() if k.startswith("settings_mgba_")} if source.exists() else {}
    locale.update(read(lang))
    write(output/"lang"/lang.name, locale)
