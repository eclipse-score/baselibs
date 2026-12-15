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

#include "score/os/acl_impl.h"

#include "score/mw/log/logging.h"

#include <cerrno>
#include <string_view>

// Degraded Android implementation of the ACL abstraction.
//
// Android (bionic) has no POSIX.1e ACL support. Every object reports "no ACL present" and every write succeeds without
// effect. As a consequence, per-user ACL entries are never stored on Android: callers that rely on ACL enforcement
// (for example per-user shared memory access) are not protected by this layer. Access control on Android is limited to
// the owner-based mode bits and needs to be handled by the caller where it matters.
//
// Each call logs a warning through score::mw::log (context "acl") so that the degraded behavior is visible.

namespace
{

void LogAclNotSupported(const std::string_view api_name) noexcept
{
    score::mw::log::LogWarn("acl") << "ACL " << api_name << " is not supported on Android: no-op.";
}

}  // namespace

namespace score
{
namespace os
{

score::cpp::expected<Acl::AclCollection, score::os::Error> AclInstance::acl_get_fd(
    const Acl::FileDescriptor file_descriptor) const noexcept
{
    LogAclNotSupported("acl_get_fd");
    static_cast<void>(file_descriptor);
    return Acl::AclCollection{nullptr};
}

score::cpp::expected<Acl::AclCollection, score::os::Error> AclInstance::acl_get_file(
    const std::string file_path) const noexcept
{
    LogAclNotSupported("acl_get_file");
    static_cast<void>(file_path);
    return Acl::AclCollection{nullptr};
}

score::cpp::expected<score::cpp::optional<Acl::Entry>, score::os::Error> AclInstance::acl_get_entry(
    const Acl::AclCollection collection,
    const Acl::EntryIndex index) const noexcept
{
    LogAclNotSupported("acl_get_entry");
    static_cast<void>(collection);
    static_cast<void>(index);
    // No entries exist, so iteration ends immediately.
    return score::cpp::nullopt;
}

score::cpp::expected<AclInstance::Tag, score::os::Error> AclInstance::acl_get_tag_type(
    const Acl::Entry entry) const noexcept
{
    LogAclNotSupported("acl_get_tag_type");
    static_cast<void>(entry);
    return Tag::kOther;
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_set_tag_type(const Acl::Entry entry,
                                                                           const Acl::Tag tag) const noexcept
{
    LogAclNotSupported("acl_set_tag_type");
    static_cast<void>(entry);
    static_cast<void>(tag);
    return {};
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_create_entry(Acl::AclCollection* const acl,
                                                                           Acl::Entry* const entry) const noexcept
{
    LogAclNotSupported("acl_create_entry");
    static_cast<void>(acl);
    if (entry != nullptr)
    {
        *entry = nullptr;
    }
    return {};
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_set_qualifier(const Acl::Entry entry,
                                                                            const void* const qualifier) const noexcept
{
    LogAclNotSupported("acl_set_qualifier");
    static_cast<void>(entry);
    static_cast<void>(qualifier);
    return {};
}

score::cpp::expected<void*, score::os::Error> AclInstance::acl_get_qualifier(const Acl::Entry entry) const noexcept
{
    LogAclNotSupported("acl_get_qualifier");
    static_cast<void>(entry);
    return static_cast<void*>(nullptr);
}

score::cpp::expected<bool, score::os::Error> AclInstance::acl_get_perm(const Acl::Permissions permission_set,
                                                                       const Acl::Permission permission) const noexcept
{
    LogAclNotSupported("acl_get_perm");
    static_cast<void>(permission_set);
    static_cast<void>(permission);
    return false;
}

void AclInstance::acl_get_permset(const Acl::Entry entry, Acl::Permissions* const permissions) const noexcept
{
    LogAclNotSupported("acl_get_permset");
    static_cast<void>(entry);
    static_cast<void>(permissions);
}

void AclInstance::acl_clear_perms(const Acl::Permissions permissions) const noexcept
{
    LogAclNotSupported("acl_clear_perms");
    static_cast<void>(permissions);
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_add_perm(const Acl::Permissions permissions,
                                                                       const Acl::Permission permission) const noexcept
{
    LogAclNotSupported("acl_add_perm");
    static_cast<void>(permissions);
    static_cast<void>(permission);
    return {};
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_calc_mask(Acl::AclCollection* const acl) const noexcept
{
    LogAclNotSupported("acl_calc_mask");
    static_cast<void>(acl);
    return {};
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_valid(const Acl::AclCollection acl) const noexcept
{
    LogAclNotSupported("acl_valid");
    static_cast<void>(acl);
    return {};
}

score::cpp::expected_blank<score::os::Error> AclInstance::acl_set_fd(const Acl::FileDescriptor file_descriptor,
                                                                     const Acl::AclCollection acl) const noexcept
{
    LogAclNotSupported("acl_set_fd");
    static_cast<void>(file_descriptor);
    static_cast<void>(acl);
    return {};
}

void AclInstance::acl_free(void* const object) const noexcept
{
    LogAclNotSupported("acl_free");
    static_cast<void>(object);
}

score::cpp::expected<char*, score::os::Error> AclInstance::acl_to_text(const Acl::AclCollection& acl,
                                                                       ssize_t* const len_p) const noexcept
{
    LogAclNotSupported("acl_to_text");
    static_cast<void>(acl);
    static_cast<void>(len_p);
    return score::cpp::make_unexpected(score::os::Error::createFromErrno(ENOTSUP));
}

}  // namespace os
}  // namespace score
