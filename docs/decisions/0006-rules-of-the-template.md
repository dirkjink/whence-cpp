# 0006: The rules of the template, not a copy

**Status:** accepted and implemented on 2026-12-25. Replaces D6 of decision
record [0002](0002-docs-structure.md) for this repository.

## Context

The specification and the guide came with the template
[cmake-canonical](https://github.com/dirkjink/cmake-canonical) as copies in
`docs/spec/` and `docs/guide/`. The copies fell behind the template, and few
of their differences were decisions of this project. A rule ID had even come
to mean two things: CODE-39 was C++23 here and the names of C there.

## Decision

- `docs/spec/` and `docs/guide/` are deleted. Links go to the
  [specification](https://dirkjink.github.io/cmake-canonical/spec/) and the
  [guide](https://dirkjink.github.io/cmake-canonical/guide/) on the site of the template.
- What this project does differently is listed in `CONVENTION.md`,
  "Deviations from the template".

## Consequences

- The links show the current state of the template. A rule that changes there
  applies here at once, unless `CONVENTION.md` lists a deviation.
- `check-docs.py` no longer checks the rule IDs cited here: the rules are not
  in the repository, and a check over the network would fail for changes made
  elsewhere.
- The older decision records name the paths and rule IDs of their time.
