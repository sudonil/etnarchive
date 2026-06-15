import json
import sys

def generate_hpp(version, offsets):
    lines = ["#pragma once", "", "#include <cstdint>", "#include <string>",
             "namespace Offsets {",
             f'    inline std::string ClientVersion = "{version}";']

    for ns_name in sorted(offsets.keys()):
        ns_data = offsets[ns_name]
        if not isinstance(ns_data, dict): continue
        lines.append(f"\n    namespace {ns_name} {{")
        for key in sorted(ns_data.keys()):
            val = ns_data[key]
            if isinstance(val, int):
                lines.append(f"         inline uintptr_t {key} = 0x{val:x};")
        lines.append("    }")

    lines.extend(["", "}", ""])
    return "\n".join(lines)

with open(r'C:\Users\Luuk van den Hout\Desktop\The Goop\CHEATS\Roblox Rivals\RobloxRivalsBest\RobloxRivalsBest\SDK\Offsets.Json', 'r') as f:
    data = json.load(f)

version = data.get("Roblox Version", "Unknown")
offsets = data.get("Offsets", {})

hpp_content = generate_hpp(version, offsets)

with open(r'C:\Users\Luuk van den Hout\Desktop\The Goop\CHEATS\Roblox Rivals\RobloxRivalsBest\RobloxRivalsBest\offsets.h', 'w') as f:
    f.write(hpp_content)

print("Offsets successfully parsed and written to offsets.h")
