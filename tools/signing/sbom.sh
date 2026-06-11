#!/usr/bin/env bash
# Emit a CycloneDX-format SBOM by reading our pinned dependency manifest.
set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
PINS="$REPO_ROOT/tools/build/pins.json"

python3 - <<PY
import json, datetime, hashlib, sys, pathlib
pins = json.load(open("$PINS"))
sbom = {
  "bomFormat": "CycloneDX",
  "specVersion": "1.6",
  "version": 1,
  "metadata": {
    "timestamp": datetime.datetime.utcnow().isoformat() + "Z",
    "tools": [{"vendor": "personaphone", "name": "sbom.sh", "version": "1"}],
    "component": {"type": "operating-system", "name": "PersonaPhone",
                  "version": "$(git -C \"$REPO_ROOT\" rev-parse --short HEAD)"}
  },
  "components": []
}
for name, info in pins.items():
  if name.startswith("_"): continue
  sbom["components"].append({
    "type": "library",
    "name": name,
    "version": info.get("ref") or info.get("branch", "unknown"),
    "purl": f"pkg:git/{name}@{info.get('ref') or info.get('branch')}",
    "externalReferences": [{"type": "vcs", "url": info.get("url", "")}]
  })
print(json.dumps(sbom, indent=2))
PY
