import argparse
import csv
import itertools
import json
import os
import platform
import subprocess
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SEARCH = "algorithm phase budget state_key seed action optimal root_visits nodes unique_states edges lookups hits"
PERFORMANCE = "algorithm phase budget state_key seed repeat action"
MATCH = "algorithm budget player seed outcome"


def save(directory, name, fields, rows):
    with (directory / f"{name}.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(fields.split())
        writer.writerows(rows)


def batch(executable, mode, requests):
    payload = "".join(f"{mode} {algo} {budget} {seed} {key}\n"
                      for algo, budget, seed, key in requests)
    result = subprocess.run([str(executable)], input=payload, text=True,
                            capture_output=True, check=False)
    if result.returncode:
        raise RuntimeError(f"{mode} exited with {result.returncode}: {result.stderr}")
    lines = [tuple(map(int, line.split(","))) for line in result.stdout.splitlines()]
    if len(lines) != len(requests):
        raise ValueError(f"{mode}: {len(lines)} results for {len(requests)} requests")
    return lines


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--pilot", action="store_true")
    args = parser.parse_args()
    config = json.loads((ROOT / "experiments/config.json").read_text())
    with (ROOT / "data/positions.csv").open(newline="") as stream:
        positions = list(csv.DictReader(stream))
    if args.pilot:
        positions = [next(p for p in positions if p["phase"] == phase)
                     for phase in ("early", "middle", "late")]
    budgets = config["budgets"][:1] if args.pilot else config["budgets"]
    seeds = config["search_seeds"][:2] if args.pilot else config["search_seeds"]
    game_count = 2 if args.pilot else config["games_per_side"]
    repeats = config["performance_repeats"]
    suffix = ".exe" if os.name == "nt" else ""
    binary = args.build.resolve() / f"uct_experiment{suffix}"
    memory = args.build.resolve() / f"uct_memory{suffix}"
    args.output.mkdir(parents=True, exist_ok=True)
    samples = list(itertools.product(budgets, positions, seeds, config["algorithms"]))
    requests = [(a, b, s, p["state_key"]) for b, p, s, a in samples]
    search = batch(binary, "structure", requests)
    rows = []
    for (budget, pos, seed, algo), (action, visits, nodes, unique, edges) in zip(samples, search):
        if visits != budget or unique > nodes or edges < nodes - 1:
            raise ValueError("Invalid search counts")
        if algo == "tree" and edges != nodes - 1 or algo == "dag" and unique != nodes:
            raise ValueError("Invalid storage structure")
        optimal = int(str(action) in pos["optimal_actions"].split("|"))
        lookups = edges if algo == "dag" else 0
        hits = edges - nodes + 1 if algo == "dag" else 0
        rows.append((algo, pos["phase"], budget, pos["state_key"], seed, action,
                     optimal, visits, nodes, unique, edges, lookups, hits))
    save(args.output, "search", SEARCH, rows)
    for mode, exe, unit in (("time", binary, "elapsed_ns"), ("memory", memory, "peak_bytes")):
        rows = []
        for repeat in range(1, repeats + 1):
            for (b, p, s, a), expected, (action, value) in zip(
                    samples, search, batch(exe, mode, requests)):
                if action != expected[0] or value <= 0:
                    raise ValueError(f"Inconsistent {mode} result")
                rows.append((a, p["phase"], b, p["state_key"], s, repeat, action, value))
        save(args.output, mode, f"{PERFORMANCE} {unit}", rows)
    match_requests = [(a, b, config["match_seed_start"] + i, side)
                      for b, side, i, a in itertools.product(
                          budgets, (1, 2), range(game_count), config["algorithms"])]
    outcomes = batch(binary, "match", match_requests)
    if any(value not in (-1, 0, 1) for (value,) in outcomes):
        raise ValueError("Invalid match outcome")
    games = [
        (algo, budget, player, seed, value)
        for (algo, budget, seed, player), (value,) in zip(match_requests, outcomes)
    ]
    groups = Counter((algo, budget, player) for algo, budget, player, _, _ in games)
    expected_groups = dict.fromkeys(itertools.product(config["algorithms"], budgets, (1, 2)), game_count)
    if groups != expected_groups:
        raise ValueError("Invalid match groups")
    save(args.output, "matches", MATCH, games)
    (args.output / "environment.json").write_text(json.dumps({
        "os": platform.platform(), "cpu": os.environ.get("PROCESSOR_IDENTIFIER", platform.processor()),
        "python": platform.python_version(), "build": "Release",
    }, indent=2), encoding="utf-8")
    print(f"search={len(search)}, time={len(search) * repeats}, memory={len(search) * repeats}, matches={len(outcomes)}")


if __name__ == "__main__":
    main()
