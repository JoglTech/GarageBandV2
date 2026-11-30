#pragma once

#include <QString>

namespace gb {

class Project;

/// Reads and writes songs.
///
/// A song consists of a JSON document (*.gbproj) and a sibling media folder
/// ("<name> Media") with one 32-bit float WAV file per audio clip. The folder
/// name is stored in the document, so renaming the .gbproj file keeps working.
namespace ProjectSerializer {

inline constexpr int kFormatVersion = 1;
inline constexpr auto kFileSuffix = "gbproj";

/// Saves @p project to @p path (writes changed media first, then the document atomically).
bool save(Project &project, const QString &path, QString *error);

/// Loads @p path into @p project. On failure @p project is left untouched.
bool load(Project &project, const QString &path, QString *error);

QString mediaFolderName(const QString &projectPath);

} // namespace ProjectSerializer
} // namespace gb
