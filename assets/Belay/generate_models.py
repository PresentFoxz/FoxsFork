
import re
from pathlib import Path

# Change this to your assets directory
ASSETS_DIR = Path(__file__).parent

OUTPUT_FILE = Path(__file__).parent / "models.h"

def to_enum_name(filename):
    # Convert camelCase to snake_case
    name = re.sub(r'([a-z0-9])([A-Z])', r'\1_\2', filename)

    # Replace spaces, dots, hyphens, and other characters
    name = re.sub(r'[^a-zA-Z0-9]+', '_', name)

    return name.upper().strip('_')


models = []

for file in ASSETS_DIR.rglob("*"):
    if not file.is_file():
        continue

    if file.suffix.lower() not in (".fox", ".vul"):
        continue

    # Relative path from assets directory
    relative_path = file.relative_to(ASSETS_DIR).as_posix()

    # Only use the actual filename for the enum
    enum_name = to_enum_name(file.name)

    models.append((enum_name, relative_path))


models.sort()

output = [
    "#ifndef FOX_MODELS_H",
    "#define FOX_MODELS_H",
    "",
    '#include "fox_library.h"',
    "",
    "static const char* cnfsFileNames[] = {"
]

for enum_name, filename in models:
    output.append(f'    [{enum_name}] = "{filename}",')

output.extend([
    "};",
    "",
    "#endif"
])

OUTPUT_FILE.write_text("\n".join(output) + "\n", encoding="utf-8")

print(f"Generated {OUTPUT_FILE}")
print(f"Found {len(models)} model files")