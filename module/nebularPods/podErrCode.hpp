/// @file
#pragma once

#include <flagStacker/output/cmdErrCode.hpp>

/// every error of neb. flagStacker defines the ones about arguments.
namespace by::cmdErrCode {
#define PAIRX BY_CMD_ERR
    // project:
    PAIRX(NO_PROJECT, "cannot find manifest.stela")
    PAIRX(INVALID_MANIFEST, "invalid project manifest")
    PAIRX(IMPORT_COUNT, "local install requires one direct import")
    PAIRX(EMPTY_PROJECT, "--project needs a folder")

    // source:
    PAIRX(MISSING_SOURCE, "provide --source <folder>")
    PAIRX(NO_SOURCE_MANIFEST, "expected a local manifest")
    PAIRX(INVALID_SOURCE_POD, "expected a Byeol source pod")
    PAIRX(INVALID_ENTRY, "expected a folder of .byeol files within the pod")
    PAIRX(INDIRECT_IMPORT, "cannot install indirect imports yet")
    PAIRX(NAME_MISMATCH, "expected %s, found %s")
    PAIRX(VERSION_MISMATCH, "expected %s, found %s")

    // target:
    PAIRX(TARGET_IS_LINK, "refusing a symlink in the installation path")
    PAIRX(TARGET_IN_SOURCE, "cannot install inside the source pod")
    PAIRX(TARGET_OCCUPIED, "installation directory already occupied")

    // install:
    PAIRX(INSTALL_BUSY, "staging directory already exists")
    PAIRX(SOURCE_CHANGED, "source changed during installation")
    PAIRX(TARGET_APPEARED, "target appeared during install")
#undef PAIRX
} // namespace by::cmdErrCode
