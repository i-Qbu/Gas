#!/usr/bin/env python3
"""Independent reference for the GAS-001 recurrence. Not used by the C++ program."""

from __future__ import annotations

import argparse
import sys

FNV_OFFSET = 14695981039346656037
FNV_PRIME = 1099511628211
MASK64 = (1 << 64) - 1


def fnv1a64(data: bytes, h: int = FNV_OFFSET) -> int:
    for b in data:
        h ^= b
        h = (h * FNV_PRIME) & MASK64
    return h


def parse_items(path: str, magic: str) -> tuple[str, list[int]]:
    with open(path, "r", encoding="utf-8") as f:
        lines = [ln.rstrip("\n") for ln in f]
    if not lines or lines[0] != f"{magic} 1":
        raise SystemExit(f"oracle: bad magic in {path}")
    input_id = None
    items: list[int] = []
    for line in lines[1:]:
        if not line:
            continue
        if line.startswith("id "):
            input_id = line[3:]
        elif line.startswith("item "):
            items.append(int(line[5:], 10))
        else:
            raise SystemExit(f"oracle: bad line in {path}: {line}")
    if not input_id:
        raise SystemExit(f"oracle: missing id in {path}")
    return input_id, items


def canonical_input(input_id: str, items: list[int]) -> bytes:
    parts = [f"id {input_id}\n"]
    for x in items:
        parts.append(f"item {x}\n")
    return "".join(parts).encode("utf-8")


def apply_all(items: list[int], state=None):
    if state is None:
        steps, acc, mix, trace = 0, 0, FNV_OFFSET, []
    else:
        steps, acc, mix, trace = state
        trace = list(trace)
    for x in items:
        steps += 1
        acc += x
        mix ^= x & 0xFFFFFFFF
        mix = (mix * FNV_PRIME) & MASK64
        mix ^= steps
        trace.append(x)
    return steps, acc, mix, trace


