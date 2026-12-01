/********************************************************************************
 * Copyright (c) 2025 Contributors to the Eclipse Foundation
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
#include "score/filesystem/path.h"

#include <gtest/gtest.h>
#include <memory>

namespace score
{
namespace filesystem
{
namespace
{

TEST(Path, DefaultConstructedPathIsEmpty)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that a default constructed Path returns an empty native string.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a default constructed unit
    Path unit{};

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is empty
    EXPECT_EQ(native_path, "");
}

TEST(Path, ConstructedByStdString)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that a Path constructed from an rvalue std::string returns the same string in native format.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a Path that is constructed by a std::string
    Path unit = std::string{"/some/path"};

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is equals the provided one
    EXPECT_EQ(native_path, "/some/path");
}

TEST(Path, ConstructedByConstStdString)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that a Path constructed from a const std::string lvalue returns the same string in native format.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a Path that is constructed by a std::string
    const std::string s{"/some/path"};
    Path unit{s};

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is equals the provided one
    EXPECT_EQ(native_path, "/some/path");
}

TEST(Path, ConstructedByCharArray)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that a Path constructed from a string literal returns the same string in native format.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a Path that is constructed by a const char[?]
    Path unit = "/some/path";

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is equals the provided one
    EXPECT_EQ(native_path, "/some/path");
}

TEST(Path, ConstructedByCharPointer)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that a Path constructed from a const char pointer returns the same string in native format.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a Path that is constructed by a const char*
    const char* x = "/some/path";
    Path unit = x;

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is equals the provided one
    EXPECT_EQ(native_path, "/some/path");
}

TEST(Path, CopyConstructed)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that a Path copy constructed from another Path holds the same native string.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a Path that is copy constructed
    Path other{std::string{"/some/path"}};
    Path unit = other;

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is equals the provided one
    EXPECT_EQ(native_path, "/some/path");
}

TEST(Path, MoveConstructed)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that a Path move constructed from another Path holds the original native string.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a Path that is move constructed
    Path other{std::string{"/some/path"}};
    Path unit = std::move(other);

    // When requesting it in native format
    const auto& native_path = unit.Native();

    // Then the path is equals the provided one
    EXPECT_EQ(native_path, "/some/path");
}

TEST(Path, AppendRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that appending a relative Path with operator/= to '/foo' inserts a separator and yields '/foo/bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path
    Path unit{"/foo"};

    // When appending a relative path
    unit /= Path{"bar"};

    // Then the path is appended including a separator
    EXPECT_EQ(unit.Native(), "/foo/bar");
}

TEST(Path, AppendEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that appending an empty Path to '/foo' only adds a trailing separator and yields '/foo/'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path
    Path unit{"/foo"};

    // When appending an empty path
    unit /= Path{""};

    // Then only a separator is added
    EXPECT_EQ(unit.Native(), "/foo/");
}

TEST(Path, AppendToEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that appending 'foo' to an empty Path adds no separator and yields 'foo'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path
    Path unit{""};

    // When appending an empty path
    unit /= Path{"foo"};

    // Then only a separator is added
    EXPECT_EQ(unit.Native(), "foo");
}

TEST(Path, AppendAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that appending an absolute Path to '/foo' replaces the existing path and yields '/bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path
    Path unit{"/foo"};

    // When appending an absolute path
    unit /= Path{"/bar"};

    // Then the old path is replaced
    EXPECT_EQ(unit.Native(), "/bar");
}

TEST(Path, AppendPathWithExistingSeparator)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that Append on a path with a trailing separator ('/foo/') does not add a second separator "
                   "and yields '/foo/bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path with a trailing separator
    Path unit{"/foo/"};

    // When appending a path
    unit.Append("bar");

    // Then there is no double separator
    EXPECT_EQ(unit.Native(), "/foo/bar");
}

TEST(Path, AppendString)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that appending a std::string or string literal with an absolute value to '/foo' is treated "
                   "as a path and replaces it with '/bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path
    Path unit{"/foo"};

    // When appending a string
    unit /= "/bar";

    // Then it is treated as path
    EXPECT_EQ(unit.Native(), "/bar");
}

TEST(Path, AppendStringViewPointingToStringLiteral)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that appending a std::string_view with an absolute value to '/foo' is treated as a path and "
                   "replaces it with '/bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path
    Path unit{"/foo"};

    // When appending a string view pointing to a string literal
    unit /= std::string_view{"/bar"};

    // Then it is treated as path
    EXPECT_EQ(unit.Native(), "/bar");
}

TEST(Path, IsAbsoluteOnEmpty)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that IsAbsolute returns false for an empty path.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an empty path
    Path unit{};

    // When checking if it is absolute
    const auto absolute = unit.IsAbsolute();

    // Then it is not
    EXPECT_FALSE(absolute);
}

TEST(Path, IsAbsoluteOnAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that IsAbsolute returns true for the path '/home'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an absolute path
    Path unit{"/home"};

    // When checking if it is absolute
    const auto absolute = unit.IsAbsolute();

    // Then it is
    EXPECT_TRUE(absolute);
}

TEST(Path, IsRelativeOnAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that IsRelative returns false for the absolute path '/home'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an absolute path
    Path unit{"/home"};

    // When checking if it is relative
    const auto relative = unit.IsRelative();

    // Then it is not
    EXPECT_FALSE(relative);
}

TEST(Path, IsAbsoluteOnRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that IsAbsolute returns false for the relative path './home'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a relative path
    Path unit{"./home"};

    // When checking if it is absolute
    const auto absolute = unit.IsAbsolute();

    // Then it is not
    EXPECT_FALSE(absolute);
}

TEST(Path, IsRelativeOnRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that IsRelative returns true for the relative path './home'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a relative path
    Path unit{"./home"};

    // When checking if it is relative
    const auto relative = unit.IsRelative();

    // Then it is
    EXPECT_TRUE(relative);
}

TEST(Path, CheckForRootName)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that HasRootName returns false for a POSIX path such as '/home/some/path'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path without root-name
    Path unit{"/home/some/path"};

    // When checking if the path has a root name
    const auto has_root_name = unit.HasRootName();

    // Then it has not
    EXPECT_FALSE(has_root_name);
}

TEST(Path, GetRootDirectoryOnAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that RootDirectory of '/home' is '/' and HasRootDirectory returns true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an absolute path
    Path unit{"/home"};

    // When asking for the root directory
    const auto root_directory = unit.RootDirectory();

    // Then the root directory exists and is correct
    EXPECT_EQ(root_directory.Native(), "/");
    EXPECT_TRUE(unit.HasRootDirectory());
}

TEST(Path, GetRootDirectoryOnRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that RootDirectory of a relative path is empty and HasRootDirectory returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a relative path
    Path unit{"home/some/path"};

    // When asking for the root directory
    const auto root_directory = unit.RootDirectory();

    // Then the root directory does not exist and is empty
    EXPECT_EQ(root_directory.Native(), "");
    EXPECT_FALSE(unit.HasRootDirectory());
}

TEST(Path, GetRootPathOnAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that RootPath of '/home' is '/' and HasRootPath returns true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an absolute path
    Path unit{"/home"};

    // When asking for the root path
    const auto root_directory = unit.RootPath();

    // Then the root path exists and is correct
    EXPECT_EQ(root_directory.Native(), "/");
    EXPECT_TRUE(unit.HasRootPath());
}

TEST(Path, GetRootPathOnRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that RootPath of a relative path is empty and HasRootPath returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a relative path
    Path unit{"home/some/path"};

    // When asking for the root path
    const auto root_directory = unit.RootPath();

    // Then the root path does not exist and is empty
    EXPECT_EQ(root_directory.Native(), "");
    EXPECT_FALSE(unit.HasRootPath());
}

TEST(Path, RelativePathOfAbsoluteOne)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that RelativePath of '/home/some/path' strips the root and returns 'home/some/path', with "
                   "HasRelativePath true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an absolute path
    Path unit{"/home/some/path"};

    // When asking for the relative path
    const auto relative_path = unit.RelativePath();

    // Then it exists and is correct
    EXPECT_EQ(relative_path.Native(), "home/some/path");
    EXPECT_TRUE(unit.HasRelativePath());
}

TEST(Path, RelativePathOfRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that RelativePath of an already relative path returns it unchanged, with HasRelativePath true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an relative path
    Path unit{"home/some/path"};

    // When asking for the relative path
    const auto relative_path = unit.RelativePath();

    // Then it exists and is correct
    EXPECT_EQ(relative_path.Native(), "home/some/path");
    EXPECT_TRUE(unit.HasRelativePath());
}

TEST(Path, RelativePathOfEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that RelativePath of an empty path is empty and HasRelativePath returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an empty path
    Path unit{};

    // When asking for the relative path
    const auto relative_path = unit.RelativePath();

    // Then it does not exist and is empty
    EXPECT_EQ(relative_path.Native(), "");
    EXPECT_FALSE(unit.HasRelativePath());
}

TEST(Path, RelativePathOfRootPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that RelativePath of '/' is empty and HasRelativePath returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given an root path
    Path unit{"/"};

    // When asking for the relative path
    const auto relative_path = unit.RelativePath();

    // Then it does not exist and is empty
    EXPECT_EQ(relative_path.Native(), "");
    EXPECT_FALSE(unit.HasRelativePath());
}

TEST(Path, ResolveParentPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that ParentPath returns the expected parent for typical, empty, root, repeated-separator, "
                   "trailing-separator and dot-segment paths, matching the std::filesystem reference results.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // The test data was checked on page https://en.cppreference.com/w/cpp/filesystem/path/parent_path
    EXPECT_STREQ(Path{"/var/tmp/example.txt"}.ParentPath().CStr(), "/var/tmp");
    EXPECT_STREQ(Path{""}.ParentPath().CStr(), "");
    EXPECT_STREQ(Path{"/"}.ParentPath().CStr(), "/");
    EXPECT_STREQ(Path{"///"}.ParentPath().CStr(), "///");
    EXPECT_STREQ(Path{"/.//"}.ParentPath().CStr(), "/.");
    EXPECT_STREQ(Path{"/tmp"}.ParentPath().CStr(), "/");
    EXPECT_STREQ(Path{"asd"}.ParentPath().CStr(), "");
    EXPECT_STREQ(Path{"aaa/"}.ParentPath().CStr(), "aaa");
    EXPECT_STREQ(Path{"/aaa/bbb/"}.ParentPath().CStr(), "/aaa/bbb");
    EXPECT_STREQ(Path{"../.././"}.ParentPath().CStr(), "../../.");
}

TEST(Path, HasParentPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that HasParentPath returns true for '/', '/tmp' and '/tmp/file' and false for an empty path "
                   "and a bare filename.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_TRUE(Path{"/"}.HasParentPath());
    EXPECT_TRUE(Path{"/tmp"}.HasParentPath());
    EXPECT_TRUE(Path{"/tmp/file"}.HasParentPath());
    EXPECT_FALSE(Path{""}.HasParentPath());
    EXPECT_FALSE(Path{"file"}.HasParentPath());
}

TEST(Path, ResolveFilename)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that Filename of '/hello/world' returns 'world' and HasFilename returns true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path with a filename
    Path unit{"/hello/world"};

    // When asking for the filename
    const auto filename = unit.Filename();

    // Then it exists and is returned
    EXPECT_EQ(filename.Native(), "world");
    EXPECT_TRUE(unit.HasFilename());
}

TEST(Path, ResolveSimpleFilename)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that Filename of the single-component path 'world' returns 'world' and HasFilename returns true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path with a filename
    Path unit{"world"};

    // When asking for the filename
    const auto filename = unit.Filename();

    // Then it exists and is returned
    EXPECT_EQ(filename.Native(), "world");
    EXPECT_TRUE(unit.HasFilename());
}

TEST(Path, ResolveFilenameWithoutFilename)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that Filename of a path ending with a separator ('/hello/') is empty and HasFilename returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path with an empty filename
    Path unit{"/hello/"};

    // When asking for the filename
    const auto filename = unit.Filename();

    // Then it does not exist and is empty
    EXPECT_EQ(filename.Native(), "");
    EXPECT_FALSE(unit.HasFilename());
}

TEST(Path, FilenameWithExtension)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that Extension of '/foo/bar/test.txt' returns '.txt' and HasExtension returns true.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a filename with an extension
    Path unit{"/foo/bar/test.txt"};

    // When asking for the extension
    const auto extension = unit.Extension();

    // Then the extension is returned and exists
    EXPECT_EQ(extension.Native(), ".txt");
    EXPECT_TRUE(unit.HasExtension());
}

TEST(Path, FilenameStartsWithPeriod)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that a filename starting with a period only ('.ssh') has an empty extension and HasExtension "
                   "returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path which starts with period (.) character
    Path unit{"/foo/bar/.ssh"};

    // When asking for the extension
    const auto extension = unit.Extension();

    // Then the extension is returned
    EXPECT_EQ(extension.Native(), "");
    EXPECT_FALSE(unit.HasExtension());
}

TEST(Path, NoFileNameOnlyCurrentDir)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that a path whose last component is '.' has an empty extension and HasExtension returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path with no extension but only a dot (current dir)
    Path unit{"/foo/bar/."};

    // When asking for the extension
    const auto extension = unit.Extension();

    // Then it does not exist
    EXPECT_EQ(extension.Native(), "");
    EXPECT_FALSE(unit.HasExtension());
}

TEST(Path, NoFilenameOnlyParentDir)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that a path whose last component is '..' has an empty extension and HasExtension returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a path with no extension but only a dot-dot (parent dir)
    Path unit{"/foo/bar/.."};

    // When asking for the extension
    const auto extension = unit.Extension();

    // Then it does not exist
    EXPECT_EQ(extension.Native(), "");
    EXPECT_FALSE(unit.HasExtension());
}

TEST(Path, NoExtension)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that a filename without a dot ('/foo/bar') has an empty extension and HasExtension returns false.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given a filename without an extension (e.g. a dir)
    Path unit{"/foo/bar"};

    // When asking for an extension
    const auto extension = unit.Extension();

    // Then it does not exist
    EXPECT_EQ(extension.Native(), "");
    EXPECT_FALSE(unit.HasExtension());
}

TEST(Path, CheckStem)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that Stem returns the filename without its last extension for regular, multi-extension, "
                   "dot-prefixed, dot-only and empty filenames.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_EQ(Path{"foo/bar/filename.ext"}.Stem().Native(), "filename");
    EXPECT_EQ(Path{"foo/bar/filename.ext.ext2"}.Stem().Native(), "filename.ext");
    EXPECT_EQ(Path{"foo/bar/.zzz"}.Stem().Native(), ".zzz");
    EXPECT_EQ(Path{"foo/bar/..zzz"}.Stem().Native(), ".");
    EXPECT_EQ(Path{"foo/bar/."}.Stem().Native(), ".");
    EXPECT_EQ(Path{"foo/bar/.."}.Stem().Native(), "..");
    EXPECT_EQ(Path{"foo/bar/"}.Stem().Native(), "");
    EXPECT_EQ(Path{""}.Stem().Native(), "");
}

std::string LexicallyNormal(const Path& unit)
{
    return unit.LexicallyNormal().Native();
}

TEST(Path, PathsAreLexicallyNormalized)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that LexicallyNormal collapses repeated separators and '.' and '..' segments, clamps '..' at "
                   "the root, keeps leading '..' on relative paths, and treats backslash as a regular character.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_EQ(LexicallyNormal("./"), ".");
    EXPECT_EQ(LexicallyNormal("hey/bla/../bla2/./../bla-bla/"), "hey/bla-bla/");
    EXPECT_EQ(LexicallyNormal("hey/bla/../bla2/./bla-bla/"), "hey/bla2/bla-bla/");
    EXPECT_EQ(LexicallyNormal("/root/../../../../../../foo/"), "/foo/");
    EXPECT_EQ(LexicallyNormal("/root/../../../../../../foo"), "/foo");
    EXPECT_EQ(LexicallyNormal(""), "");
    EXPECT_EQ(LexicallyNormal("/"), "/");
    EXPECT_EQ(LexicallyNormal("/hello/foo/////bar//.//tar"), "/hello/foo/bar/tar");
    // backslash is not a separator for POSIX
    EXPECT_EQ(LexicallyNormal("/hello/foo/\\//\\//bar//\\.//tar"), "/hello/foo/\\/\\/bar/\\./tar");
    EXPECT_EQ(LexicallyNormal("/hello/foo///////bar///.//tar"), "/hello/foo/bar/tar");
    EXPECT_EQ(LexicallyNormal("./foo/bar/"), "foo/bar/");
    EXPECT_EQ(LexicallyNormal("./foo/bar/."), "foo/bar/");
    EXPECT_EQ(LexicallyNormal("../../../../"), "../../../..");
    EXPECT_EQ(LexicallyNormal("/../../../"), "/");
    EXPECT_EQ(LexicallyNormal("/../../../foo"), "/foo");
    EXPECT_EQ(LexicallyNormal("/../../../foo/../bar/tar"), "/bar/tar");
    EXPECT_EQ(LexicallyNormal("/opt/foo/"), "/opt/foo/");
    EXPECT_EQ(LexicallyNormal("/opt/foo/.."), "/opt/");
    EXPECT_EQ(LexicallyNormal("/opt/foo/../"), "/opt/");
    EXPECT_EQ(LexicallyNormal(".."), "..");
    EXPECT_EQ(LexicallyNormal("../"), "..");
    EXPECT_EQ(LexicallyNormal("/.."), "/");
    EXPECT_EQ(LexicallyNormal("/../"), "/");
    EXPECT_EQ(LexicallyNormal("/."), "/");
    EXPECT_EQ(LexicallyNormal("/home/user/.profile"), "/home/user/.profile");
    EXPECT_EQ(LexicallyNormal("/home/user/..profile"), "/home/user/..profile");
    EXPECT_EQ(LexicallyNormal("ab/../"), ".");
    EXPECT_EQ(LexicallyNormal("ab/.."), ".");
    EXPECT_EQ(LexicallyNormal("foo/ab./../"), "foo/");
    EXPECT_EQ(LexicallyNormal("foo/ab../../"), "foo/");
    EXPECT_EQ(LexicallyNormal("foo/a.b/../"), "foo/");
    EXPECT_EQ(LexicallyNormal("foo/a..b/../"), "foo/");
    EXPECT_EQ(LexicallyNormal("foo/.b/../"), "foo/");
    EXPECT_EQ(LexicallyNormal("foo/..b/../"), "foo/");
    EXPECT_EQ(LexicallyNormal("foo/./../"), ".");
    EXPECT_EQ(LexicallyNormal("./././hello/foo/./bar/././tar/./."), "hello/foo/bar/tar/");
    EXPECT_EQ(LexicallyNormal("./."), ".");
}

TEST(Path, Empty)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that Empty returns true for a default constructed Path.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path unit{};

    EXPECT_TRUE(unit.Empty());
}

TEST(Path, NotEmpty)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that Empty returns false for the non-empty path '/foo'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path unit{"/foo"};

    EXPECT_FALSE(unit.Empty());
}

TEST(Path, CStrConverter)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that CStr returns a null-terminated string equal to the path content '/foo'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path unit{"/foo"};

    EXPECT_STREQ(unit.CStr(), "/foo");
}

TEST(Path, ImplicitStringConversion)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that a Path converts implicitly to std::string with the same content.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path unit{"/foo"};

    std::string string = unit;

    EXPECT_EQ(string, "/foo");
}

TEST(Path, NotEqual)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that operator!= returns true for the different paths '/foo' and '/bar' and false for two equal paths.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path foo{"/foo"};
    Path foo2{"/foo"};
    Path bar{"/bar"};

    EXPECT_TRUE(foo != bar);
    EXPECT_FALSE(foo != foo2);
}

class PathLessThan : public ::testing::TestWithParam<std::tuple<std::string_view, std::string_view>>
{
};

TEST_P(PathLessThan, LessThan)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that operator< on Paths orders them like the underlying strings for empty, simple and "
                   "absolute-versus-relative inputs, and that equal strings yield equal paths.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given two strings with arbitrary order
    auto [a, b] = GetParam();
    Path path_a{std::string{a}};
    Path path_b{std::string{b}};

    // When one string is less than the other
    if (a < b)
    {
        // Then the same ordering applies to the paths
        EXPECT_LT(path_a, path_b);
    }
    else if (b < a)
    {
        EXPECT_LT(path_b, path_a);
    }
    // else, if no string is less than the other
    else
    {
        // then the paths are equal
        EXPECT_EQ(path_a, path_b);
    }
}

INSTANTIATE_TEST_SUITE_P(SamplePaths,
                         PathLessThan,
                         ::testing::Values(std::make_tuple("", ""),
                                           std::make_tuple("a", "b"),
                                           std::make_tuple("/a", "a")));

class PathIteratorFixture : public ::testing::Test
{
  public:
    std::vector<Path> PathToArray(const Path& path)
    {
        std::vector<Path> array;
        for (const auto& p : path)
        {
            array.emplace_back(p);
        }
        return array;
    }
    std::vector<Path> PathToArray(const char* path)
    {
        return PathToArray(Path{path});
    }
};

TEST_F(PathIteratorFixture, SplitAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that iterating '/foo/bar.txt' yields three elements: '/', 'foo' and 'bar.txt'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("/foo/bar.txt");

    ASSERT_EQ(array.size(), 3);
    EXPECT_STREQ(array.at(0).CStr(), "/");
    EXPECT_STREQ(array.at(1).CStr(), "foo");
    EXPECT_STREQ(array.at(2).CStr(), "bar.txt");
}

TEST_F(PathIteratorFixture, SplitRelativePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that iterating 'foo/bar.txt' yields two elements: 'foo' and 'bar.txt'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("foo/bar.txt");

    ASSERT_EQ(array.size(), 2);
    EXPECT_STREQ(array.at(0).CStr(), "foo");
    EXPECT_STREQ(array.at(1).CStr(), "bar.txt");
}

TEST_F(PathIteratorFixture, SplitEmptyPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that iterating an empty path yields no elements.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("");

    EXPECT_EQ(array.size(), 0);
}

TEST_F(PathIteratorFixture, SplitRootPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that iterating '/' yields exactly one element '/'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("/");

    EXPECT_EQ(array.size(), 1);
    EXPECT_STREQ(array.at(0).CStr(), "/");
}

TEST_F(PathIteratorFixture, SplitSeveralSeparators)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that iterating a path made only of separators ('/////') yields a single element containing "
                   "all separators.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("/////");

    EXPECT_EQ(array.size(), 1);
    EXPECT_STREQ(array.at(0).CStr(), "/////");
}

TEST_F(PathIteratorFixture, SplitSeveralSeparatorsInAbsolutePath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that iterating '///foo/////bar.txt' yields '/', 'foo' and 'bar.txt', collapsing the repeated "
                   "separators between names.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("///foo/////bar.txt");

    ASSERT_EQ(array.size(), 3);
    EXPECT_STREQ(array.at(0).CStr(), "/");
    EXPECT_STREQ(array.at(1).CStr(), "foo");
    EXPECT_STREQ(array.at(2).CStr(), "bar.txt");
}

TEST_F(PathIteratorFixture, PathToArrayWithouSeparator)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that iterating a path without separator ('foo') yields a single element 'foo'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("foo");

    ASSERT_EQ(array.size(), 1);
    EXPECT_STREQ(array.at(0).CStr(), "foo");
}

TEST_F(PathIteratorFixture, SplitRelativePathDot)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that iterating './foo/bar.txt' yields '.', 'foo' and 'bar.txt'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("./foo/bar.txt");

    ASSERT_EQ(array.size(), 3);
    EXPECT_STREQ(array.at(0).CStr(), ".");
    EXPECT_STREQ(array.at(1).CStr(), "foo");
    EXPECT_STREQ(array.at(2).CStr(), "bar.txt");
}

TEST_F(PathIteratorFixture, SplitRelativePathDotDot)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that iterating '../foo/bar.txt' yields '..', 'foo' and 'bar.txt'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    const auto& array = PathToArray("../foo/bar.txt");

    ASSERT_EQ(array.size(), 3);
    EXPECT_STREQ(array.at(0).CStr(), "..");
    EXPECT_STREQ(array.at(1).CStr(), "foo");
    EXPECT_STREQ(array.at(2).CStr(), "bar.txt");
}

TEST(PathIterator, LongPathIncrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that incrementing an iterator over '/foo/bar.txt' visits '/', 'foo' and 'bar.txt' in order "
                   "and reaches end(), and that incrementing past end() terminates the process.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"/foo/bar.txt"};

    auto iterator = path.begin();
    EXPECT_EQ(*iterator, Path{"/"});

    ++iterator;
    EXPECT_EQ(*iterator, Path{"foo"});

    ++iterator;
    EXPECT_EQ(*iterator, Path{"bar.txt"});

    ++iterator;
    EXPECT_EQ(iterator, path.end());

    EXPECT_DEATH(++iterator, "");
}

TEST(PathIterator, ShortPathIncrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that incrementing an iterator over the single-element path 'bar.txt' reaches end(), and that "
                   "incrementing past end() terminates the process.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"bar.txt"};

    auto iterator = path.begin();
    EXPECT_EQ(*iterator, Path{"bar.txt"});

    ++iterator;
    EXPECT_EQ(iterator, path.end());

    EXPECT_DEATH(++iterator, "");
}

TEST(PathIterator, EmptyPathIncrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that begin() equals end() for an empty path and that incrementing the iterator terminates the process.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{""};

    auto iterator = path.begin();
    EXPECT_EQ(iterator, path.end());

    EXPECT_DEATH(++iterator, "");
}

TEST(PathIterator, LongPathDecrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that decrementing an end() iterator over '/foo/bar.txt' visits 'bar.txt', 'foo' and '/' in "
                   "reverse order, and that decrementing before begin() terminates the process.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"/foo/bar.txt"};

    auto iterator = path.begin();

    ++iterator;
    ++iterator;
    ++iterator;
    EXPECT_EQ(iterator, path.end());

    --iterator;
    EXPECT_EQ(*iterator, Path{"bar.txt"});

    --iterator;
    EXPECT_EQ(*iterator, Path{"foo"});

    --iterator;
    EXPECT_EQ(*iterator, Path{"/"});

    EXPECT_DEATH(--iterator, "");
}

TEST(PathIterator, ShortPathDecrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that decrementing an end() iterator over 'bar.txt' returns to 'bar.txt', and that "
                   "decrementing before begin() terminates the process.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"bar.txt"};

    auto iterator = path.begin();

    ++iterator;
    EXPECT_EQ(iterator, path.end());

    --iterator;
    EXPECT_EQ(*iterator, Path{"bar.txt"});

    EXPECT_DEATH(--iterator, "");
}

TEST(PathIterator, EmptyPathDecrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty(
        "Description",
        "Check that begin() equals end() for an empty path and that decrementing the iterator terminates the process.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{""};

    auto iterator = path.begin();
    EXPECT_EQ(iterator, path.end());

    EXPECT_DEATH(--iterator, "");
}

TEST_F(PathIteratorFixture, ConcatPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that iterating the result of 'foo' / 'bar' yields the two elements 'foo' and 'bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path foo{"foo"};
    Path bar{"bar"};
    Path path = foo / bar;
    const auto& array = PathToArray(path);

    ASSERT_EQ(array.size(), 2);
    EXPECT_STREQ(array.at(0).CStr(), "foo");
    EXPECT_STREQ(array.at(1).CStr(), "bar");
}

TEST_F(PathIteratorFixture, AppendPath)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that iterating a path built by appending 'bar' to 'foo' with operator/= yields the two "
                   "elements 'foo' and 'bar'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path foo{"foo"};
    Path bar{"bar"};
    Path path = foo;
    path /= bar;
    const auto& array = PathToArray(path);

    ASSERT_EQ(array.size(), 2);
    EXPECT_STREQ(array.at(0).CStr(), "foo");
    EXPECT_STREQ(array.at(1).CStr(), "bar");
}

TEST(PathIterator, PostIncrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that post-increment advances the iterator to 'bar.txt' while the returned copy still equals "
                   "the previous position begin().");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};

    auto iterator = path.begin();
    EXPECT_EQ(*iterator, Path{"foo"});

    auto prevoius_iterator = iterator++;
    EXPECT_EQ(*iterator, Path{"bar.txt"});
    EXPECT_EQ(prevoius_iterator, path.begin());
}

TEST(PathIterator, PostDecrement)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that post-decrement moves the iterator from 'bar.txt' to 'foo' while the returned copy still "
                   "refers to 'bar.txt'.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};

    auto iterator = path.begin();

    ++iterator;
    ++iterator;
    EXPECT_EQ(iterator, path.end());

    --iterator;
    EXPECT_EQ(*iterator, Path{"bar.txt"});

    auto prevoius_iterator = iterator--;
    EXPECT_EQ(*iterator, Path{"foo"});
    EXPECT_EQ(*prevoius_iterator, Path{"bar.txt"});
}

TEST(PathIterator, Equality)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that == and != on iterators of the same path are symmetric, equal for the same position and "
                   "different for different positions.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};

    auto iterator_foo_1 = ++path.begin();
    auto iterator_foo_2 = ++path.begin();
    auto iterator_bar = ++ ++path.begin();

    // check ==
    EXPECT_TRUE(iterator_foo_1 == iterator_foo_2);
    EXPECT_TRUE(iterator_foo_2 == iterator_foo_1);
    EXPECT_FALSE(iterator_bar == iterator_foo_1);
    EXPECT_FALSE(iterator_foo_1 == iterator_bar);

    // check !=
    EXPECT_TRUE(iterator_foo_1 != iterator_bar);
    EXPECT_TRUE(iterator_bar != iterator_foo_1);
    EXPECT_FALSE(iterator_foo_1 != iterator_foo_2);
    EXPECT_FALSE(iterator_foo_2 != iterator_foo_1);
    EXPECT_FALSE(iterator_foo_2 != iterator_foo_1);
}

TEST(PathIterator, CompareIteratorsFromDifferentVariable)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that begin iterators of two distinct Path objects with equal content compare as not equal.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path1{"foo/bar.txt"};
    Path path2{"foo/bar.txt"};
    auto iterator1 = path1.begin();
    auto iterator2 = path2.begin();

    EXPECT_NE(iterator1, iterator2);
}

TEST(PathIterator, CompareWithEmptyIterator)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that a valid begin() iterator compares as not equal to a default constructed iterator.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};

    EXPECT_NE(path.begin(), Path::iterator{});
}

TEST(Path, ReplaceExtension)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that ReplaceExtension sets, replaces or removes the extension for inputs with and without "
                   "leading dot, empty or trailing-dot extensions, and for paths ending in '.' or a separator.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_STREQ(Path{""}.ReplaceExtension(".empty").CStr(), ".empty");
    EXPECT_STREQ(Path{"/foo/bar.jpg"}.ReplaceExtension(".png").CStr(), "/foo/bar.png");
    EXPECT_STREQ(Path{"/foo/bar.jpg"}.ReplaceExtension("png").CStr(), "/foo/bar.png");
    EXPECT_STREQ(Path{"/foo/bar.jpg"}.ReplaceExtension(".").CStr(), "/foo/bar.");
    EXPECT_STREQ(Path{"/foo/bar.jpg"}.ReplaceExtension("").CStr(), "/foo/bar");
    EXPECT_STREQ(Path{"/foo/bar."}.ReplaceExtension("png").CStr(), "/foo/bar.png");
    EXPECT_STREQ(Path{"/foo/bar"}.ReplaceExtension(".png").CStr(), "/foo/bar.png");
    EXPECT_STREQ(Path{"/foo/bar"}.ReplaceExtension("png").CStr(), "/foo/bar.png");
    EXPECT_STREQ(Path{"/foo/bar"}.ReplaceExtension(".").CStr(), "/foo/bar.");
    EXPECT_STREQ(Path{"/foo/bar"}.ReplaceExtension("").CStr(), "/foo/bar");
    EXPECT_STREQ(Path{"/foo/."}.ReplaceExtension(".png").CStr(), "/foo/..png");
    EXPECT_STREQ(Path{"/foo/."}.ReplaceExtension("png").CStr(), "/foo/..png");
    EXPECT_STREQ(Path{"/foo/."}.ReplaceExtension(".").CStr(), "/foo/..");
    EXPECT_STREQ(Path{"/foo/."}.ReplaceExtension("").CStr(), "/foo/.");
    EXPECT_STREQ(Path{"/foo/"}.ReplaceExtension(".png").CStr(), "/foo/.png");
    EXPECT_STREQ(Path{"/foo/"}.ReplaceExtension("png").CStr(), "/foo/.png");
}

TEST(Path, RemoveFilename)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that RemoveFilename strips the last component while keeping the trailing separator, and "
                   "leaves '/', empty paths and paths already ending in a separator unchanged.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    EXPECT_STREQ(Path{"foo/bar"}.RemoveFilename().CStr(), "foo/");
    EXPECT_STREQ(Path{"foo/"}.RemoveFilename().CStr(), "foo/");
    EXPECT_STREQ(Path{"/foo"}.RemoveFilename().CStr(), "/");
    EXPECT_STREQ(Path{"/"}.RemoveFilename().CStr(), "/");
    EXPECT_STREQ(Path{""}.RemoveFilename().CStr(), "");
}

TEST(PathIterator, CopyOperator)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that copy assigning an iterator to a default constructed iterator makes them compare equal.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};
    Path::iterator iterator = path.begin();
    Path::iterator iterator_copy{};

    iterator_copy = iterator;

    ASSERT_EQ(iterator, iterator_copy);
}

TEST(Path, CopyOperator_SelfAssignment)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that copy assigning a Path to itself leaves its content 'foo/bar.txt' unchanged.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};

    path = *std::addressof(path);

    EXPECT_STREQ(path.CStr(), "foo/bar.txt");
}

TEST(Path, MoveOperator_SelfAssignment)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that move assigning a Path to itself leaves its content 'foo/bar.txt' unchanged.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};
    Path& path_ref{path};  // we use ref to avoid clang build error

    path = std::move(path_ref);

    EXPECT_STREQ(path.CStr(), "foo/bar.txt");
}

TEST(PathIterator, CopyOperator_SelfAssignment)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that copy assigning an iterator to itself leaves it equal to path.begin().");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};
    Path::iterator iterator = path.begin();

    iterator = *std::addressof(iterator);

    ASSERT_EQ(iterator, path.begin());
}

TEST(PathIterator, MoveOperator_SelfAssignment)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description", "Check that move assigning an iterator to itself leaves it equal to path.begin().");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    Path path{"foo/bar.txt"};
    Path::iterator iterator = path.begin();
    Path::iterator& iterator_ref{iterator};  // we use ref to avoid clang build error

    iterator = std::move(iterator_ref);

    ASSERT_EQ(iterator, path.begin());
}

TEST(PathIterator, MoveOperator_Assignment)
{
    RecordProperty("PartiallyVerifies", "comp_req__filesystem__path_utilities");
    RecordProperty("Description",
                   "Check that move assigning an iterator over another Path makes the target iterator equal to the "
                   "begin() of that other Path.");
    RecordProperty("TestType", "requirements-based");
    RecordProperty("DerivationTechnique", "requirements-analysis");
    // Given two iterators on paths
    Path path{"foo/bar.txt"};
    Path path_2{"baz/fooz.txt"};
    Path::iterator iterator = path.begin();
    Path::iterator iterator_2 = path_2.begin();

    // When assigning one to the other by moving
    Path::iterator& iterator_2_ref{iterator_2};  // we use ref to avoid clang build error
    iterator = std::move(iterator_2_ref);

    // Then the target iterator is updated with the source iterator
    ASSERT_EQ(iterator, path_2.begin());
}

}  // namespace
}  // namespace filesystem
}  // namespace score
