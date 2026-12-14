/********************************************************************************
 * Copyright (c) 2026 Contributors to the Eclipse Foundation
 *
 * See the NOTICE file(s) distributed with this work for additional
 * information regarding copyright ownership.
 *
 * This program and the accompanying materials are made available under the
 * terms of the Apache License Version 2.0 which is available at
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * SPDX-License-Identifier: Apache-2.0
 ********************************************************************************/
#ifndef THIRD_PARTY_SHM_ANDROID_SHM_ANDROID_H
#define THIRD_PARTY_SHM_ANDROID_SHM_ANDROID_H

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * POSIX shared memory for Android, backed by files in /dev/shm (tmpfs).
 *
 * Naming:
 *   - A leading '/' is required by POSIX but is stripped by this shim.
 *   - The remaining name must be a single path component, at most NAME_MAX
 *     (255) characters. It must not contain '/', and must not be "." or "..".
 *   - Invalid names fail with EINVAL in shm_open. In shm_unlink they fail with
 *     ENOENT, as POSIX requires for names that cannot exist.
 *   - shm_open never follows a symbolic link in /dev/shm (O_NOFOLLOW).
 *
 * Lifetime:
 *   - shm_unlink removes the name only. Mappings created before the unlink
 *     stay valid until they are unmapped, and the memory is freed after the
 *     last mapping and descriptor are closed.
 *   - The /dev/shm directory is created with sticky mode 1777 when missing,
 *     so users cannot delete or replace each other's objects.
 */
int shm_open(const char* name, int oflag, mode_t mode);
int shm_unlink(const char* name);

#ifdef __cplusplus
}
#endif

#endif /* THIRD_PARTY_SHM_ANDROID_SHM_ANDROID_H */
