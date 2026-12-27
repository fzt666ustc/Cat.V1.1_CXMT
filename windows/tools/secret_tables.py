"""Lossless, offline editor for the 60 Hz desktop cat data. Python 3.9+, stdlib.
Run 'verify' to round-trip the two .inc files (optionally against a 10913 src
directory), 'export DIR' to get editable integer JSON, or 'pack DIR' to rebuild.
Ordinary C++ builds and Cat itself do not require Python or the JSON files.
"""
import argparse
from itertools import groupby
import json
from pathlib import Path
import re
from struct import pack, unpack_from

SRC = Path(__file__).resolve().parents[1] / "src"
ART, POSE = "SecretArtData.inc", "SecretTracks.inc"
ARGS = (0,0,0,2,2,1,1,0,0,2,2,1,2,2,6,4,0,0,4,4,4,0,0,0,0,4,5,7,3,2)


def require(condition, error):
    if not condition:
        raise ValueError(error)


def array(text, name, width=1):
    data = text.split(name + "[] = {", 1)[1].split("};", 1)[0]
    values = list(map(int, re.findall(r"-?\d+", data)))
    if width == 1:
        return values
    require(len(values) % width == 0, name)
    return [values[i:i+width] for i in range(0, len(values), width)]


# Generated payloads repeat in long runs. Wider rows compress better
# in the complete source ZIP without changing any compiled bytes.
PAYLOAD_WIDTH = 320


def emit(kind, name, values, width):
    items = ["{" + ",".join(map(str, v)) + "}" if isinstance(v, (list, tuple))
             else str(v) for v in values]
    lines = [",".join(items[i:i+width]) + "," for i in range(0, len(items), width)]
    return f"inline constexpr {kind} {name}[] = {{\n" + "\n".join(lines) + "\n};\n"


def var(n):
    require(0 <= n <= 65535, "unsigned 16-bit value")
    while n >= 128:
        yield (n & 127) | 128
        n >>= 7
    yield n


def take(it):
    n = 0
    for shift in (0, 7, 14):
        b = next(it)
        n |= (b & 127) << shift
        if b < 128 and n <= 65535:
            return n
    raise ValueError("invalid 16-bit varint")


def signed(n):
    return ((n + 32768) & 65535) - 32768


def delta(n):
    n = signed(n)
    return var(n*2 if n >= 0 else -2*n-1)


def diff(it):
    n = take(it)
    return (n >> 1) ^ -(n & 1)


def shrink(data):
    # Independent layer blocks. Each token is literals (1..64) or a copy
    # from an earlier position in this block, with an 8- or 16-bit distance.
    positions = {}
    pos = start = 0
    out = bytearray()

    def literals(end):
        for i in range(start, end, 64):
            run = data[i:min(i+64, end)]
            out.append(len(run)-1)
            out.extend(run)

    while pos < len(data):
        length = 0
        limit = min(131, len(data)-pos)
        if limit >= 4:
            for i in reversed(positions.get(data[pos:pos+4], [])[-256:]):
                if pos-i > 65535:
                    break
                if data[i+length] != data[pos+length]:
                    continue
                n = max(4, length+1)
                if data[i:i+n] != data[pos:pos+n]:
                    continue
                while n < limit and data[i+n] == data[pos+n]:
                    n += 1
                length, distance = n, pos-i
                if length == limit:
                    break
        if length:
            literals(pos)
            if distance <= 256 and length < 68:
                out.extend([length+60, distance-1])
            else:
                out.extend(pack("<BH", length+124, distance))
            start = pos+length
        else:
            length = 1
        for i in range(pos, pos+length):
            positions.setdefault(data[i:i+4], []).append(i)
        pos += length
    literals(pos)
    return bytes(out)


def expand(data):
    out = bytearray()
    it = iter(data)
    for code in it:
        if code < 64:
            for _ in range(code+1):
                out.append(next(it))
        else:
            if code < 128:
                distance, count = next(it)+1, code-60
            else:
                distance, count = next(it) | (next(it) << 8), code-124
            require(0 < distance <= len(out), "invalid reference")
            for _ in range(count):
                out.append(out[-distance])
    return out


def check_frame(frame):
    depth = peak = groups = pos = 0
    while pos < len(frame):
        op = frame[pos]
        require(0 < op < len(ARGS), "unknown vector opcode")
        depth += (op == 1) - (op == 2)
        groups += (op == 7) - (op == 8)
        peak = max(depth, peak)
        require(depth >= 0 and 0 <= groups <= 1, "unbalanced drawing state")
        pos += 1 + ARGS[op]
    require(pos == len(frame) and depth == groups == 0, "invalid vector frame")
    return peak+1


