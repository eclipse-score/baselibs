# ECU Model C++ Datatype Header Generator

This is an experimental implementation.
The generator produces C++ type definitions from supported datatypes in an ECU-model registry.
C++ consumers can use the generated headers through a Bazel header-only library.

## Input And Output

The input is a trusted ECU-model registry serialized as a `.pkl` file, with model references resolved before generation.
It must be loadable by `ModelRegistry.deserialize`; an arbitrary pickle file is not a valid input.
The generator is independent of the source language and parser used to produce this model.

```text
ECU-model registry pickle (.pkl) -> C++ datatype headers -> header-only C++ library
```

## Prerequisites

The calling module needs a direct dependency on a `score_baselibs` version containing this package.
Generation requires a Linux build host with a Python 3.12 toolchain.
The model producer must provide a registry compatible with the ECU-model version used by the generator.

## Bazel Usage

Use `score_cpp_datatype_gen` to generate headers and `score_cpp_datatype_library` to expose them to C++ consumers.
Replace `model.pkl` below with your model file or the label of a target providing it.

```starlark
load("@score_baselibs//score/generators/cpp_datatypes:generator.bzl", "score_cpp_datatype_gen", "score_cpp_datatype_library")

score_cpp_datatype_gen(
    name = "type_headers",
    model = "model.pkl",
)

score_cpp_datatype_library(
    name = "types",
    artifacts = ":type_headers",
)
```

## Example: Franca Parser

Franca parsing is one way to produce the ECU-model pickle consumed by the generator.
This example additionally requires a direct dependency on `score_inc_ecu_model` in the calling module.
Replace the example filenames with your Franca entry files in `franca_srcs`.

```starlark
load("@score_baselibs//score/generators/cpp_datatypes:generator.bzl", "score_cpp_datatype_gen", "score_cpp_datatype_library")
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
