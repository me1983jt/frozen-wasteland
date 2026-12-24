"""Build an index-only DAT from a local, compatible game installation."""

import argparse
from pathlib import Path
import struct
import tempfile
import zlib

ART_TYPES = ("items", "critters", "scenery", "walls", "tiles", "misc",
             "intrface", "inven", "heads", "backgrnd", "skilldex")
INDEX_PATHS = tuple(f"art\\{kind}\\{kind}.lst" for kind in ART_TYPES) + tuple(
    f"proto\\{kind}\\{kind}.lst" for kind in ART_TYPES[:6]) + ("scripts\\scripts.lst",)
RECORD = struct.Struct("<BIII")
FOOTER = struct.Struct("<II")
NUMBER = struct.Struct("<I")
MAX_INDEX_SIZE = 256 * 1024


def exact(stream, size):
    data = stream.read(size)
    if len(data) != size:
        raise ValueError("truncated DAT")
    return data


def read_indexes(path, wanted):
    selected = {}
    with path.open("rb") as stream:
        size = stream.seek(0, 2)
        if size < 12:
            raise ValueError(f"{path.name}: missing directory")
        stream.seek(size - FOOTER.size)
        tree_size, data_size = FOOTER.unpack(exact(stream, FOOTER.size))
        start = size - FOOTER.size - tree_size
        if not (12 <= data_size <= size and 4 <= tree_size <= data_size - 8):
            raise ValueError(f"{path.name}: invalid directory bounds")
        stream.seek(start)
        count, = NUMBER.unpack(exact(stream, NUMBER.size))
        if count > (tree_size - 4) // 18:
            raise ValueError(f"{path.name}: invalid entry count")
        for _ in range(count):
            length, = NUMBER.unpack(exact(stream, NUMBER.size))
            if not 1 <= length <= 4096 or stream.tell() + length + RECORD.size > size - 8:
                raise ValueError(f"{path.name}: invalid entry length")
            name = exact(stream, length).lower().replace(b"/", b"\\").decode("latin-1")
            compressed, raw_size, stored_size, offset = RECORD.unpack(exact(stream, RECORD.size))
            if wanted is not None and name not in wanted:
                continue
            if name in selected or compressed not in (0, 1) or not (
                    0 < raw_size <= MAX_INDEX_SIZE and 0 < stored_size <= MAX_INDEX_SIZE
                    and size - data_size + offset + stored_size <= start):
                raise ValueError(f"{path.name}: invalid index entry {name}")
            position = stream.tell()
            stream.seek(size - data_size + offset)
            data = exact(stream, stored_size)
            stream.seek(position)
            if compressed:
                codec = zlib.decompressobj()
                data = codec.decompress(data, raw_size + 1)
                if not codec.eof or codec.unused_data:
                    raise ValueError(f"{path.name}: invalid compressed index {name}")
            if len(data) != raw_size:
                raise ValueError(f"{path.name}: invalid index size {name}")
            selected[name] = data
        if stream.tell() != size - FOOTER.size:
            raise ValueError(f"{path.name}: invalid directory length")
    return selected


def encode_indexes(indexes):
    body = bytearray()
    directory = bytearray(NUMBER.pack(len(indexes)))
    for name, data in sorted(indexes.items()):
        key = name.encode("ascii")
        directory += NUMBER.pack(len(key)) + key
        directory += RECORD.pack(0, len(data), len(data), len(body))
        body += data
    return bytes(body + directory + FOOTER.pack(len(directory), len(body) + len(directory) + 8))


def build_pack(source_archives, coastal_patch, output):
    packaged = read_indexes(coastal_patch, INDEX_PATHS)
    missing = set(INDEX_PATHS) - packaged.keys()
    supplied = {}
    for archive in source_archives:
        supplied.update(read_indexes(archive, missing))
    unresolved = missing - supplied.keys()
    if unresolved:
        raise ValueError("missing indexes: " + ", ".join(sorted(unresolved)))
    if not supplied:
        raise ValueError("the Coastal patch already supplies every startup index")
    if any(output.resolve() == archive.resolve() for archive in (*source_archives, coastal_patch)):
        raise ValueError("output must differ from every input archive")
    with tempfile.NamedTemporaryFile(dir=output.parent, delete=False) as temporary:
        staged = Path(temporary.name)
        try:
            temporary.write(encode_indexes(supplied))
            temporary.close()
            if read_indexes(staged, missing) != supplied:
                raise ValueError("written index pack failed verification")
            staged.replace(output)
        finally:
            staged.unlink(missing_ok=True)
    return len(supplied)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archives", type=Path, nargs="+", help="source DATs, lowest priority first")
    parser.add_argument("--patch", type=Path, default=Path("Game-Data/patch001.dat"))
    parser.add_argument("--output", type=Path, default=Path("maine-indexes.dat"))
    args = parser.parse_args()
    try:
        count = build_pack(args.archives, args.patch, args.output)
    except (OSError, ValueError, zlib.error) as error:
        parser.exit(1, f"{error}\n")
    print(f"{args.output}: {count} startup indexes verified")


if __name__ == "__main__":
    main()
