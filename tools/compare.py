#!/usr/bin/env python3
"""compare.py — fold MKB result lines from multiple targets into one table.

Usage:
    # feed labelled files:  compare.py linux=linux.txt easyos=easyos.txt
    tools/compare.py linux=results/linux.txt easyos=results/easyos.txt

Each file holds lines like:
    MKB ipc_roundtrip total=.. ops=.. cyc_per_op=23789
Prints a cycles/op table: rows = benchmark, columns = target.
"""
import re, sys

def parse(path):
    out={}
    for line in open(path):
        m=re.search(r"MKB\s+(\S+)\s+total=(\d+)\s+ops=(\d+)\s+cyc_per_op=(\d+)", line)
        if m:
            out[m.group(1)] = int(m.group(4))
    return out

def main(argv):
    targets=[]
    for a in argv[1:]:
        name, _, path = a.partition("=")
        targets.append((name, parse(path)))
    benches=["ipc_roundtrip","ctx_switch","mem_copy_kib"]
    names=[n for n,_ in targets]
    print(f"{'benchmark':16}" + "".join(f"{n:>14}" for n in names))
    for b in benches:
        row=f"{b:16}"
        any_=False
        for _, d in targets:
            v = d.get(b) or d.get("mem_copy")
            if v is not None:
                any_=True; row+=f"{v:>14}"
            else:
                row+=f"{'-':>14}"
        if any_:
            print(row)

if __name__=="__main__":
    main(sys.argv)
