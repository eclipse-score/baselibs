# Include-What-You-Use (IWYU)

IWYU reports C and C++ include suggestions for Bazel targets.
The scan does not modify source files.
It is opt-in and is not included in the repository's default `lint` configuration.

## Run a scan

Run a repository-wide scan from the repository root:

```sh
bazel build --keep_going --config=score-linux-x86_64 --config=iwyu -- //...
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
find bazel-bin -type f -name '*.iwyu.txt' -print | sort
```

Report names include the target name and encoded source path.
Path separators are represented as `%2F`, and literal percent characters as `%25`.
For example, `capability.score%2Fos%2Flinux%2Fcapability.cpp.iwyu.txt` is the report for `score/os/linux/capability.cpp`.

## Review findings

Reports contain suggested include additions or removals and the resulting include list.
Treat suggestions as review input rather than applying them mechanically.
Check that each include is directly needed and preserve intentional public-header exports such as `IWYU pragma: export`.
Make source changes separately and validate the affected targets with the normal build and test configurations.

## Platform scope

The Linux x86_64 repository-wide scan analyzed 1,010 targets in 494.918 seconds and logged 782 IWYU finding reports.
It exited nonzero because IWYU findings fail their actions; `--keep_going` allowed the scan to collect reports.
The Linux AArch64 repository-wide scan used `/usr/local/bin/bazelisk build --keep_going --config=score-linux-aarch64 --config=iwyu -- //...`.
It analyzed 1,010 targets in 462.014 seconds and logged 782 IWYU finding reports.
The scan also logged 15 fatal missing-header errors and repeated unknown `size_t` errors in `visitor_test_types.h`, so Bazel exited nonzero.
The previous `-z noexecstack` unsupported-option error did not recur.
The focused AArch64 `//score/os:capability` check completed report generation, but the repository-wide AArch64 scan is not fully verified until its header-resolution errors are addressed.
QNX compatibility has not been verified.
Do not infer QNX support from the Linux scans.

The pilot has not measured compilation-time improvement from removing includes.
Do not treat IWYU findings as evidence of a speedup without a controlled before-and-after measurement.

The opt-in build configuration is defined in [score_lint.bazelrc](../../score.bazelrc/score_lint.bazelrc).
