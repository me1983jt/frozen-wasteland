"""Verify archive priority and preserve numeric ID rows in startup lists."""

from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from build_startup_indexes import INDEX_PATHS, build_pack, encode_indexes, read_indexes


def main():
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        master, official, coastal, output = (
            root / name for name in ("master.dat", "patch000.dat", "patch001.dat", "maine-indexes.dat")
        )
        lists = {name: b"first.frm\r\n\r\nthird.frm,7\r\n" for name in INDEX_PATHS}
        master.write_bytes(encode_indexes({**lists, "art\\unused.frm": b"ignored"}))
        override = b"patched.frm,4\r\n\r\nthird.frm\r\n"
        official.write_bytes(encode_indexes({INDEX_PATHS[0]: override}))
        coastal.write_bytes(encode_indexes({INDEX_PATHS[-1]: b"native.int\n"}))
        assert build_pack([master, official], coastal, output) == 17
        expected = dict(lists)
        expected[INDEX_PATHS[0]] = override
        del expected[INDEX_PATHS[-1]]
        assert read_indexes(output, INDEX_PATHS) == expected
        assert output.read_bytes() == encode_indexes(expected)

        original = output.read_bytes()
        try:
            build_pack([official], coastal, output)
        except ValueError as error:
            assert "missing indexes:" in str(error)
        else:
            raise AssertionError("built a pack with missing data")
        assert output.read_bytes() == original

    print("Startup index pack preserves row positions and archive priority")


if __name__ == "__main__":
    main()
