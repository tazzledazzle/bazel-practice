# Bazel Practice

Progressive proficiency standards for Bazel using hands-on projects.

## Capstone: `perception-mono` — a mini autonomy-style monorepo

One small polyglot monorepo that grows through five levels. Each level adds
Bazel concepts and ends with **proof artifacts**: commands whose output you can
paste into a write-up. If you can't produce the proof, the level isn't done.

The domain is a toy sensor pipeline (lidar frames -> filter -> detector ->
report), chosen because it naturally needs C++ libs, a Python tool, a Go
service, generated code, and data files.

```
perception-mono/
  MODULE.bazel
  .bazelrc  .bazelversion
  third_party/            # bzlmod deps, patches, vendored BUILD files
  proto/                  # frame.proto, detection.proto
  lib/geometry/           # C++ lib + tests + benchmarks
  lib/filter/             # C++ lib, depends on geometry
  tools/replay/           # Python CLI, consumes protos
  services/detector/      # Go gRPC service
  data/                   # sample frames (filegroup / exports_files)
  rules/                  # your own .bzl: macros, rules, aspects, toolchain
  platforms/              # platform(), constraint_setting/value
  tests/integration/      # sh_test / py_test across languages
  ci/                     # bazelrc.ci, GH Actions workflow
```

## Levels and proof criteria

### L1 — Fundamentals (targets, packages, visibility)
Build: `cc_library`, `cc_binary`, `cc_test`, `py_binary`, `go_binary` with
`deps`, `srcs`, `hdrs`, `data`.
- Use `visibility` deliberately: one `package_group`, one private target, one
  `//visibility:public` that you justify in a comment.
- **Proof:** `bazel build //...` and `bazel test //...` pass from clean;
  `bazel build //lib/filter --nobuild` fails when you add an illegal dep on a
  private target (keep the error output).

### L2 — Graph literacy (query / cquery / aquery)
- **Proof (answer each with a one-liner):**
  1. All reverse deps of `//lib/geometry` -> `bazel query 'rdeps(//..., //lib/geometry)'`
  2. Why does `//services/detector` depend on `//proto:frame_go_proto`? -> `somepath()`
  3. Which tests re-run if `geometry.h` changes? -> `rdeps` + `kind(".*_test", ...)`
  4. Configured deps differing by `--platforms` -> `cquery`
  5. Exact compile command for `filter.cc` -> `aquery 'mnemonic("CppCompile", ...)'`
  6. Render the graph with `--output=graph`; commit the PNG.

### L3 — Hermeticity, correctness, and caching
- Pin everything: `.bazelversion`, `MODULE.bazel.lock`, toolchains (no system
  compiler leakage), `--incompatible_strict_action_env`.
- Add `genrule` + `proto_library` code generation; add a `select()` on config.
- Write a deliberately non-hermetic action (reads `$HOME` or `date`), then fix it.
- **Proof:**
  - Same build twice -> `INFO: ... 0 processes` (full cache hit).
  - Change one comment in `geometry.cc` -> show **early cutoff** (dependents
    not relinked) vs. change `geometry.h` -> show dependents rebuilt.
  - Run `bazel build //... --disk_cache=/tmp/dc` on two separate output bases;
    second build is 100% cache hits.
  - Compare action digests via `--execution_log_compact_file` or
    `bazel aquery` across two machines/dirs for reproducibility.
  - Flaky/sandbox demo: a test that fails under `--spawn_strategy=sandboxed`
    due to an undeclared input, fixed by declaring it in `data`.

### L4 — Extensibility (Starlark)
Write, in `rules/`:
1. A **macro** (`cc_lib_with_test`) that emits a lib + a test + a sanitizer variant.
2. A **custom rule** (`frame_report`) with `ctx.actions.run`, a `provider`
   (`FrameStatsInfo`), declared outputs, and an `attr.label` tool in
   `cfg = "exec"`.
3. An **aspect** that walks `deps` and collects all transitive `.proto`
   files / licenses into one manifest (`bazel build //... --aspects=...`).
4. A **toolchain** + `toolchain_type` + `platform` constraint
   (e.g. a `report_compiler` toolchain with a fast and a debug implementation).
5. A **module extension** or repo rule that fetches a pinned external tool.
- **Proof:** `bazel test //rules/...` with analysis tests (`rules_testing` or
  `analysistest`) that assert on providers and action args; no rule uses
  `ctx.actions.run_shell` where `run` suffices; `depset` used for
  transitive data (explain why not `list`).

### L5 — Scale (remote cache/exec, CI, performance)
- Stand up `bazel-remote` (or Buildbarn / BuildBuddy OSS) locally in Docker;
  wire `--remote_cache`, then `--remote_executor` with a Linux exec platform
  (cross-compile from macOS via `--platforms`).
- CI: GitHub Actions with `bazelrc.ci`, `--config=ci`, test-selection by
  changed targets (`bazel-diff` or `query` against `git diff`).
- Profile a slow build: `--profile=trace.json.gz`, `bazel analyze-profile`,
  inspect critical path in `chrome://tracing`; fix one real bottleneck
  (e.g. over-wide `deps`, missing `layering_check`, a giant `glob`).
- **Proof:**
  - Table: clean build time, no-op, 1-file change, remote-cache warm CI run.
  - Before/after profile showing the critical path shrink.
  - `--keep_going` test sharding (`shard_count`) and `--test_output=errors`.
  - Written post-mortem of one cache miss you debugged
    (`--explain`, `--verbose_explanations`, or exec-log diff).

## Interview-style stretch goals
- Migrate one dep from `WORKSPACE` to bzlmod (explain `bazel_dep`,
  `use_repo`, `single_version_override`).
- Make `//...` build under `--config=asan` and `--config=tsan` via
  `transition`s or configs.
- Write a `bazel_dep` consumable library with `rules_pkg` + `oci` image output.
- Explain, without notes: loading vs analysis vs execution phase; why
  `select()` can't be used in `load()`; what a configuration transition is;
  why `glob` can hurt; how sandboxing differs from remote execution.

## Scoring rubric

| Level | Badge        | Minimum evidence                                  |
|-------|--------------|---------------------------------------------------|
| L1    | Practitioner | Clean build/test; visibility enforced             |
| L2    | Navigator    | 6 query answers committed to `docs/queries.md`    |
| L3    | Engineer     | Cache-hit + early-cutoff + hermeticity demos      |
| L4    | Author       | Rule + aspect + toolchain with analysis tests     |
| L5    | Owner        | Remote cache/exec, CI, profiled optimization      |

Record each level's proof in `docs/LEVEL-N.md` and tag the commit `level-N`.

## Suggested sequence
L1 -> L2 (week 1) · L3 (week 2) · L4 (weeks 3-4) · L5 (week 5).
Related sibling projects in this repo: `../bazel-profiling`,
`../eng-flow-remote-exec`, `../fake-zoox-build-pipeline` can supply L5 material.
