# ECU Model Code Generation

Code generators and shared utilities for ECU models.

## Datatype Generator

The datatype generator produces C++ headers and exposes them as a header-only C++ library.

```text
Franca files -> model registry pickle -> C++ headers
```

The calling module needs direct dependencies on `score_baselibs` and `score_inc_ecu_model`, and a Linux build host with a Python 3.12 toolchain.
Use a Baselibs version containing this package.
Use `score_inc_ecu_model` version 0.0.2 or newer.
Replace the example filenames with your Franca entry files in `franca_srcs`.

```starlark
load("@score_baselibs//score/generators/cpp_datatypes:datatypes.bzl", "score_cpp_datatype_gen", "score_cpp_datatype_library")
load("@score_inc_ecu_model//score/parsers/runner:parsers.bzl", "score_ecu_model_parser")

score_ecu_model_parser(
    name = "franca_model",
    franca_srcs = [
        "types.fdepl",
        "types.fidl",
        "common.fidl",
        "deployment_spec.fdepl",
    ],
)

score_cpp_datatype_gen(
    name = "type_headers",
    model = ":franca_model",
)

score_cpp_datatype_library(
    name = "types",
    artifacts = ":type_headers",
)
```
