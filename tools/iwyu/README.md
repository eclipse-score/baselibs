# Include-What-You-Use (IWYU)

IWYU reports C and C++ include suggestions for Bazel targets.
The scan does not modify source files.
It is opt-in and is not included in the repository's default `lint` configuration.

## Run a scan

Run a repository-wide scan from the repository root with the Linux platform configuration you want to analyze:

```sh
bazel build --keep_going --config=score-linux-x86_64 --config=iwyu -- //...
bazel build --keep_going --config=score-linux-aarch64 --config=iwyu -- //...
```

`--keep_going` lets Bazel continue after IWYU reports include findings.
The build may return a nonzero exit status because findings are treated as action failures.
Inspect the generated reports and command output to distinguish findings from tool or configuration errors.

To scan one target, replace `//...` with its Bazel label:

```sh
bazel build --keep_going --config=score-linux-x86_64 --config=iwyu -- //score/os:capability
```

Reports are written under `bazel-bin/` with the `.iwyu.txt` suffix.
List the generated reports with:

```sh
find -H bazel-bin -type f -name '*.iwyu.txt' -print | sort
```

This command can also show stale reports from earlier runs.
The collector below uses only reports referenced by the current build's Build Event Protocol stream.

## Run IWYU and collect SARIF

The Python entry point runs an IWYU build for the requested Bazel targets, collects reports from that invocation's Build Event Protocol stream, and writes SARIF 2.1.0.
It adds the opt-in `iwyu` configuration for you.
Supply the platform configuration for the target you want to analyze.
It preserves the Bazel build status when collection succeeds and returns status `2` if collection fails.

Prefer running it as a Bazel target:

```sh
bazel run //tools/iwyu:collect_iwyu_reports -- \
  --config score-linux-x86_64 \
  --output "$PWD/iwyu.sarif"
```

To scan specific targets, pass them after the options.
By default, the script analyzes `//...`.

```sh
bazel run //tools/iwyu:collect_iwyu_reports -- \
  --config score-linux-x86_64 \
  --output "$PWD/iwyu.sarif" \
  //score/os:capability
```

To analyze AArch64, use the AArch64 platform configuration:

```sh
bazel run //tools/iwyu:collect_iwyu_reports -- \
  --config score-linux-aarch64 \
  --output "$PWD/iwyu-aarch64.sarif"
```

For local debugging in this checkout, you can also run the script directly:

```sh
python3 tools/iwyu/collect_iwyu_reports.py \
  --config score-linux-x86_64 \
  --output iwyu.sarif \
  //score/os:capability
```

The `iwyu` configuration is Linux-only.
It uses the LLVM x86_64 Linux toolchain for `score-linux-x86_64` and the configured GCC toolchain for `score-linux-aarch64`.
The local `bazel_iwyu` patch passes the selected target triple and GCC include paths to the Clang-based IWYU frontend.
Set `--output` to the desired SARIF filename or path.
When started with `bazel run`, a relative output path is resolved in Bazel's run directory, not your shell's original directory.
Use an absolute path, such as `"$PWD/iwyu.sarif"` or `/tmp/iwyu.sarif`, when you want a predictable output location.
The script uses `bazelisk` when available, otherwise `bazel`; set the `BAZEL` environment variable to select a specific executable.
When started with `bazel run`, the script uses `BUILD_WORKSPACE_DIRECTORY` as the working directory for nested Bazel commands.
The temporary BEP stream is removed after collection.
Raw IWYU reports remain under `bazel-bin/`; stale reports are excluded from SARIF.

Report names include the target name and encoded source path.
Path separators are represented as `%2F`, and literal percent characters as `%25`.
For example, `capability.score%2Fos%2Fcapability.cpp.iwyu.txt` is the report for `score/os/capability.cpp`.

## Review findings

Reports contain suggested include additions or removals and the resulting include list.
Treat suggestions as review input rather than applying them mechanically.
Check that each include is directly needed and preserve intentional public-header exports such as `IWYU pragma: export`.
Make source changes separately and validate the affected targets with the normal build and test configurations.
The SARIF `ruleId` identifies the kind of result.
Compiler errors, compiler warnings, and IWYU tool warnings use separate rules so their severity is visible without reading the message text.

| Rule ID | Level | Meaning |
| --- | --- | --- |
| `iwyu.include.add` | warning | IWYU recommends adding an include. |
| `iwyu.include.remove` | warning | IWYU recommends removing an include. |
| `iwyu.compiler.error` | error | The compiler frontend reported a C++ compilation error during IWYU analysis. |
| `iwyu.compiler.warning` | warning | The compiler frontend reported a warning during IWYU analysis. |
| `iwyu.tool.warning` | warning | IWYU reported a warning that is not a compiler diagnostic. |
| `iwyu.execution.error` | error | A collection or tooling failure occurred while running IWYU or processing its reports. |

`iwyu.execution.error` is not used for ordinary compiler warnings or compilation errors.
Current report parsing failures stop SARIF generation instead of producing an `iwyu.execution.error` result.

## Private-header mappings

`tools/iwyu/mappings/baselibs.imp` maps `score/language/futurecpp` private implementation headers to their public facades.
The mappings tell IWYU which public header to suggest instead of a private header.
`score.bazelrc/score_lint.bazelrc` selects this file through bazel_iwyu's `iwyu_mappings` label flag and keeps the upstream `gtest.imp` mappings.
The regex patterns cover both workspace-relative include spellings and Bazel virtual include paths.

## Platform and result limits

The Linux x86_64 and Linux AArch64 scans are verified.
QNX compatibility is unverified; do not infer QNX support from the Linux results.
Compilation-time improvement has not been measured, so do not treat IWYU findings as evidence of a speedup.

The opt-in build configuration is defined in [score_lint.bazelrc](../../score.bazelrc/score_lint.bazelrc).

## Local `bazel_iwyu` patch

`MODULE.bazel` applies [bazel_iwyu_baselibs.patch](../../patches/bazel_iwyu_baselibs.patch) to `bazel_iwyu` 0.0.4.
The patch changes `bazel/iwyu/iwyu.bzl` in the external module.
It targets module internals and must be rechecked when `bazel_iwyu` is upgraded.

The patch keeps IWYU reports usable and target-correct:

- It encodes each source path into the report filename so same-named sources do not overwrite reports.
- It restricts IWYU to C and C++ source and header extensions.
- It removes `-z noexecstack`, a linker-only flag, from the compiler flags passed to IWYU's Clang frontend.
- It merges `implementation_deps` compilation contexts so IWYU sees implementation-only include paths and headers.
- It derives the target triple from the selected toolchain CPU and adds `--target` when the toolchain does not already provide one.
- For GCC Linux toolchains, it passes the toolchain sysroot and libstdc++ include directories to IWYU.

The AArch64 GCC toolchain does not emit the target triple or C++ include paths because the GCC driver finds them internally.
IWYU's Clang frontend needs those flags explicitly, so the patch supplies them without changing the selected GCC platform.
The x86_64 LLVM toolchain already supplies target and resource flags, so its IWYU invocation is unchanged.
