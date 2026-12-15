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

### Linux ACL Dependency (libacl)

Baselibs builds checksum-pinned ACL 2.4.0 from source (`//third_party/acl:acl`) and owns compilation and linking.
Runtime ownership depends on the platform:

| Platform | Link mode | Runtime `libacl.so.1` | Owner of libacl security updates |
| --- | --- | --- | --- |
| EB corbos Linux for Safety Applications (`@score_bazel_platforms//runtime_es:ebclfsa`) | static (`libscore_system_acl.a`) | not needed | Baselibs source pin; executables must be rebuilt |
| All other Linux platforms | dynamic, link-only import | required, provided by the image | Image owner |

Build hosts need Bash and `pkg-config` on PATH; ACL headers and libraries are not needed in the target sysroot.

**Why the split:** the EB toolchain links every executable with `-static`, so a shared-library import cannot satisfy the link.
Elsewhere the build imports a copy of the shared library, renamed `libscore_system_acl.so` (SONAME stays `libacl.so.1`), as an `interface_library` with `system_provided = True`.
The unique name stops `-lacl` link lines (for example from `rules_rust`) from resolving to a Baselibs `libacl.a`.
Consumer runfiles deliberately exclude libacl, so packaging must use runtime outputs, not all Bazel outputs or the foreign-build install directory.

#### Dynamically linked platforms: deployment contract

> [!IMPORTANT]
> The consuming product's image owner must enforce these gates in the consuming image's CI and block release on failure.
> Baselibs CI does not verify the consuming image's libacl, loader configuration, or filesystem behavior.

- **Provisioning:** declare libacl as a runtime dependency (`libacl1` on Debian/Ubuntu, `libacl` on RPM-based distros; verify the provider of `libacl.so.1` per distro) and install it when building the image.
  Never copy Baselibs' generated libacl into the package as a fallback, and do not rely on network or package managers at application startup.
- **Supported baselines:** keep a product-owned matrix of distro release, architecture, libc ABI, libacl package version, and filesystem configuration.
  Derive minimum versions from the symbols and symbol versions the final binaries require, not from the build-time ACL 2.4.0.
  Treat a baseline as unverified until it passes the gates.

Release gates, run against the final target image:

1. The image contains the declared package and its transitive runtime dependencies.
2. Final applications and shared wrappers have `NEEDED` entries for `libacl.so.1` (check with `readelf -d`) and no absolute build-time paths; compare required symbol versions (`readelf --dyn-syms --wide`) with the target library.
3. Library resolution inside the real image (its loader or trusted-binary diagnostics) shows no unresolved dependency and no unintended copy via private directories or `LD_LIBRARY_PATH`.
4. An ACL smoke test with eager binding (`LD_BIND_NOW=1`) exercises ACL read/write and permission behavior on disposable files, in the intended filesystem, mount configuration, and runtime identity.
   Never run it on production data.
5. Consumer runfiles and the final package contain no upstream `libacl.so*` and no foreign-build install directory.
6. Repeat for the oldest supported baseline and every supported image/architecture, and after changes to Baselibs, toolchains, libacl, libc, or filesystem configuration.
   Retain image digest, package versions, loader resolution, symbol comparison, and smoke-test results as release evidence.

Risks to cover with these gates:

- A missing or older libacl, or the wrong architecture or libc, can make the loader reject the application before `main()`, even if ACL is unused on that run; a matching SONAME alone does not prove compatibility.
- Loader search paths and `LD_LIBRARY_PATH` can select an unintended copy.
- Distro patches or upgrades change behavior; the kernel, filesystem, and mount options must also support ACLs.
- The distro library is outside Baselibs' source pin, so the image owner tracks its vulnerabilities and rollout.

#### EB: static-link gates

The EB image must not provision a runtime libacl for Baselibs applications; the `libacl.so.1` gates above do not apply.
Instead:

1. `readelf -d` on the final EB executables shows no `NEEDED` entry for `libacl.so*`, and `file` reports statically linked executables.
2. The application package and runfiles contain no `libacl.so*` and no foreign-build install directory.
3. The ACL smoke test runs on the EB image, on disposable files, in the intended filesystem, mount configuration, and runtime identity.
4. ACL 2.4.0 vulnerabilities are tracked against the Baselibs source pin; a fix needs a pin bump and a rebuild and re-release of every EB executable that links libacl.
5. Binary inspection results, smoke-test results, and the Baselibs revision are retained as release evidence and repeated after changes to Baselibs or the EB toolchain.

#### Licensing

Dynamic linking does not remove LGPL notice, license, and replacement-right obligations for distributed applications; runtime provisioning and its obligations belong to the image owner.
On EB, static linking embeds LGPL-licensed libacl in the distributed executables, so products must also satisfy the LGPL obligations for statically linked code, such as providing the means to relink with a modified libacl.
Product-specific license compliance still requires review.

#### Verification

```sh
bazel test --config=score-linux-x86_64 //score/os/test:acl_test //score/os/utils/acl:unit_test //score/os/utils/acl:rust_link_test
```

Run on a host that already provides a compatible libacl.
Under `--config=score-linux-aarch64`, the qemu runner `//:qemu_aarch64` supplies the built `libacl.so.1` to the emulated test run, so the host needs no aarch64 libacl.
`rust_link_test` fails if `acl_*` symbols are unresolved because a Baselibs `libacl` archive shadows the system library.
A passing development-host test does not verify other images; run the gates above for each supported distro, architecture, and EB.

## Contributing

### Prerequisites

To set up your development environment, follow the official [S-CORE Development Environment Guide](https://eclipse-score.github.io/score/main/contribute/development/development_environment.html). Key requirements include:

- **Operating System**: Linux host or a [DevContainer](https://containers.dev/) setup (see below).
- **Build System**: Bazel 8+ (managed via [Bazelisk](https://bazel.build/install/bazelisk)).
- **QNX 8.0 SDP**: For QNX builds, follow the setup instructions in [Bazel toolchains for QNX](https://github.com/eclipse-score/toolchains_qnx/tree/main?tab=readme-ov-file#where-to-obtain-the-qnx-80-sdp).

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

**Prerequisite:** Install the `qemu-user` package on your host system:

```bash
sudo apt install qemu-user # Debian/Ubuntu
```

Verify the installation:

```bash
qemu-aarch64 --version
```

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
