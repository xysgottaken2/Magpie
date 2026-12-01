"""Export the pinned zip recipe and replace only its entry in the CI lock."""
import json
from pathlib import Path
import subprocess
import tempfile


root = Path(__file__).resolve().parents[1]
lock_path = root / "conan-locks" / "Magpie.lock"
original = json.loads(lock_path.read_text(encoding="utf-8"))
with tempfile.TemporaryDirectory() as temp:
    new_lock = Path(temp) / "zip.lock"
    subprocess.run(
        ["conan", "export", str(root / "scripts" / "conan" / "kuba-zip"),
         "--lockfile-out", str(new_lock), "--no-remote"],
        check=True, cwd=temp,
    )
    exported = json.loads(new_lock.read_text(encoding="utf-8"))

refs = [ref for ref in exported["requires"] if ref.startswith("kuba-zip/0.3.2#")]
if len(refs) != 1:
    raise RuntimeError("Expected one exported pinned kuba-zip recipe revision")
indices = [i for i, ref in enumerate(original["requires"]) if ref.startswith("kuba-zip/0.3.2#")]
if len(indices) != 1:
    raise RuntimeError("Expected one original kuba-zip lock entry")
original["requires"][indices[0]] = refs[0]
lock_path.write_text(json.dumps(original, indent=4) + "\n", encoding="utf-8")
print("CI lock uses source-pinned recipe:", refs[0], flush=True)
