"""Check that SDL and Android log prefixes do not affect archive attribution."""

from io import StringIO
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_asset_trace import read_trace, write_report


def main():
    lines = StringIO(
        "INFO: MFW asset source\tarchive\tC:\\game\\MASTER.DAT\tART\\TILES\\road.frm\n"
        "I/SDL: MFW trace phase: York map entry\n"
        "I/SDL: MFW asset source\tarchive\t/game/master.dat\tart/tiles/road.frm\n"
        "I/SDL: MFW asset source\tarchive\tpatch001.dat\tmaps\\y1vill.map\n"
        "I/SDL: MFW asset source\tmissing\t-\toptional.txt\n"
        "I/SDL: MFW asset source\tloose\t/game/tile.lst\ttile.lst\n"
    )
    records, dependencies, missing = read_trace(lines, "MASTER.DAT")
    assert records == 5
    assert dict(dependencies) == {
        "startup": {"art/tiles/road.frm"}, "York map entry": {"art/tiles/road.frm"}
    }
    assert missing == {"optional.txt"}
    output = StringIO()
    write_report(records, dependencies, missing, "master.dat", output)
    assert "master.dat: 1 distinct files" in output.getvalue()


if __name__ == "__main__":
    main()
