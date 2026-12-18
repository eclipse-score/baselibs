# *******************************************************************************
# Copyright (c) 2026 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache License Version 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0
#
# SPDX-License-Identifier: Apache-2.0
# *******************************************************************************
load("@score_sbom//:defs.bzl", "sbom")

# Product SBOM (SPDX 2.3 + CycloneDX 1.6) of the released libraries, built via //:sbom_product.
# score_sbom is a dev dependency, so this target is only available when Baselibs is the root module.
#
# The SBOM describes the Linux x86_64 build: bazel build --config=score-linux-x86_64 //:sbom_product
# The targets are the top-level public libraries: the others are reached as their dependencies.
# Test support (mocks, fakes, testing macros), examples and QNX-only libraries are left out.
sbom(
    name = "sbom_product",
    component_name = "score_baselibs",
    module_lockfiles = ["//:MODULE.bazel.lock"],
    tags = ["manual"],
    targets = [
        "//score/bitmanipulation:bitmanipulation",
        "//score/concurrency/thread_load_tracking:thread_load_tracking",
        "//score/containers:dynamic_array",
        "//score/containers:intrusivelist",
        "//score/containers_rust:containers",
        "//score/flatbuffers:flatbufferutils",
        "//score/hash:hash",
        "//score/hash:safe_hash",
        "//score/hash/code/core/factory/impl:factory_headers",
        "//score/json:json_serializer",
        "//score/language/rust/memres:memres",
        "//score/language/rust/stop_token:stop_token",
        "//score/language/safecpp/aborts_upon_exception:abortsuponexception",
        "//score/language/safecpp/safe_atomics:try_atomic_add",
        "//score/language/safecpp/safe_math:safe_math",
        "//score/language/safecpp/string_view:null_termination_check",
        "//score/log_rust/stdout_logger_cpp_init:stdout_logger_cpp_init",
        "//score/memory:data_type_size_info",
        "//score/memory:pmr_ring_buffer",
        "//score/mw/log:minimal",
        "//score/mw/log:plugin_api",
        "//score/mw/log/configuration:nvconfigfactory",
        "//score/mw/log/detail:empty_recorder_factory",
        "//score/network:netutils",
        "//score/network:udp_socket",
        "//score/network:vlan",
        "//score/network/sock_async:socket_factory",
        "//score/os:arpa_inet",
        "//score/os:capability",
        "//score/os:dlfcn",
        "//score/os:getopt",
        "//score/os:glob",
        "//score/os:mman",
        "//score/os:mount",
        "//score/os:net_if",
        "//score/os:netdb",
        "//score/os:sched",
        "//score/os:semaphore",
        "//score/os:sigevent",
        "//score/os:spawn",
        "//score/os:statvfs",
        "//score/os:string",
        "//score/os:sys_uio",
        "//score/os:sys_wait",
        "//score/os:syslog_impl",
        "//score/os:time",
        "//score/os/posix:ftw_posix",
        "//score/os/utils:detect_os",
        "//score/os/utils:machine",
        "//score/os/utils:mqueue",
        "//score/os/utils:signal",
        "//score/os/utils:spinlock",
        "//score/os/utils:tcp_keep_alive",
        "//score/os/utils:thread",
        "//score/os/utils/acl:acl",
        "//score/os/utils/inotify:inotify_instance_impl",
        "//score/os/utils/interprocess:interprocess_notification",
        "//score/result/rust:result_cxx",
        "//score/result/rust:result_rs",
        "//score/serialization:serialization",
        "//score/serialization/strategies:hex_string_to_bytes",
        "//score/serialization/strategies:uds_strategy",
        "//score/static_reflection_with_serialization/serialization:serialization",
        "//score/string_manipulation/arguments:arguments",
        "//score/sync:sync",
        "//score/thread:thread",
        "//score/utils:base64",
        "//score/utils/string_registry:string_registry",
        "//third_party/openssl:openssl_crypto_impl",
        "@flatbuffers//:runtime_cc",
    ],
    visibility = ["//visibility:public"],
)
