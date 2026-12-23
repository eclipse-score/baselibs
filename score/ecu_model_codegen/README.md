# ECU Model Code Generation

Code generators and shared utilities for ECU models.

## Datatype Generator

The datatype generator produces C++ headers and exposes them as a header-only C++ library.

```text
Franca files -> model registry pickle -> C++ headers
```

The calling module needs direct dependencies on `score_baselibs` and `score_inc_ecu_model`, and a Linux build host with a Python 3.12 toolchain.
Use a Baselibs version containing this package.
Replace the example filenames with your Franca entry files in `srcs` and their imported files in `deps`.

```starlark
load("@score_baselibs//score/ecu_model_codegen:datatypes.bzl", "cc_datatype_library", "datatype_headers")
load("@score_inc_ecu_model//score/parsers/franca_parser:franca_parser.bzl", "franca_parse")

franca_parse(
    name = "franca_model",
    srcs = [
        "types.fdepl",
        "types.fidl",
    ],
    deps = [
        "common.fidl",
        "deployment_spec.fdepl",
    ],
)

datatype_headers(
    name = "type_headers",
    model = ":franca_model",
)

cc_datatype_library(
    name = "types",
    artifacts = ":type_headers",
)
```

Add `:types` to a C++ target's `deps` to use the generated headers.
One `franca_parse` target can parse multiple entry files and their imports; its output can be passed directly to the generator.
Use `load_and_merge` from `@score_inc_ecu_model//score/parsers/runner:parsers.bzl` only when combining pickle outputs from multiple parser targets.