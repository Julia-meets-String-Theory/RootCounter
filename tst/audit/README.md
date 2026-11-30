# Small-curve differential audit

On 2026-11-30, the fast counter at `0172442` matched its immediate parent `1910ad2` on all **1,920 runs** and all **91,036 exact and lower-bound entries**. Of these runs, 1,769 also matched the historical executable at `ac174aea8db5bbba686fa136b6f8726f730af3a1`. Every run had a nonzero result somewhere in its full matrix.

| Sample | Runs | Construction |
| --- | ---: | --- |
| Random | 1,200 | Distinct connected curves, seed `0x5EED1340`. One to five components, rational and elliptic, mixed signs of degrees, parallel edges and self-loops. |
| Stress | 180 | Seed `0xCA5E1384`. 120 cases at orders 8, 12, 16 or 20 and 60 cases with four or five independent cycles at smaller orders. |
| Grid | 540 | Five two-vertex graphs, all four rational/elliptic genus pairs, orders 2, 3 and 4, and all degree pairs drawn from minus the order, zero and plus the order. |

There are 1,913 distinct labelled curves across the three samples. Each input covers all unresolved-node counts and section counts from zero through the sum of the componentwise upper bounds. The executables ran with one to four worker threads. For 120 random cases, relabelling vertices, shuffling and reversing edges, and changing worker count preserved the matrix. On the same cases, requests for smaller output windows also matched the corresponding slices of the full matrix.

## Regression cases

The SimpleRootCounting workflow replays all 1,769 historically agreeing cases in [agree.jsonl](agree.jsonl). Each line gives the case ID, the complete CLI input and its nonzero cells as `[h0, unresolved_nodes, exact, lower_bound]`. Every omitted cell in the requested rectangle must be zero.

The other 151 cases have separate historical and corrected matrices in [differences.jsonl](differences.jsonl). To trace each difference, we rebuilt the historical counter with the relevant changes from PR #61 in stages. The following counts are mutually exclusive.

| Change that altered the result | Cases |
| --- | ---: |
| Exact versus lower-bound classification of nodal components and ambiguous isolated elliptics | 64 |
| Multiplicity of resolved self-loops | 24 |
| Both of the above | 61 |
| Scanning all vertex labels when simplifying rational leaves and bivalent vertices | 2 |

For example, `random-1044` is a rational component of degree −6 with two self-loops and root order 3. Each resolved loop admits two complementary weight assignments. With both loops resolved, the old executable reported six exact roots. Direct enumeration gives four, as do the pre-speed-up and optimized executables. With one or two nodes unresolved, all three executables reported four and one respectively.

To replay the agreement suite, build RootCounter and run the first command below. The next two commands also include the 151 documented differences, using the expected matrices for the particular executable. Each invocation writes temporary result files in its own directory.

```sh
python3 tst/audit/replay.py ./RootCounter
python3 tst/audit/replay.py /path/to/ac174aea/RootCounter --with-differences historical
python3 tst/audit/replay.py /path/to/0172442/RootCounter --with-differences corrected
```

## Cross-checks independent of the optimized counter

The edge enumerator gives every chord of a spanning tree a weight modulo the root order. The degree residue at each successive leaf forces the weight on its parent edge. Zero marks an unresolved node. This enumerated **275,146 admissible assignments** across the samples. For 586 grid and stress cases we also tried every possible weight on every edge, including inadmissible choices, and recovered the identical distribution of admissible assignments and normalized degrees.

For 223,785 assignments the verifier computed the section dimension itself by eliminating rational leaves and evaluating isolated components. For the other 51,361 it used the graph and section routines from the parent of the speed-up. Its counting of edge weights and multiplicities is independent throughout. With Python 3.10 or later, the following commands reproduce the matrix comparison from the saved inputs.

```sh
audit_dir=$(mktemp -d)
git archive 1910ad2 src | tar -x -C "$audit_dir"
c++ -std=c++17 -O2 -I "$audit_dir/src" tst/audit/classify_sections.cpp -o "$audit_dir/classify"
python3 tst/audit/verify_weights.py "$audit_dir/classify"
```

The optimized executable also reproduced **1,060 individual historical matrix entries across all 23 polytope fixtures**. A separate calculation verifies their totals for each unresolved-node count. For a prescribed set of zero edges, the remaining graph contributes one free weight per cycle if the degree sum on each component is divisible by the order. Binomial inversion then gives the number with exactly each possible number of zero edges. This checks even the columns beyond the stored range, whose contribution must be zero. It does not use RootCounter’s weight or section routines.

```sh
python3 tst/audit/check_node_totals.py
```

## Timing cross-check

Both historical and optimized CLIs were built with GCC 13.3, the same Boost libraries and `-std=c++17 -O2`. These are median whole-process wall times from three runs per binary on the same host, using the fixtures’ eight-thread setting. Each run checked both matrices against the original fixture.

| Polytope and requested range | Historical | Optimized |
| --- | ---: | ---: |
| 110, full reference matrix | 9.9260 s | 0.0317 s |
| 1340, fully resolved at $h^0=6$ | 1.3716 s | 0.0023 s |
| 1384, fully resolved at $h^0=6$ | 1.5969 s | 0.0029 s |
| 1879, fully resolved at $h^0=6$ | 0.4167 s | 0.0021 s |

The historical README recorded more than six hours for the three largest jobs. The optimized full reference matrices reproduced 64 million roots each. On the audited master run, the in-program timer reported 1 s for 1340, 3 s for 1384 and 1 s for 1879. This timer truncates to whole seconds and excludes CI setup and compilation. The original jobs also used different runners and compiler settings. [Historical timing table](https://github.com/Julia-meets-String-Theory/RootCounter/blob/992188d/README.md) · [1340 job](https://github.com/Julia-meets-String-Theory/RootCounter/actions/runs/46510885963/job/142173564160) · [1384 job](https://github.com/Julia-meets-String-Theory/RootCounter/actions/runs/46510885715/job/142173566618) · [1879 job](https://github.com/Julia-meets-String-Theory/RootCounter/actions/runs/46510885840/job/142173563418)
