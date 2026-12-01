# Reference counts

Every reference count recorded in the repository at commit
`ac174aea8db5bbba686fa136b6f8726f730af3a1`, before the first agent changes,
is authoritative and immutable. Preserve every value, including exact counts,
lower-bound counts, and totals for each original test case.

If a calculation disagrees with a historical count, fix the software. Never
regenerate, replace, delete, or bypass a historical expectation to make a test
pass. New regression cases may supplement the historical tests.

# Local testing and GitHub CI

Run only checks expected to finish within a few minutes locally. Delegate
longer tests and computations to GitHub Actions. If a local check turns out
to be slow, stop it and use CI for the remaining work.

# Merged branches

After a pull request merges, delete its feature branch locally and on the
remote. For a stacked PR, retarget any open dependent PRs first. Verify that
the branch still points to the merged PR's head before deleting it so later
work is preserved.

# Commit attribution

For commits prepared with Codex assistance, include this Git trailer in the commit message:

```text
Assisted-by: OpenAI Codex
```
