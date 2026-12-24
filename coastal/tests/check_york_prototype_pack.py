"""Verify the York prototype pack carries only the traced records."""

from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from build_startup_indexes import encode_indexes, read_indexes
from build_york_prototypes import YORK_MARKET_ITEMS, build_pack


def main():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        base = root / "master.dat"
        patch = root / "patch000.dat"
        trace = root / "trace.log"
        output = root / "maine-york-prototypes.dat"
        scenery = r"proto\scenery\00000317.pro"
        unobserved = r"proto\walls\00000010.pro"
        original = bytes.fromhex("0200013c00004a3802000106")
        override = original + b"fixture"
        base.write_bytes(encode_indexes({scenery: original, unobserved: b"unused"}))
        patch.write_bytes(encode_indexes({scenery: override}))
        trace.write_text(f"INFO: MFW asset source\tarchive\tpatch000.dat\t{scenery}\n"
                         "INFO: MFW asset source\tarchive\tmaster.dat\tart\\scenery\\tree1.frm\n")
        assert build_pack([trace], [base, patch], output) == 1
        assert read_indexes(output, {scenery, unobserved}) == {scenery: override}
        assert output.read_bytes() == encode_indexes({scenery: override})

        before = output.read_bytes()
        patch.write_bytes(encode_indexes({scenery: bytes([3]) + original[1:]}))
        try:
            build_pack([trace], [base, patch], output)
        except ValueError as error:
            assert "category" in str(error)
        else:
            raise AssertionError("incorrectly accepted a wall as scenery")
        assert output.read_bytes() == before

        market = {path: pid.to_bytes(4, "big") + bytes(8) for path, pid in YORK_MARKET_ITEMS.items()}
        base.write_bytes(encode_indexes({scenery: original, unobserved: b"unused", **market}))
        patch.write_bytes(encode_indexes({scenery: override}))
        assert build_pack([trace], [base, patch], output, include_market=True) == 6
        assert read_indexes(output, {scenery, unobserved, *market}) == {scenery: override, **market}

        before = output.read_bytes()
        existing = root / "existing.dat"
        existing.write_bytes(encode_indexes({scenery: override}))
        assert build_pack([], [base], output, include_market=True, extend=existing) == 6
        assert read_indexes(output, None) == {scenery: override, **market}

        first = next(iter(market))
        patch.write_bytes(encode_indexes({first: (999).to_bytes(4, "big") + bytes(8)}))
        try:
            build_pack([trace], [base, patch], output, include_market=True)
        except ValueError as error:
            assert "item ID" in str(error)
        else:
            raise AssertionError("incorrectly accepted a different market item ID")
        assert output.read_bytes() == before


if __name__ == "__main__":
    main()
