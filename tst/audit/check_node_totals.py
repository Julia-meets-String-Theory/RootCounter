"""Count edge-weight assignments by number of unresolved nodes, without using RootCounter."""

from math import comb
from pathlib import Path
import json
import re
import subprocess


HISTORICAL = "ac174aea8db5bbba686fa136b6f8726f730af3a1"
ROOT = Path(__file__).resolve().parents[2]


def counts_by_nodes(degrees, genera, edges, order):
    """Use binomial inversion on sets of edges forced to carry zero weight."""
    n = len(degrees)
    m = len(edges)
    forced = [0] * (m + 1)
    for mask in range(1 << m):
        adjacency = [[] for _ in degrees]
        k = mask.bit_count()
        for i, (a, b) in enumerate(edges):
            if not (mask >> i) & 1:
                adjacency[a].append(b)
                adjacency[b].append(a)
        unseen = set(range(n))
        components = 0
        while unseen:
            components += 1
            stack = [unseen.pop()]
            degree = 0
            while stack:
                v = stack.pop()
                degree += degrees[v]
                for u in adjacency[v]:
                    if u in unseen:
                        unseen.remove(u)
                        stack.append(u)
            if degree % order:
                break
        else:
            # One free residue per cycle, including self-loops. A spanning
            # tree then has a unique solution, even for composite root order.
            forced[k] += order ** (m - k - n + components)

    exact = [0] * (m + 1)
    for k in range(m, -1, -1):
        exact[k] = forced[k] - sum(comb(j, k) * exact[j] for j in range(k + 1, m + 1))
    return [count * order ** (2 * sum(genera)) for count in exact]


def main():
    test_files = subprocess.check_output(
        ["git", "ls-tree", "--name-only", HISTORICAL + ":tst"], cwd=ROOT, text=True)
    tested = 0
    for name in sorted(test_files.splitlines()):
        if not re.fullmatch(r"poly\d+\.cpp", name):
            continue
        fixture = subprocess.check_output(["git", "show", f"{HISTORICAL}:tst/{name}"],
                                          cwd=ROOT, text=True)
        args = list(map(int, re.search(r'std::string input = "([^"]+)"', fixture)[1].split()))
        n = args[0]
        degrees, genera = args[1:n + 1], args[n + 1:2*n + 1]
        m = args[2*n + 1]
        endpoints = args[2*n + 2:2*n + 2 + 2*m]
        edges = list(zip(endpoints[::2], endpoints[1::2]))
        expected = [0] * (m + 1)
        for label in ("n_exact_expected", "n_lower_bound_expected"):
            body = re.search(label + r"\s*=\s*(\{.*?\});", fixture, re.S)[1]
            for row in json.loads(body.replace("{", "[").replace("}", "]")):
                for k, count in enumerate(row, args[-2]):
                    expected[k] += count
        actual = counts_by_nodes(degrees, genera, edges, args[-6])
        if actual != expected:
            raise SystemExit(f"{name}\nHistorical {expected}\nIndependent {actual}")
        print(f"{name}: {actual}")
        tested += 1
    if not tested:
        raise SystemExit("No historical polytope fixtures found")
    print(f"Verified totals by unresolved node count for all {tested} historical polytopes.")


if __name__ == "__main__":
    main()