def encode_art(layers):
    require(len(layers) == 140, "two layers per move")
    tracks, payload = [], bytearray()
    max_words = max_depth = max_block = max_cols = max_samples = 1
    for index, frames in enumerate(layers):
        raw = bytearray()
        for words, same_size in groupby(frames, len):
            group = list(same_size)
            max_words = max(max_words, words)
            for frame in group:
                max_depth = max(max_depth, check_frame(frame))
            # Keep one absolute base. Only changing coordinates need a curve.
            # Equal displacements share samples even at different origins.
            columns, curves = bytearray(), bytearray()
            seen = {}
            count = end = 0
            for i, col in enumerate(zip(*group)):
                if len(set(col)) == 1:
                    continue
                motion = tuple(signed(x-y) for x,y in zip(col[1:], col))
                columns.extend(var(i-end))
                end = i+1
                columns.extend(var(count-seen[motion] if motion in seen else 0))
                if motion not in seen:
                    seen[motion] = count
                    previous = 0
                    for step in motion:
                        curves.extend(delta(step-previous))
                        previous = step
                count += 1
            raw.extend(pack("<HHHHI", len(group), words, count, len(columns), len(curves)))
            raw.extend(pack(f"<{words}H", *group[0]))
            raw.extend(columns)
            raw.extend(curves)
            max_cols = max(max_cols, count)
            max_samples = max(max_samples, len(seen)*(len(group)-1))
        block = shrink(bytes(raw))
        require(len(block) < 65536 and len(frames) < 65536, "layer too large")
        tracks.append([len(payload), len(frames), len(block), index % 2] if frames else [0]*4)
        payload.extend(block)
        max_block = max(max_block, len(raw))
    return ("// 60 Hz vector layers. Rebuild with windows/tools/secret_tables.py.\n"
            f"inline constexpr unsigned MaxDepth = {max_depth}, MaxWords = {max_words};\n"
            f"inline constexpr unsigned MaxBlock = {max_block}, MaxCols = {max_cols}, MaxSamples = {max_samples};\n"
            + emit("Track", "Tracks", tracks, 6) + emit("unsigned char", "ArtBytes", payload, PAYLOAD_WIDTH))


def decode_art(text):
    if "Deltas[]" in text:  # Legacy 10913, retained for migration and comparison.
        data = array(text, "Deltas")
        for offset, frames in array(text, "Tracks", 2):
            prev, layer = [], []
            for _ in range(frames):
                n = data[offset]
                offset += 1
                f = []
                while len(f) < n:
                    keep, append = divmod(data[offset], 32)
                    offset += 1
                    f.extend(prev[len(f):len(f)+keep])
                    f.extend(data[offset:offset+append])
                    offset += append
                require(len(f) == n, "legacy frame length")
                layer.append(f)
                prev = f
            yield layer
        return
    payload = bytes(array(text, "ArtBytes"))
    for index, (offset, frames, size, slot) in enumerate(array(text, "Tracks", 4)):
        require(not frames or index % 2 == slot, "layer slot")
        data = expand(payload[offset:offset+size])
        layer, pos = [], 0
        while pos < len(data):
            count, words, cols, ni, nc = unpack_from("<HHHHI", data, pos)
            pos += 12
            base = list(unpack_from(f"<{words}H", data, pos))
            pos += words*2
            ix, curves = iter(data[pos:pos+ni]), iter(data[pos+ni:pos+ni+nc])
            pos += ni+nc
            group = [base.copy() for _ in range(count)]
            motions = []
            col = -1
            for _ in range(cols):
                col += 1+take(ix)
                ref = take(ix)
                if ref:
                    motion = motions[-ref]
                else:
                    step = displacement = 0
                    motion = []
                    for _ in range(count-1):
                        step += diff(curves)
                        displacement += step
                        motion.append(displacement)
                motions.append(motion)
                for j, displacement in enumerate(motion, 1):
                    group[j][col] = (base[col]+displacement) & 65535
            require(not list(ix) and not list(curves), "trailing column data")
            layer.extend(group)
        require(len(layer) == frames and pos == len(data), "frame count")
        yield layer


