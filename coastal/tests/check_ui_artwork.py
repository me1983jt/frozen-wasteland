"""Check the packaged UI artwork against its runtime dimensions and manifest."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "engine/os/android/app/src/main/assets/maine/art/ui"


def main():
    manifest = json.loads((ASSETS / "manifest.json").read_text())["assets"]
    paths = {file.relative_to(ASSETS).as_posix() for file in ASSETS.rglob("*.rgba")}
    assert paths == manifest.keys(), f"Unlisted or missing assets: {paths ^ manifest.keys()}"
    assert manifest["field-skills.rgba"]["logical"] == [414, 282]
    assert manifest["main-menu.rgba"]["logical"] == [640, 480]

    for name, entry in manifest.items():
        width, height = entry["logical"]
        assert entry["physical"] == [2 * width, 2 * height], name
        data = (ASSETS / name).read_bytes()
        assert len(data) == entry["bytes"] == 16 * width * height, name
        assert hashlib.sha256(data).hexdigest() == entry["sha256"], name
        alpha = data[3::4]
        assert any(alpha), f"Invisible artwork: {name}"
        if name.startswith(("controls/", "icons/")) or name == "panels/minimap.rgba":
            assert min(alpha) == 0, f"Missing transparency: {name}"
        if "slice_insets_logical" in entry:
            left, top, right, bottom = entry["slice_insets_logical"]
            assert 0 < left + right < width and 0 < top + bottom < height, name

    for family in ("", "icon-"):
        assert all(f"controls/{family}{state}.rgba" in manifest
                   for state in ("normal", "pressed", "selected", "disabled"))

    print(f"Verified {len(manifest)} packaged UI artwork files")


if __name__ == "__main__":
    main()
