# libacl build and runtime ownership

Baselibs owns compilation and linking; the target distro owns runtime provisioning.
The build produces a shared library as a link-time input, but consumer runfiles do not include upstream libacl.

## Build contract

The build downloads checksum-pinned ACL 2.4.0 and attr 2.5.2 sources.
Only attr's error-context header is used; no libattr library is built or linked.
`rules_foreign_cc` runs upstream configure and make with Bazel's target compiler, including cross-compilation settings.
The configure wrapper resolves the linker through the selected compiler because the toolchain's advertised standalone linker path may not exist.
Upstream make determines the source files and installs the public headers; Baselibs does not maintain a C source list or handwritten configure results.
Only the libacl library and public headers are built and installed, not the ACL command-line tools.
Shared and static libraries are built; translated messages are disabled.

The build host must provide Bash and `pkg-config` on PATH.
The registered preinstalled `pkg-config` toolchain avoids its incompatible bootstrap build under the repository's strict C11 toolchain.
Consequently, the build-host tools are not fully pinned; release build images should control their versions.
ACL headers and libraries are not required in the target sysroot.

The public `//third_party/acl:acl` dependency supplies the installed headers through a `cc_library` wrapper.
Its private `cc_import` uses a copy of the generated shared library, named `libscore_system_acl.so`, as `interface_library` with `system_provided = True`, without `shared_library`.
The unique file name prevents `-lacl` style link lines, for example from `rules_rust`, from resolving to Baselibs' own `libacl.a` archives.
Consumers use ordinary `deps`, not `dynamic_deps`.
The copy keeps the SONAME `libacl.so.1`, so `DT_NEEDED` is unaffected by the rename.
The import deliberately excludes that library from consumer runfiles.
Application packaging must consume runtime outputs rather than copying all Bazel build outputs or the foreign-build installation directory.
Directly packaging the foreign-build target would still distribute the generated library.

Some toolchains, such as the EB corbos Linux for Safety Applications toolchain, link every executable with `-static`.
The linker then ignores shared libraries and an interface library cannot satisfy the link.
On the `@score_bazel_platforms//runtime_es:ebclfsa` runtime, the public target therefore depends on a private `cc_import` of the static archive, also renamed to `libscore_system_acl.a`.
This embeds libacl in the executables, so no runtime `libacl.so.1` is needed on that image.
All other platforms keep the shared link-only import described above.

## SONAME

SONAME means shared object name: the runtime library identity stored in ELF metadata.
For example, `libacl.so` is commonly the link-time symlink, `libacl.so.1` is the SONAME, and `libacl.so.1.2.2400` is a concrete versioned library file.
When linking against this library, executables and shared wrappers record `libacl.so.1` in their `DT_NEEDED` entries.
At runtime, the loader searches for a library with that name instead of using the original build-time filename.
The suffix `1` identifies an ABI family, not the ACL release version.
A matching SONAME is necessary but does not establish that all required symbols and symbol versions exist.

## Deployment contract

> [!IMPORTANT]
> The consuming product's image owner must implement and enforce the release gates below in the consuming image's CI pipeline.
> Run these checks against the final target image and block its release on failure.
> Baselibs' build and test CI does not verify the consuming image's installed libacl, loader configuration, or filesystem behavior.
> This documentation defines the required checks; it does not configure or enforce that CI pipeline.

The image owner is responsible for runtime provisioning.
Baselibs does not install packages at deployment or application startup.

### Provisioning and bootstrap

Declare libacl as a runtime dependency in the application package metadata or the target image manifest.
Use the target distro's package manager during image creation or deployment to resolve libacl and its transitive dependencies.
The usual runtime package is `libacl1` on Debian/Ubuntu and `libacl` on RPM-based distros; verify the actual provider of `libacl.so.1` for each supported distro.
For example, image provisioning can use `apt-get install libacl1` or `dnf install libacl` with the image builder's required privileges.
These commands are examples for the target image, not commands to run on an unrelated build host.
Do not download, copy, or install Baselibs' generated libacl into the application package as a bootstrap fallback.

For immutable, offline, or minimal images, install the runtime package into the image before deployment.
Do not rely on network access, package-manager availability, or elevated privileges during application startup.
An external deployment preflight can report a missing library before launching the application.
An in-process check cannot handle all missing-library failures because the dynamic loader can reject the application before `main()` executes.

### Supported baselines

