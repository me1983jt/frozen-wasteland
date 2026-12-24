"""Report archive ownership of the indexes the engine opens at startup."""

from improve_district_surfaces import path, read


def main():
    files = read(path.read_bytes())
    art_types = (
        "items", "critters", "scenery", "walls", "tiles", "misc",
        "intrface", "inven", "heads", "backgrnd", "skilldex",
    )
    indexes = [f"art\\{kind}\\{kind}.lst" for kind in art_types]
    indexes.extend(f"proto\\{kind}\\{kind}.lst" for kind in art_types[:6])
    indexes.append("scripts\\scripts.lst")

    for index in indexes:
        status = "packaged" if index in files else "external"
        print(f"{status:8} {index}")
    owned = sum(index in files for index in indexes)
    print(f"{owned}/{len(indexes)} startup indexes in {path.name}")


if __name__ == "__main__":
    main()
