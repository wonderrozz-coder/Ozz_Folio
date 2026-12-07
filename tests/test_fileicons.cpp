#include "fileicons.h"

#include <QTest>

// The tables come from Yazi 2D; these pin the lookup order so a regenerate
// cannot quietly change what a common file looks like.
class TestFileIcons : public QObject {
    Q_OBJECT

private slots:
    void foldersUseTheirWellKnownGlyph()
    {
        const FileIcon git = FileIcons::forEntry(".git", true);
        QCOMPARE(git.glyph, QStringLiteral("\uE5FB"));
        QCOMPARE(git.color.name(), QStringLiteral("#00bcd4"));

        const FileIcon plain = FileIcons::forEntry("Projects", true);
        QCOMPARE(plain.glyph, QStringLiteral("\uF115"));
        QCOMPARE(plain.color.name(), QStringLiteral("#7f8c8d"));
    }

    void exactNamesWinOverExtensions()
    {
        const FileIcon makefile = FileIcons::forEntry("Makefile", false);
        QCOMPARE(makefile.glyph, QStringLiteral("\uE779"));
        QCOMPARE(FileIcons::forEntry("makefile", false).glyph, makefile.glyph);

        const FileIcon readme = FileIcons::forEntry("README.md", false);
        QCOMPARE(readme.glyph, QStringLiteral("\U000F00BA"));
    }

    void extensionsAreCaseInsensitiveAndTakeTheLastDot()
    {
        const FileIcon rust = FileIcons::forEntry("main.RS", false);
        QCOMPARE(rust.glyph, QStringLiteral("\uE68B"));
        QCOMPARE(rust.color.name(), QStringLiteral("#dea584"));

        QCOMPARE(FileIcons::forEntry("archive.tar.gZ", false).glyph,
                 FileIcons::forEntry("x.gz", false).glyph);
    }

    void unknownFilesFallBackToThePlainSheet()
    {
        const FileIcon unknown = FileIcons::forEntry("notes.unknownext", false);
        QCOMPARE(unknown.glyph, QStringLiteral("\uF016"));
        QCOMPARE(unknown.color.name(), QStringLiteral("#7f8c8d"));
    }

    void aLeadingDotIsNotAnExtension()
    {
        QCOMPARE(FileIcons::forEntry(".rs", false).glyph, QStringLiteral("\uF016"));
    }
};

QTEST_GUILESS_MAIN(TestFileIcons)
#include "test_fileicons.moc"