def parse_result(path: str) -> dict:
    fields = {}
    with open(path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("GAS001-RESULT"):
                continue
            key, _, value = line.partition(" ")
            fields[key] = value
    return fields


def parse_checkpoint(path: str) -> dict:
    with open(path, "rb") as f:
        raw = f.read()
    text = raw.decode("utf-8")
    lines = text.splitlines()
    if not lines or not lines[-1].startswith("checksum "):
        raise SystemExit("oracle: checkpoint missing checksum")
    body = "".join(ln + "\n" for ln in lines[:-1]).encode("utf-8")
    recorded = int(lines[-1].split(" ", 1)[1], 16)
    actual = fnv1a64(body)
    fields = {"checksum_ok": recorded == actual, "checksum": recorded, "checksum_actual": actual}
    for line in lines:
        key, _, value = line.partition(" ")
        fields[key] = value
    return fields


def fmt_state(steps, acc, mix, trace) -> str:
    trace_s = " ".join(str(x) for x in trace)
    return (
        f"steps {steps}\n"
        f"acc {acc}\n"
        f"mix {mix:016x}\n"
        f"trace_len {len(trace)}\n"
        f"trace {trace_s}\n"
    )


def cmd_expect(args) -> int:
    _, prefix = parse_items(args.prefix, "GAS001-INPUT")
    items = list(prefix)
    if args.cont:
        _, cont = parse_items(args.cont, "GAS001-CONT")
        items.extend(cont)
    steps, acc, mix, trace = apply_all(items)
    sys.stdout.write(fmt_state(steps, acc, mix, trace))
    return 0


def cmd_prefix_state(args) -> int:
    input_id, prefix = parse_items(args.prefix, "GAS001-INPUT")
    steps, acc, mix, trace = apply_all(prefix)
    h = fnv1a64(canonical_input(input_id, prefix))
    sys.stdout.write(f"input_id {input_id}\n")
    sys.stdout.write(f"input_hash {h:016x}\n")
    sys.stdout.write(fmt_state(steps, acc, mix, trace))
    return 0


def cmd_check_result(args) -> int:
    _, prefix = parse_items(args.prefix, "GAS001-INPUT")
    items = list(prefix)
    if args.cont:
        _, cont = parse_items(args.cont, "GAS001-CONT")
        items.extend(cont)
    if args.values:
        items = [int(x, 10) for x in args.values.split(",") if x]
        # values-only mode ignores prefix items when --values is set and --prefix is '-'
    steps, acc, mix, trace = apply_all(items)
    got = parse_result(args.result)
    expect = {
        "status": "ok",
        "steps": str(steps),
        "acc": str(acc),
        "mix": f"{mix:016x}",
        "trace_len": str(len(trace)),
        "trace": " ".join(str(x) for x in trace),
    }
    bad = []
    for k, v in expect.items():
        if got.get(k) != v:
            bad.append(f"{k}: got {got.get(k)!r} expected {v!r}")
    if bad:
        print("ORACLE_MISMATCH " + args.result)
        for line in bad:
            print(line)
        return 1
    print("ORACLE_MATCH " + args.result)
    return 0


def cmd_check_values(args) -> int:
    items = [int(x, 10) for x in args.values.split(",") if x]
    steps, acc, mix, trace = apply_all(items)
    # observe line: OK steps=N acc=N mix=HEX last_seq=N pid=N
    fields = {}
    for tok in args.observe.split():
        if "=" in tok:
            k, v = tok.split("=", 1)
            fields[k] = v
    bad = []
    if fields.get("steps") != str(steps):
        bad.append(f"steps: got {fields.get('steps')} expected {steps}")
    if fields.get("acc") != str(acc):
        bad.append(f"acc: got {fields.get('acc')} expected {acc}")
    if fields.get("mix") != f"{mix:016x}":
        bad.append(f"mix: got {fields.get('mix')} expected {mix:016x}")
    if bad:
        print("ORACLE_MISMATCH observe")
        for line in bad:
            print(line)
        return 1
    print(f"ORACLE_MATCH observe steps={steps} acc={acc} mix={mix:016x}")
    return 0


def cmd_check_ckpt(args) -> int:
    input_id, prefix = parse_items(args.prefix, "GAS001-INPUT")
    steps, acc, mix, trace = apply_all(prefix)
    h = fnv1a64(canonical_input(input_id, prefix))
    ck = parse_checkpoint(args.checkpoint)
    bad = []
    if not ck["checksum_ok"]:
        bad.append("checksum mismatch")
    if ck.get("point") != "after_prefix":
        bad.append(f"point {ck.get('point')}")
    if ck.get("input_id") != input_id:
        bad.append("input_id")
    if ck.get("input_hash") != f"{h:016x}":
        bad.append("input_hash")
    if ck.get("steps") != str(steps):
        bad.append("steps")
    if ck.get("acc") != str(acc):
        bad.append("acc")
    if ck.get("mix") != f"{mix:016x}":
        bad.append("mix")
    if ck.get("trace") != " ".join(str(x) for x in trace):
        bad.append("trace")
    if ck.get("trace_len") != str(len(trace)):
        bad.append("trace_len")
    if bad:
        print("ORACLE_MISMATCH checkpoint")
        for line in bad:
            print(line)
        return 1
    print("ORACLE_MATCH checkpoint")
    return 0


def main() -> int:
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest="cmd", required=True)

    e = sub.add_parser("expect")
    e.add_argument("--prefix", required=True)
    e.add_argument("--cont")
    e.set_defaults(func=cmd_expect)

    ps = sub.add_parser("prefix-state")
    ps.add_argument("--prefix", required=True)
    ps.set_defaults(func=cmd_prefix_state)

    cr = sub.add_parser("check-result")
    cr.add_argument("--prefix", required=True)
    cr.add_argument("--cont")
    cr.add_argument("--result", required=True)
    cr.set_defaults(func=cmd_check_result)

    cv = sub.add_parser("check-values")
    cv.add_argument("--values", required=True)
    cv.add_argument("--observe", required=True)
    cv.set_defaults(func=cmd_check_values)

    cc = sub.add_parser("check-ckpt")
    cc.add_argument("--prefix", required=True)
    cc.add_argument("--checkpoint", required=True)
    cc.set_defaults(func=cmd_check_ckpt)

    args = p.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
