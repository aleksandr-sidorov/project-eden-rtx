"""Pure-Python USDC (OpenUSD crate) inspector for RTX Remix captures.

Zero external dependencies (no pxr/OpenUSD Python package required).
Decompresses the LZ4 TOKENS section to quickly list materials, meshes, textures, and lights
in any Remix capture .usd or material .usd file.
"""
import argparse
import os
import struct
import sys


def lz4_decompress(src: bytes, out_len: int) -> bytes:
    out = bytearray()
    i = 0
    n = len(src)
    while i < n and len(out) < out_len:
        token = src[i]
        i += 1
        lit_len = token >> 4
        if lit_len == 15:
            while True:
                b = src[i]
                i += 1
                lit_len += b
                if b != 255:
                    break
        out.extend(src[i : i + lit_len])
        i += lit_len
        if i >= n or len(out) >= out_len:
            break
        offset = src[i] | (src[i + 1] << 8)
        i += 2
        match_len = (token & 0x0F) + 4
        if match_len == 19:
            while True:
                b = src[i]
                i += 1
                match_len += b
                if b != 255:
                    break
        start = len(out) - offset
        for k in range(match_len):
            out.append(out[start + k])
    return bytes(out)


def read_usdc_tokens(path: str) -> list[str]:
    with open(path, "rb") as f:
        data = f.read()
    if not data.startswith(b"PXR-USDC"):
        # Plain ASCII .usda fallback
        return data.decode("utf-8", errors="replace").splitlines()
    toc_off = struct.unpack_from("<Q", data, 16)[0]
    num_sec = struct.unpack_from("<Q", data, toc_off)[0]
    pos = toc_off + 8
    for _ in range(num_sec):
        name = data[pos : pos + 16].split(b"\x00", 1)[0].decode("ascii")
        start, _size = struct.unpack_from("<QQ", data, pos + 16)
        pos += 32
        if name == "TOKENS":
            _num_tok, uncomp_sz, comp_sz = struct.unpack_from("<QQQ", data, start)
            body = data[start + 24 : start + 24 + comp_sz]
            if body[0] == 0:
                dec = lz4_decompress(body[1:], uncomp_sz)
            else:
                nchunks = body[0]
                p2 = 1
                dec = bytearray()
                for _c in range(nchunks):
                    csz = struct.unpack_from("<I", body, p2)[0]
                    p2 += 4
                    dec.extend(lz4_decompress(body[p2 : p2 + csz], uncomp_sz))
                    p2 += csz
                dec = bytes(dec)
            return [t.decode("utf-8", errors="replace") for t in dec.split(b"\x00") if t]
    return []


def main() -> int:
    parser = argparse.ArgumentParser(description="Inspect tokens/prims inside a Remix USDC capture.")
    parser.add_argument("usd_path", help="Path to a .usd capture, material, or mesh file")
    parser.add_argument("--filter", default="", help="Optional substring filter on non-rtx tokens")
    parser.add_argument("--all", action="store_true", help="Print all non-rtx tokens instead of categorized summary")
    args = parser.parse_args()

    if not os.path.isfile(args.usd_path):
        print(f"[ERROR] Not found: {args.usd_path}", file=sys.stderr)
        return 1

    toks = [t for t in read_usdc_tokens(args.usd_path) if not t.startswith("rtx.")]
    if args.filter:
        toks = [t for t in toks if args.filter.lower() in t.lower()]

    if args.all or args.filter:
        for t in toks:
            print(t)
        return 0

    mats = sorted(set(t for t in toks if t.startswith("mat_")))
    meshes = sorted(set(t for t in toks if t.startswith("mesh_") or "/mesh_" in t))
    lights = sorted(set(t for t in toks if t.startswith("light_")))
    insts = sorted(set(t for t in toks if t.startswith("inst_")))

    print(f"File: {args.usd_path}")
    print(f"  Materials ({len(mats)}): {', '.join(mats[:10])}{' ...' if len(mats) > 10 else ''}")
    print(f"  Meshes    ({len(meshes)}): {', '.join(meshes[:10])}{' ...' if len(meshes) > 10 else ''}")
    print(f"  Instances ({len(insts)})")
    print(f"  Lights    ({len(lights)}): {', '.join(lights[:10])}{' ...' if len(lights) > 10 else ''}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
