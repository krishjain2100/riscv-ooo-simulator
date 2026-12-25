"""Measures how much each part of the hardware affects performance.

Run with `make experiments`. Writes results.csv and the charts next to this file.
"""
import csv
import os
import re
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent

PROGRAMS = {"quicksort": "quicksort", "matmul": "matrix multiply", "primes": "prime sieve",
            "queens": "queens", "crc32": "checksum", "nbody": "n-body", "coremark": "CoreMark"}
ROB_SIZES = [1, 2, 4, 8, 16, 32, 64]
DCACHE_SIZES = [512, 1024, 2048, 4096, 8192, 16384, 32768]
WIDTHS = [1, 2, 3, 4]
CHANGES = {
    "Every cache access hits": ["--perfect-caches"],
    "Main memory takes 10 cycles, not 20": ["--mem-lat", "10"],
    "Cache lines of 64 bytes, not 32": ["--line-size", "64"],
    "Direct-mapped caches, not 2-way": ["--ways", "1"],
    "4 multiplier reservation stations, not 2": ["--mul-rs", "4"],
    "8 floating point multiplier stations, not 4": ["--fp-mul-rs", "8"],
    "Floating point division takes 6 cycles, not 12": ["--fp-div-lat", "6"],
    "2 results per cycle, not 1": ["--cdb-width", "2"],
    "1 branch checkpoint, not 4": ["--checkpoints", "1"],
    "1 branch predictor counter, not 256": ["--predictor-size", "1"],
    "1 return address remembered, not 8": ["--ras-size", "1"],
}


def wide(width):
    """Hardware for a wider processor. What instructions wait in and compete for grows with it."""
    per_instruction = {"--width": 1, "--adders": 1, "--logic-units": 1, "--cdb-width": 1, "--checkpoints": 4,
                       "--add-rs": 4, "--logic-rs": 4, "--mul-rs": 2, "--branch-rs": 2}
    return [text for option, count in per_instruction.items() for text in (option, str(count * width))]


def simulate(job):
    program, options = job
    out = subprocess.run(
        [ROOT / "main", ROOT / "programs" / "bin" / f"{program}.elf", "--stats", *options],
        capture_output=True, text=True, check=True).stdout
    return {
        "program": PROGRAMS[program],
        "options": " ".join(options),
        "cycles": int(re.search(r"^Cycles: (\d+)", out, re.M)[1]),
        "ipc": float(re.search(r"^IPC: ([\d.]+)", out, re.M)[1]),
    }


def plot(rows, configs, labels, xlabel, title, filename, top=1.0):
    """Draws one line per program, with one point for each of the configs."""
    ink, muted, grid = "#191919", "#666666", "#e6e6e6"
    colors = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17", "#6a4ce2"]
    plt.rcParams.update({"font.family": "sans-serif", "svg.hashsalt": filename, "font.size": 10})
    fig, ax = plt.subplots(figsize=(7.2, 4.2))
    for name, color in zip(PROGRAMS.values(), colors):
        by_options = {r["options"]: r["ipc"] for r in rows if r["program"] == name}
        ipc = [by_options[" ".join(options)] for options in configs]
        ax.plot(range(len(configs)), ipc, color=color, linewidth=2, marker="o", markersize=8,
                markeredgecolor="white", markeredgewidth=1.5, label=name)
    ax.set_xticks(range(len(configs)), labels)
    ax.set_ylim(0, 1.03 * top)
    ax.set_yticks([0, 0.2, 0.4, 0.6, 0.8, 1] if top == 1 else range(int(top) + 1))
    ax.set_xlabel(xlabel, color=muted)
    ax.set_ylabel("Instructions per cycle", color=muted)
    ax.set_title(title, loc="left", color=ink, fontsize=12, pad=12)
    ax.grid(axis="y", color=grid, linewidth=1)
    ax.set_axisbelow(True)
    ax.tick_params(colors=muted, length=0)
    for side in ("top", "right", "left"):
        ax.spines[side].set_visible(False)
    ax.spines["bottom"].set_color(grid)
    ax.legend(loc="upper center", bbox_to_anchor=(0.5, -0.17), ncols=4, frameon=False, labelcolor=ink, columnspacing=1.4)
    fig.tight_layout()
    fig.savefig(HERE / filename, metadata={"Date": None}, facecolor="white")


def main():
    robs = [["--rob-size", str(size)] for size in ROB_SIZES]
    dcaches = [["--dcache-size", str(size)] for size in DCACHE_SIZES]
    widths = [wide(width) for width in WIDTHS]
    configs = [[], *CHANGES.values(), *robs, *dcaches, *widths]
    jobs = [(program, options) for options in configs for program in PROGRAMS]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        rows = list(pool.map(simulate, jobs))

    with open(HERE / "results.csv", "w", newline="") as f:
        writer = csv.DictWriter(f, rows[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    plot(rows, dcaches,
         [f"{size // 1024}K" if size >= 1024 else str(size) for size in DCACHE_SIZES], "Data cache size, in bytes",
         "Programs speed up once the data they reuse fits in the cache", "ipc-vs-dcache.svg")
    plot(rows, robs, ROB_SIZES, "Reorder buffer entries",
         "A reorder buffer larger than 16 entries adds almost nothing", "ipc-vs-rob.svg")
    plot(rows, widths, WIDTHS, "Instructions fetched, decoded and committed per cycle",
         "Wider processors help most when nothing else holds a program back", "ipc-vs-width.svg", top=3.2)

    cycles = {(r["options"], r["program"]): r["cycles"] for r in rows}
    print("| Change | " + " | ".join(name[0].upper() + name[1:] for name in PROGRAMS.values()) + " |")
    print("|---|" + "---|" * len(PROGRAMS))
    print("| Default hardware, in cycles | " + " | ".join(f"{cycles['', name]:,}" for name in PROGRAMS.values()) + " |")
    for label, options in CHANGES.items():
        cells = []
        for name in PROGRAMS.values():
            change = 100 * (cycles[" ".join(options), name] / cycles["", name] - 1)
            cells.append(f"{change:+.1f}%" if abs(change) >= 0.05 else "0%")
        print(f"| {label} | " + " | ".join(cells) + " |")


if __name__ == "__main__":
    main()
