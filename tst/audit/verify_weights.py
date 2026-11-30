"""Verify the recorded matrices by enumerating labelled edge residues on each curve."""

import argparse
from collections import Counter, defaultdict
from itertools import product
import json
from pathlib import Path
import subprocess

from replay import DATA


def edge_states(degrees, edges, order):
    """Enumerate chord weights and solve for tree weights from the leaves inward."""
    adjacent = [[] for _ in degrees]
    for i, (a, b) in enumerate(edges):
        adjacent[a].append((b, i))
        adjacent[b].append((a, i))
    parents = {0: None}
    vertices = [0]
    tree = set()
    for v in vertices:
        for u, i in adjacent[v]:
            if u not in parents:
                parents[u] = i
                tree.add(i)
                vertices.append(u)
    assert len(vertices) == len(degrees)
    chords = [i for i in range(len(edges)) if i not in tree]

    for free in product(range(order), repeat=len(chords)):
        residual = list(degrees)
        weights = [0] * len(edges)

        def assign(i, w):
            a, b = edges[i]
            weights[i] = w
            residual[a] -= w
            residual[b] -= (-w) % order

        for i, w in zip(chords, free):
            assign(i, w)
        for v in reversed(vertices[1:]):
            i = parents[v]
            w = residual[v] if edges[i][0] == v else -residual[v]
            assign(i, w % order)
        assert all(d % order == 0 for d in residual)
        yield (tuple(d // order for d in residual),
               tuple(edge for edge, w in zip(edges, weights) if w == 0))


def forest_sections(degrees, genera, edges):
    """Solve rational trees and isolated components directly from their degrees."""
    d = list(degrees)
    adjacent = [[] for _ in d]
    for a, b in edges:
        adjacent[a].append(b)
        adjacent[b].append(a)
    if any(neighbors and g for neighbors, g in zip(adjacent, genera)):
        return None

    sections = ambiguous = 0
    removed = set()
    leaves = [v for v in range(len(d)) if len(adjacent[v]) <= 1]
    while leaves:
        v = leaves.pop()
        if v in removed:
            continue
        removed.add(v)
        if not adjacent[v]:
            sections += max(0, d[v] + 1 - genera[v])
            ambiguous += int(genera[v] == 1 and d[v] == 0)
            continue
        u, = adjacent[v]
        adjacent[u].remove(v)
        adjacent[v].clear()
        # A negative-degree leaf forces a zero at the attachment. Otherwise
        # evaluation there is surjective, with a kernel of dimension d[v].
        if d[v] < 0:
            d[u] -= 1
        else:
            sections += d[v]
        if len(adjacent[u]) <= 1:
            leaves.append(u)
    if len(removed) == len(d):
        return sections, ambiguous, False
    return None


def verify(case, classifier, key):
    args = list(map(int, case["input"].split()))
    n = args[0]
    degrees, genera = args[1:n + 1], args[n + 1:2*n + 1]
    m, order = args[2*n + 1], args[-6]
    ends = args[2*n + 2:2*n + 2 + 2*m]
    edges = list(zip(ends[::2], ends[1::2]))
    states = Counter(edge_states(degrees, edges, order))
    classifications = {}
    pending = []
    independent = 0
    for (d, nodal), count in states.items():
        result = forest_sections(d, genera, nodal)
        if result is None:
            pending.append((d, nodal))
        else:
            classifications[d, nodal] = result
            independent += count
    if pending:
        # Match the order of nodal edges used by the earlier geometry routines.
        descriptions = ([n, len(es), *d, *genera, *(v for e in reversed(es) for v in e)]
                        for d, es in pending)
        text = ''.join(' '.join(map(str, row)) + '\n' for row in descriptions)
        output = subprocess.run([classifier], input=text, capture_output=True,
                                text=True, timeout=30, check=True).stdout.splitlines()
        for state, line in zip(pending, output, strict=True):
            classifications[state] = tuple(map(int, line.split()))

    elliptics = sum(genera)
    multiplicity = order ** (2 * elliptics)
    cells = defaultdict(lambda: [0, 0])
    for (d, nodal), count in states.items():
        h, ambiguous, nodal_bound = classifications[d, nodal]
        exact = 0 if nodal_bound else (order**2 - 1)**ambiguous * order**(2*(elliptics - ambiguous))
        cell = cells[len(nodal), h]
        cell[0] += count * exact
        cell[1] += count * (multiplicity - exact)
    actual = [[h, k, *cell] for (k, h), cell in sorted(cells.items())]
    if actual != case[key]:
        raise SystemExit(f"{case['id']}\nExpected {case[key]}\nComputed {actual}")
    return sum(states.values()), independent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("classifier", type=Path)
    classifier = parser.parse_args().classifier.resolve(strict=True)
    total = independent = cases = 0
    for filename, key in [("agree.jsonl", "counts"), ("differences.jsonl", "corrected")]:
        with (DATA / filename).open() as records:
            for line in records:
                states, direct = verify(json.loads(line), classifier, key)
                total += states
                independent += direct
                cases += 1
    print(f"Verified {cases} matrices from {total} edge assignments. "
          f"{independent} used independent section calculations.")


if __name__ == "__main__":
    main()
