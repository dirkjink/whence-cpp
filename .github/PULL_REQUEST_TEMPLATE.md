## What

<!-- What does this pull request change? -->

## Why

<!-- Why is the change needed? Link the issue, if any: Fixes #... -->

## Checklist

- [ ] `cmake --workflow --preset ci` passes locally (build and tests, warnings as errors)
- [ ] Behavior changes are covered by tests
- [ ] Formatting (`clang-format --dry-run --Werror`) and spelling (`codespell`) are clean
- [ ] New files carry the license header (`reuse lint`); foreign code keeps its own notices
- [ ] Documentation (README, `docs/`) is updated where needed
- [ ] Rules: the change follows the [specification of the template](https://dirkjink.github.io/cmake-canonical/spec/);
      every deviation from it is in `CONVENTION.md`; for every rule ID or page cited,
      **did I open it?**
