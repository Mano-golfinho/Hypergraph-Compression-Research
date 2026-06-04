#!/usr/bin/env python3
import os
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = REPO_ROOT / "data"


def ensure_parent(path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)


def convert_csv_lines_to_space_separated(src: Path, dst: Path) -> int:
    """Parse CSV hyperedges, remap node ids to 0..N-1 contiguous, write space-separated."""
    ensure_parent(dst)
    edges: list[list[int]] = []
    id_map: dict[int, int] = {}
    next_id = 0
    # First pass: build edges and mapping
    with src.open("r", encoding="utf-8") as fin:
        for line in fin:
            line = line.strip()
            if not line:
                continue
            parts = [p.strip() for p in line.split(",") if p.strip()]
            if not parts:
                continue
            edge: list[int] = []
            for p in parts:
                try:
                    v = int(p)
                except ValueError:
                    continue
                if v not in id_map:
                    id_map[v] = next_id
                    next_id += 1
                edge.append(id_map[v])
            if len(edge) >= 2:
                edges.append(edge)
    # Write normalized
    with dst.open("w", encoding="utf-8", newline="\n") as fout:
        for edge in edges:
            fout.write(" ".join(str(v) for v in edge) + "\n")
    return len(edges)


def convert_timestamped_simplex_to_space_separated(nverts_path: Path, simplices_path: Path, dst: Path) -> int:
    """Read timestamped simplex format, remap node ids to 0..N-1, write space-separated edges."""
    # Read counts per simplex
    with nverts_path.open("r", encoding="utf-8") as f:
        counts = [int(x.strip()) for x in f if x.strip()]
    # Read flattened vertex IDs
    flat_vertices: list[int] = []
    with simplices_path.open("r", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            try:
                flat_vertices.append(int(line))
            except ValueError:
                continue
    # Build mapping
    id_map: dict[int, int] = {}
    next_id = 0
    for v in flat_vertices:
        if v not in id_map:
            id_map[v] = next_id
            next_id += 1
    # Chunk according to counts and write remapped
    ensure_parent(dst)
    idx = 0
    written = 0
    with dst.open("w", encoding="utf-8", newline="\n") as out:
        for c in counts:
            if c <= 0:
                out.write("\n")
                written += 1
                continue
            chunk = flat_vertices[idx: idx + c]
            idx += c
            if not chunk:
                out.write("\n")
            else:
                out.write(" ".join(str(id_map[v]) for v in chunk) + "\n")
            written += 1
    return written


def main() -> None:
    # MaAn: CSV -> data/MaAn/normalized (space-separated, 0-based contiguous ids)
    # WaTr: CSV -> data/WaTr/normalized
    # TaAU: timestamped simplices -> data/TaAU/normalized
    tasks = []

    # MaAn
    maan_src = DATA_DIR / "MaAn" / "hyperedges-mathoverflow-answers.txt"
    maan_dst = DATA_DIR / "MaAn" / "normalized"
    tasks.append(("MaAn", maan_src, maan_dst))

    # WaTr
    watr_src = DATA_DIR / "WaTr" / "hyperedges-walmart-trips.txt"
    watr_dst = DATA_DIR / "WaTr" / "normalized"
    tasks.append(("WaTr", watr_src, watr_dst))

    # TaAU
    taau_nverts = DATA_DIR / "TaAU" / "tags-ask-ubuntu-nverts.txt"
    taau_simplices = DATA_DIR / "TaAU" / "tags-ask-ubuntu-simplices.txt"
    taau_dst = DATA_DIR / "TaAU" / "normalized"

    results = []

    # Convert MaAn and WaTr (CSV lines with remapping)
    for name, src, dst in tasks:
        if not src.exists():
            results.append((name, 0, f"missing source: {src}"))
            continue
        written = convert_csv_lines_to_space_separated(src, dst)
        results.append((name, written, str(dst)))

    # Convert TaAU (timestamped simplices with remapping)
    if taau_nverts.exists() and taau_simplices.exists():
        written = convert_timestamped_simplex_to_space_separated(taau_nverts, taau_simplices, taau_dst)
        results.append(("TaAU", written, str(taau_dst)))
    else:
        missing = []
        if not taau_nverts.exists():
            missing.append(str(taau_nverts))
        if not taau_simplices.exists():
            missing.append(str(taau_simplices))
        results.append(("TaAU", 0, "missing: " + ", ".join(missing)))

    # No further copying needed; files are already at data/<basename>/normalized

    # Print a brief summary
    for name, count, info in results:
        print(f"{name}: wrote {count} hyperedges -> {info}")


if __name__ == "__main__":
    main()