Maintain a product-owned compatibility matrix containing each supported distro release, architecture, libc ABI, runtime libacl package version, and tested filesystem configuration.
Record the selected package repository or image digest and the actual library resolved by the target loader.
Determine minimum supported package versions by comparing the final binaries' required ACL symbols and symbol versions with the target libraries and running image-level tests.
Do not infer a distro package minimum from the build-time ACL 2.4.0 release or assume identical package versions across distros.
Until a baseline passes the release gates, treat it as unverified rather than supported.

### Required release gates

1. Confirm the target image contains the declared runtime package and all transitive runtime dependencies.
2. Inspect the final application and shared wrappers for `DT_NEEDED` entries using `libacl.so.1`, and reject absolute build-time dependency paths.
  Compare required symbols and symbol versions with the target's library.
3. Confirm library resolution inside the actual target image, using its loader or trusted-binary diagnostics.
  Reject unresolved dependencies and unintended copies selected through private directories or uncontrolled `LD_LIBRARY_PATH` values.
4. Run an ACL smoke test with eager symbol binding, for example by setting `LD_BIND_NOW=1` for a normally dynamically linked test executable.
  Exercise ACL read/write and permission behavior on disposable files in the intended filesystem and mount configuration, under the intended runtime identity.
  Never run permission-changing smoke tests on production data.
5. Inspect both consumer runfiles and the final application package for upstream `libacl.so*` and foreign-build installation directories.
  They must not be distributed with the application under this ownership model.
6. Repeat these checks for the oldest supported baseline and every supported image/architecture, and after changes to Baselibs, toolchains, runtime libacl, libc, or relevant filesystem configuration.
  Retain the image digest, package versions, loader resolution, symbol comparison, and smoke-test results as release evidence.

The image owner must track runtime-library security updates and applicable qualification evidence without assuming Baselibs' source pin controls the installed library.
A failed provisioning, compatibility, packaging, or smoke-test check must block release of the affected image.

## Runtime contract and risks

The target distro or image integrator must install a compatible `libacl.so.1` and its transitive runtime dependencies before starting any application using the ACL wrapper.
This is a deployment prerequisite, not a runtime fallback or a dependency automatically installed by Bazel.
The target library must match the architecture, libc ABI, required ACL symbols, and symbol versions of the deployed binaries.
A filename or matching SONAME alone does not establish compatibility.

- **Missing library:** The dynamic loader can reject the application at startup, even when the application would not use ACL operations on that run.
- **Older library:** Linking against ACL 2.4.0 does not establish a minimum supported distro package version.
  A newly used function or symbol version may be absent from the target's older libacl, causing startup or lazy-binding failures.
  Verify the actual referenced symbols against every supported distro baseline.
- **Wrong architecture or libc:** An incompatible library cannot satisfy the binary's dependency, even if its filename matches.
- **Loader search paths:** A private library directory, loader configuration, or `LD_LIBRARY_PATH` can select an unintended copy.
  Validate resolution in the deployed image, including containers and minimal root filesystems.
- **Behavioral differences:** Distro patches or library upgrades can change error handling and edge cases.
  Run ACL integration tests against each supported image and repeat them after runtime-library upgrades.
- **Filesystem support:** A compatible library does not guarantee that the target kernel, filesystem, mount options, or permissions support ACL operations.
- **Safety and security maintenance:** The distro's runtime library is outside Baselibs' source pin.
  Image owners must track its version, vulnerabilities, qualification evidence, and rollout policy.

Dynamic linking does not eliminate LGPL notice, license, and replacement-right obligations for distributed applications.
The generated library is a build artifact, while runtime provisioning and its distribution obligations belong to the target image owner.
Product-specific license compliance still requires review.

## Verification

Run the focused consumer tests on a host that already provides compatible libacl:

```sh
bazel test --config=score-linux-x86_64 //score/os/test:acl_test //score/os/utils/acl:unit_test //score/os/utils/acl:rust_link_test
```

`rust_link_test` links the ACL wrapper into a Rust binary and fails if `acl_*` symbols are unresolved because a Baselibs `libacl` archive shadows the system library.

Check the final executable and any shared Baselibs wrappers with `readelf -d` for `NEEDED` entries referencing `libacl.so.1` rather than an absolute build path.
Check imported ACL symbol versions with `readelf --dyn-syms --wide` and compare them to the distro library.
Use the target image's loader diagnostics to confirm library resolution.
Ensure neither consumer runfiles nor the application package contains upstream `libacl.so*`.
Perform runtime verification on each supported distro and architecture; a successful development-host test does not verify other images.
