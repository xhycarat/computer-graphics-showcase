
from argparse import ArgumentParser
from dataclasses import dataclass
from math import isfinite, log
from pathlib import Path
import os
import tempfile

import numpy as np

SCALAR_TYPES = {
    "char": "i1", "uchar": "u1", "short": "<i2", "ushort": "<u2",
    "int": "<i4", "uint": "<u4", "float": "<f4", "double": "<f8",
}
CHUNK_SIZE = 65_536


@dataclass(frozen=True)
class VertexTable:
    header: list
    vertex_line: int
    count: int
    offset: int
    dtype: np.dtype


def read_vertex_table(path):
    """Read the layout of a vertex-only, little-endian Gaussian PLY."""
    with path.open("rb") as stream:
        lines = []
        fields = []
        vertex_line = None
        count = None
        binary = False
        if stream.readline() != b"ply\n":
            stream.seek(0)
            if stream.readline().rstrip(b"\r\n") != b"ply":
                raise ValueError("Not a PLY file")
        lines.append("ply")

        for _ in range(2_048):
            raw = stream.readline(8_193)
            if not raw or len(raw) > 8_192:
                raise ValueError("Invalid or oversized PLY header")
            line = raw.decode("ascii").strip()
            tokens = line.split()
            if tokens == ["format", "binary_little_endian", "1.0"] and not binary:
                binary = True
            elif tokens[:2] == ["element", "vertex"] and len(tokens) == 3 and count is None:
                vertex_line = len(lines)
                count = int(tokens[2])
            elif tokens[:1] == ["property"] and len(tokens) == 3 and tokens[1] in SCALAR_TYPES and count is not None:
                fields.append((tokens[2], SCALAR_TYPES[tokens[1]]))
            elif tokens[:1] in (["comment"], ["obj_info"]):
                pass
            elif line == "end_header":
                lines.append(line)
                break
            else:
                raise ValueError("Expected one vertex element with scalar properties in a little-endian PLY")
            lines.append(line)
        else:
            raise ValueError("PLY header has no end_header")

        offset = stream.tell()

    dtype = np.dtype(fields)
    if not binary or count is None or count <= 0 or "opacity" not in dtype.names:
        raise ValueError("A non-empty binary PLY with a vertex opacity field is required")
    if dtype["opacity"].kind != "f":
        raise ValueError("The opacity property must contain floating-point logits")
    if path.stat().st_size != offset + count * dtype.itemsize:
        raise ValueError("File size does not match the declared vertex data")
    return VertexTable(lines, vertex_line, count, offset, dtype)


def prune(source, destination, threshold):
    if not isfinite(threshold) or not 0 < threshold < 1:
        raise ValueError("Threshold must be strictly between 0 and 1")
    source = source.resolve(strict=True)
    if destination is not None:
        destination = destination.resolve()
        if destination.exists():
            raise FileExistsError(f"Output already exists: {destination}")

    table = read_vertex_table(source)
    logits_cutoff = log(threshold / (1.0 - threshold))
    vertices = np.memmap(source, dtype=table.dtype, mode="r", offset=table.offset, shape=(table.count,))
    kept = int(np.count_nonzero(vertices["opacity"] > logits_cutoff))
    if destination is not None:
        table.header[table.vertex_line] = f"element vertex {kept}"
        pending = None
        try:
            with tempfile.NamedTemporaryFile("wb", dir=destination.parent, delete=False) as stream:
                pending = Path(stream.name)
                stream.write(("\n".join(table.header) + "\n").encode("ascii"))
                for start in range(0, table.count, CHUNK_SIZE):
                    block = vertices[start:start + CHUNK_SIZE]
                    stream.write(block[block["opacity"] > logits_cutoff].tobytes())
            if destination.exists():
                raise FileExistsError(f"Output already exists: {destination}")
            os.link(pending, destination)
        finally:
            if pending is not None:
                pending.unlink(missing_ok=True)
    return table.count, kept


def main():
    parser = ArgumentParser(description="Filter a trained 3D Gaussian Splatting PLY by opacity.")
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path, nargs="?", help="Leave out to count the retained vertices only")
    parser.add_argument("--threshold", type=float, default=0.05)
    args = parser.parse_args()
    try:
        original, retained = prune(args.input, args.output, args.threshold)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Error: {error}\n")
    print(f"{retained:,} of {original:,} Gaussians retained ({1.0 - retained / original:.2%} removed)")


if __name__ == "__main__":
    main()

