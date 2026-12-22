# Base Libraries

Foundational C++ libraries providing common functionality for S-CORE modules, from QM to ASIL-B integrity levels.

## Documentation

- **[Base Libraries Feature Documentation](https://eclipse-score.github.io/score/main/features/baselibs/index.html)**: High-level feature overview.
- **[Base Libraries Module Documentation](https://eclipse-score.github.io/baselibs)**: Detailed module documentation, including architecture and component requirements.
- **Detailed Design**: Each library includes a `README.md` with usage examples and API details in its respective `score/` subdirectory.

## Using Base Libraries

To depend on `score_baselibs` in your Bazel module, add the following to your `MODULE.bazel` file:

```python
bazel_dep(name="score_baselibs", version="x.x.x")
```

Replace `x.x.x` with a version from the [S-CORE Bazel Registry](https://github.com/eclipse-score/bazel_registry/tree/main/modules/score_baselibs), where all available releases are listed.

### Using Unreleased Versions

To depend on an unreleased version (e.g., for testing or development), you can use a [non-registry override](https://bazel.build/external/module#non-registry_overrides) in your `MODULE.bazel` file, for example `git_override`:

```python
git_override(
    module_name = "score_baselibs",
    commit = "de5bb275ee9957433b3587582ac07d3eeb98dd6a",
    remote = "https://github.com/eclipse-score/baselibs.git",
)
```

Replace the `commit` value with the specific git hash you want to use. This override allows you to depend on any commit from the repository, bypassing the registry resolution.

The current unreleased version also requires the temporary `score_tooling` pin below for its SPN requirements macros.
Bazel applies overrides only from the root module, so consumers must include this override in their own `MODULE.bazel`:

```python
git_override(
    module_name = "score_tooling",
    commit = "64ce975a186bfb4ed642141c89446502ffa026d7",
    remote = "https://github.com/eclipse-score/tooling.git",
)
```

## Contributing

### Prerequisites

To set up your development environment, follow the official [S-CORE Development Environment Guide](https://eclipse-score.github.io/score/main/contribute/development/development_environment.html). Key requirements include:

- **Operating System**: Linux host or a [DevContainer](https://containers.dev/) setup (see below).
- **Build System**: Bazel 8+ (managed via [Bazelisk](https://bazel.build/install/bazelisk)).
- **QNX 8.0 SDP**: For QNX builds, see the [QNX toolchain setup guide](https://github.com/eclipse-score/bazel_cpp_toolchains/blob/main/docs/integration.md#configure-qnx-toolchains) and [Building with a Local QNX SDP 8.0.5](#building-with-a-local-qnx-sdp-805).

### DevContainer Setup (Optional)

This repository offers a [DevContainer](https://containers.dev/).

For setup instructions and enabling code completion, see [eclipse-score/devcontainer/README.md#inside-the-container](https://github.com/eclipse-score/devcontainer/blob/main/README.md#inside-the-container).

> [!NOTE]
> If you are using Docker on Windows **without `WSL2`** in between, you have to select the alternative container `eclipse-s-core-docker-on-windows`.

### Building the Module

First, clone the repository:
```bash
git clone git@github.com:eclipse-score/baselibs.git
cd baselibs
```

#### Building for x86_64 Linux

```bash
# Build all targets
bazel build --config=score-linux-x86_64 //...

# Run all tests
bazel test --config=score-linux-x86_64 //...
```

#### Building for AArch64 Linux

Use the same command as for x86_64 Linux, but replace `--config=score-linux-x86_64` with `--config=score-linux-aarch64`.

> [!NOTE]
> AArch64 Linux support is currently experimental. Some targets may not build successfully.

#### Executing Cross-Compiled Tests with QEMU

When cross-compiling for AArch64, test binaries cannot run natively on an x86_64 host. They are executed locally using [QEMU user-mode emulation](https://www.qemu.org/docs/master/user/main.html).

The QEMU user-mode emulator is supplied hermetically by Bazel; a host `qemu-user` package is not required.

Running tests:

```bash
bazel test --config=score-linux-aarch64 //score/...
```

#### Building for x86_64 QNX 8.0 SDP

```bash
# Build all targets
bazel build --config=score-qnx-x86_64 -- //score/...

# Run all tests
bazel test --config=score-qnx-x86_64 //...
```

> [!NOTE]
> QNX tests run in a QEMU virtual machine. KVM acceleration is recommended for better performance. This feature is currently experimental, and some targets may not build or pass tests successfully.
> 
> For details, see [QNX Unit Tests Documentation](https://github.com/eclipse-score/qnx_unit_tests/blob/main/README.md).


#### Building for AArch64 QNX 8.0 SDP

Use the same command as for x86_64 QNX, but replace `--config=score-qnx-x86_64` with `--config=score-qnx-aarch64`.

#### Building with a Local QNX SDP 8.0.5

The prebuilt QNX SDP 8.0.5 archive is stored in the private [`eclipse-score/qnx_sdp_pkg`](https://github.com/eclipse-score/qnx_sdp_pkg) repository.
If you do not have read access to that repository, build the SDP locally with [`eclipse-score/qnx_sdp`](https://github.com/eclipse-score/qnx_sdp) and redirect Bazel with `--override_repository`.

Before you begin, set up your myQNX credentials and activate a QNX license by following the [`score_qnx_sdp` configuration guide](https://github.com/eclipse-score/qnx_sdp/blob/main/docs/configure.md).
Make sure the activated license file is available at `/opt/score_qnx/license/licenses` (copy or symlink it from `~/.qnx/license/licenses` if QNX Software Center stored it there).

To build and configure a local QNX SDP 8.0.5:

1. Clone [`eclipse-score/qnx_sdp`](https://github.com/eclipse-score/qnx_sdp) and build and copy the SDP to a directory outside that workspace:

   ```bash
   git clone https://github.com/eclipse-score/qnx_sdp.git
   cd qnx_sdp
   bazel run //:copy_qnx_sdp_805 -- SDP_DIRECTORY
   ```

   Replace `SDP_DIRECTORY` with an absolute path to a new or empty directory, for example `/opt/qnx_sdp_805` or `$HOME/qnx_sdp_805`.
   Pass `--force` before `SDP_DIRECTORY` to overwrite an existing directory.
   If you are behind an HTTP/HTTPS proxy, see [Build behind an HTTP/HTTPS proxy](https://github.com/eclipse-score/qnx_sdp/blob/main/docs/build.md#build-behind-an-httphttps-proxy).

2. Add the override to `user.bazelrc` in the root of your `baselibs` checkout (or to `~/.bazelrc` to apply it across repositories):

   ```text
   common --override_repository=score_bazel_cpp_toolchains++gcc+qnx_sdp_8_0_5_pkg=SDP_DIRECTORY
   ```

   Replace `SDP_DIRECTORY` with the absolute path from step 1.
   This override applies to both x86_64 and AArch64 QNX builds and tests.

For more details on local SDP overrides, see [Use a locally built SDP](https://github.com/eclipse-score/bazel_cpp_toolchains/blob/main/docs/integration.md#use-a-locally-built-sdp).

### Sanitizers

To detect memory errors, undefined behavior, and memory leaks, run tests with sanitizers enabled:

```bash
bazel test --config=score-linux-x86_64 --config=asan_ubsan_lsan --build_tests_only -- //score/...
```

This configuration enables:
- **AddressSanitizer (ASan)**: Fast memory error detector.
- **UndefinedBehaviorSanitizer (UBSan)**: Detects undefined behavior at runtime.
- **LeakSanitizer (LSan)**: Memory leak detector.

Each sanitizer is also available on its own via `--config=asan`, `--config=ubsan`, `--config=lsan` and `--config=tsan`, and ThreadSanitizer can be combined with UBSan via `--config=tsan_ubsan`. ASan and LSan cannot be combined with TSan, because their runtime libraries are incompatible.

The runtime options and the suppression files come from the shared [score_cpp_policies sanitizer policy](https://github.com/eclipse-score/score_cpp_policies/tree/main/sanitizers). The sanitizers are configured with verbose output and will halt on the first error detected.

### Generating Documentation

To generate the documentation locally:

```bash
bazel run //:docs
```

Access the documentation at `_build/index.html` in your browser.

## Support and Community

- **GitHub Issues**: [Report bugs or request features](https://github.com/eclipse-score/baselibs/issues).
- **GitHub Discussions**: [Ask questions and share ideas](https://github.com/orgs/eclipse-score/discussions/categories/base-libs-ft).
- **Communication and Coordination**: See the [pinned discussion](https://github.com/orgs/eclipse-score/discussions/1223) for details on communication channels and project coordination.