def joint_data(doc, decode=False):
    # Predict the next sample using the preceding slope; integer remainders
    # restore every original time/value pair before Cat interpolates as usual.
    if decode:
        times, values = iter(doc["TickGaps"]), iter(doc["Residuals"])
    else:
        times, values = bytearray(), bytearray()
    keys = []
    for start, count, channel in doc["tracks"]:
        require(start == len(keys) and count and 0 <= channel < 45, "invalid joint track")
        t = v = velocity = 0
        gap = 1
        for j in range(count):
            if decode:
                dt = take(times)
            else:
                tick, value = doc["keys"][start+j]
                dt = tick-t
                times.extend(var(dt))
            require(0 <= t+dt <= 65535 and (j == 0 or dt > 0), "invalid ticks")
            prediction = v + (abs(velocity)*dt + gap//2)//gap * (-1 if velocity < 0 else 1)
            if decode:
                value = signed(prediction + diff(values))
            else:
                values.extend(delta(value-prediction))
            require(-32768 <= value <= 32767, "invalid joint value")
            keys.append([t+dt, value])
            velocity = value-v if j else 0
            t, v, gap = t+dt, value, max(1, dt)
    if decode:
        require(not list(times) and not list(values), "trailing joint data")
        return keys
    require(keys == doc["keys"] and len(keys) <= 65535, "key offsets")
    return times, values


def encode_pose(doc):
    times, values = joint_data(doc)
    ranges, scales = doc["ranges"], doc["scales"]
    require(len(ranges) == 71 and ranges[0] == 0 and ranges[-1] == len(doc["tracks"])
            and sorted(ranges) == ranges and len(doc["tracks"]) <= 65535, "move index")
    require(len(scales) == 45 and 0 < min(scales) <= max(scales) <= 65535, "joint scales")
    return ("// Original 60 Hz joint keys. Rebuild with windows/tools/secret_tables.py.\n"
            f'inline constexpr unsigned KeyCount = {len(doc["keys"])};\n'
            + emit("uint16_t", "ranges", ranges, 12) + emit("uint16_t", "scales", scales, 12)
            + emit("Track", "tracks", doc["tracks"], 9)
            + emit("unsigned char", "TickGaps", times, PAYLOAD_WIDTH)
            + emit("unsigned char", "Residuals", values, PAYLOAD_WIDTH))


def decode_pose(text):
    doc = {n:array(text,n,w) for n,w in (("ranges",1),("scales",1),("tracks",3))}
    if "keys[]" in text:
        doc["keys"] = array(text, "keys", 2)
    else:
        doc["keys"] = joint_data({**doc, "TickGaps":array(text, "TickGaps"),
                                  "Residuals":array(text, "Residuals")}, True)
    return doc


def read(folder):
    return (list(decode_art((folder/ART).read_text(encoding="utf-8"))),
            decode_pose((folder/POSE).read_text(encoding="utf-8")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("verify", "export", "pack"))
    parser.add_argument("directory", type=Path, nargs="?")
    parser.add_argument("--src", type=Path, default=SRC)
    parser.add_argument("--against", type=Path, help="reference windows/src directory")
    args = parser.parse_args()
    folder = args.directory
    names = [f"m{i//2}-{i%2}.json" for i in range(140)] + ["joints.json"]
    if args.action == "pack":
        require(folder is not None, "pack needs a JSON directory")
        *layers, pose = (json.loads((folder/n).read_text()) for n in names)
    else:
        layers, pose = read(args.src)
    if args.against:
        require((layers, pose) == read(args.against), "reference differs")
    if args.action == "export":
        require(folder is not None, "export needs a destination")
        folder.mkdir(exist_ok=False, parents=True)
        for name, data in zip(names, [*layers, pose]):
            (folder/name).write_text(json.dumps(data, separators=(",", ":"))+"\n")
    art, tracks = encode_art(layers), encode_pose(pose)
    require(list(decode_art(art)) == layers and decode_pose(tracks) == pose, "round trip failed")
    for name, text in [(ART, art), (POSE, tracks)]:
        if args.action == "pack":
            args.src.mkdir(exist_ok=True, parents=True)
            (args.src/name).write_bytes(text.encode())
        elif args.action == "verify":
            require(text == (args.src/name).read_text(encoding="utf-8"), "noncanonical "+name)
    print("Verified", len(layers), "layers,", sum(map(len, layers)), "stored frames,",
          sum(len(f) for l in layers for f in l), "words,", len(pose["keys"]), "joint keys")


if __name__ == "__main__":
    main()
