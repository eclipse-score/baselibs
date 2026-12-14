// *******************************************************************************
// Copyright (c) 2026 Contributors to the Eclipse Foundation
//
// See the NOTICE file(s) distributed with this work for additional
// information regarding copyright ownership.
//
// This program and the accompanying materials are made available under the
// terms of the Apache License Version 2.0 which is available at
// <https://www.apache.org/licenses/LICENSE-2.0>
//
// SPDX-License-Identifier: Apache-2.0
// *******************************************************************************

use std::os::raw::{c_int, c_void};

extern "C" {
    fn acl_init(count: c_int) -> *mut c_void;
    fn acl_free(obj: *mut c_void) -> c_int;
}

#[test]
fn rust_binary_links_libacl_symbols() {
    // SAFETY: acl_init allocates an empty ACL that is released by acl_free.
    unsafe {
        let acl = acl_init(1);
        assert!(!acl.is_null());
        assert_eq!(acl_free(acl), 0);
    }
}
