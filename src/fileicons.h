#pragma once

#include <QColor>
#include <QString>

// One entry's glyph and colour. The tables and their colours are the Yazi 2D
// fork's (src/icons.rs), so a file looks the same in both managers.
struct FileIcon {
    QString glyph;
    QColor color;
};

namespace FileIcons {
// Files by exact name, then by extension; folders by their well-known name.
FileIcon forEntry(const QString &name, bool isDir);
}
