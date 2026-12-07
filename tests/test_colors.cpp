#include "colors.h"

#include <QTest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

class TestColors : public QObject {
    Q_OBJECT

private:
    static std::shared_ptr<const ColorScheme> compile(const QByteArray &rules)
    {
        const QByteArray json = "{\"rules\":" + rules + "}";
        QString error;
        const auto scheme = ColorScheme::parse(json, &error);
        if (!scheme)
            qFatal("config did not compile: %s", qPrintable(error));
        return scheme;
    }

    static QString color(const std::shared_ptr<const ColorScheme> &scheme, const QString &name,
                         bool isDir = false, bool isLink = false, qint64 mtime = 1000000,
                         qint64 now = 1000000)
    {
        return scheme->matchColor(name, isDir, isLink, mtime, now);
    }

    static QJsonObject readJson(const QString &path)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        return QJsonDocument::fromJson(file.readAll()).object();
    }

private slots:
    void masksAreSpaceSeparatedCaseInsensitiveGlobs()
    {
        const auto rules = compile(R"([{"match":"*.JPG *.jpeg","color":1118481}])");
        QCOMPARE(color(rules, "photo.jpg"), QStringLiteral("#111111"));
        QCOMPARE(color(rules, "photo.JPEG"), QStringLiteral("#111111"));
        QCOMPARE(color(rules, "photo.png"), QString());
    }

    void plusPrefixIsALiteralGlob()
    {
        const auto rules = compile(R"([{"match":"+*","color":2236962}])");
        QCOMPARE(color(rules, "+keep"), QStringLiteral("#222222"));
        QCOMPARE(color(rules, "keep"), QString());
    }

    void kindLimitsARule()
    {
        const auto rules = compile(R"([
            {"match":"*","kind":"dir","color":3355443},
            {"match":"*","kind":"file","color":4473924}
        ])");
        QCOMPARE(color(rules, "src", true), QStringLiteral("#333333"));
        QCOMPARE(color(rules, "src", false), QStringLiteral("#444444"));
        QCOMPARE(color(rules, "src", false, true), QStringLiteral("#444444"));
    }

    void theLastMatchingRuleWins()
    {
        const auto rules = compile(R"([
            {"match":"*.cdr","color":5592405},
            {"match":"Backup_of_*.cdr","color":6710886}
        ])");
        QCOMPARE(color(rules, "drawing.cdr"), QStringLiteral("#555555"));
        QCOMPARE(color(rules, "Backup_of_drawing.cdr"), QStringLiteral("#666666"));
    }

    void timeRulesUseModificationTime()
    {
        auto rules = compile(R"([{"match":"*","newerThan":"5m","color":7829367}])");
        const qint64 now = 1000000;
        QCOMPARE(color(rules, "new", false, false, now - 60), QStringLiteral("#777777"));
        QCOMPARE(color(rules, "old", false, false, now - 301), QString());
        QCOMPARE(color(rules, "unknown", false, false, 0), QString());

        rules = compile(R"([{"match":"*","olderThan":"1d","color":8947848}])");
        QCOMPARE(color(rules, "old", false, false, now - 90000), QStringLiteral("#888888"));
        QCOMPARE(color(rules, "new", false, false, now - 60), QString());
    }

    void durationsAcceptUnitsAndCompounds()
    {
        const auto rules = compile(R"([{"match":"*","newerThan":"1h30m","color":10066329}])");
        QCOMPARE(color(rules, "a", false, false, 1000000 - 60 * 60), QStringLiteral("#999999"));
        QCOMPARE(color(rules, "a", false, false, 1000000 - 91 * 60), QString());
    }

    void aBrokenDurationDropsTheRule()
    {
        QString error;
        const auto scheme = ColorScheme::parse(
            R"({"rules":[{"match":"*","newerThan":"soon","color":11184810}]})", &error);
        QVERIFY(!scheme);
        QVERIFY(!error.isEmpty());
    }

    void timeRulesLayerOverTypeRules()
    {
        const auto rules = compile(R"([
            {"match":"*.txt","color":1118481},
            {"match":"*","newerThan":"20m","color":2236962}
        ])");
        QCOMPARE(color(rules, "notes.txt", false, false, 1000000 - 60), QStringLiteral("#222222"));
        QCOMPARE(color(rules, "notes.txt", false, false, 1000000 - 3600), QStringLiteral("#111111"));
    }

    void totalCommanderColorsAreBgrNumbers()
    {
        QCOMPARE(ColorScheme::parseColor(7339887), QStringLiteral("#6fff6f"));
        QCOMPARE(ColorScheme::parseColor(262145), QStringLiteral("#010004"));
        QCOMPARE(ColorScheme::parseColor(QStringLiteral("65535")), QStringLiteral("#ffff00"));
        QCOMPARE(ColorScheme::parseColor(QStringLiteral("#abc")), QStringLiteral("#aabbcc"));
        QCOMPARE(ColorScheme::parseColor(QStringLiteral("#A1B2C3")), QStringLiteral("#a1b2c3"));
        QCOMPARE(ColorScheme::parseColor(QStringLiteral("accent")), QStringLiteral("accent"));
        QCOMPARE(ColorScheme::parseColor(QStringLiteral("nonsense")), QString());
    }

    void parseConfigRejectsBrokenFiles()
    {
        QString error;
        QVERIFY(!ColorScheme::parse("{", &error));
        QVERIFY(error.contains("valid JSON"));

        error.clear();
        QVERIFY(!ColorScheme::parse(R"({"enabled":true})", &error));
        QVERIFY(error.contains("rules"));

        const auto empty = ColorScheme::parse(R"({"rules":[]})", &error);
        QVERIFY(empty);
        QVERIFY(empty->enabled);

        error.clear();
        QVERIFY(!ColorScheme::parse(R"({"rules":[{"match":"*"}]})", &error));

        const auto good = ColorScheme::parse(
            R"({"enabled":false,"adapt":false,"rules":[{"match":"*.jpg","color":7339887}]})");
        QVERIFY(good);
        QVERIFY(!good->enabled);
        QVERIFY(!good->adapt);
        QCOMPARE(good->rules.size(), 1);
    }

    void defaultRulesCoverTheTotalCommanderTypes()
    {
        QString error;
        const auto scheme = ColorScheme::parse(ColorScheme::defaultJson(), &error);
        QVERIFY2(scheme, qPrintable(error));
        const qint64 old = 1000000 - 2 * 86400;
        const auto at = [&](const QString &name) { return color(scheme, name, false, false, old); };

        QCOMPARE(at("drawing.cdr"), QStringLiteral("#ffff91"));
        QCOMPARE(at("model.obj"), QStringLiteral("#ff8080"));
        QCOMPARE(at("photo.jpg"), QStringLiteral("#f76cdb"));
        QCOMPARE(at("track.mp3"), QStringLiteral("#6fff6f"));
        QCOMPARE(at("movie.mkv"), QStringLiteral("#6fd7ff"));
        QCOMPARE(at("backup.zip"), QStringLiteral("#a8a8a8"));
        QCOMPARE(at("program.exe"), QStringLiteral("#ffff00"));
        QCOMPARE(at("program.AppImage"), QStringLiteral("#ffff00"));
        QCOMPARE(at("notes.md"), QStringLiteral("#b5affa"));
        QCOMPARE(at("main.cpp"), QStringLiteral("#7fd4c1"));
        QCOMPARE(at("Backup_of_drawing.cdr"), QStringLiteral("#4b9696"));
        QCOMPARE(at("+keep"), QStringLiteral("#fdf59f"));
        QCOMPARE(at("plain"), QString());
    }

    void defaultFoldersFollowTheAgeLayersThenAccent()
    {
        const auto scheme = ColorScheme::parse(ColorScheme::defaultJson());
        // A just-changed folder is "changed in the last 5 minutes"; once it is
        // older than a day no age rule matches and the folder accent shows.
        QCOMPARE(color(scheme, "recent", true), QStringLiteral("#36a3ff"));
        QCOMPARE(color(scheme, "old", true, false, 1000000 - 2 * 86400), QStringLiteral("accent"));
    }

    void defaultAgeRulesLayerFromADayToFiveMinutes()
    {
        const auto scheme = ColorScheme::parse(ColorScheme::defaultJson());
        const qint64 now = 1000000;
        const auto at = [&](qint64 ago) { return color(scheme, "a.txt", false, false, now - ago, now); };

        QCOMPARE(at(60), QStringLiteral("#36a3ff"));
        QCOMPARE(at(600), QStringLiteral("#2f7bd0"));
        QCOMPARE(at(3600), QStringLiteral("#5f7590"));
        QCOMPARE(at(2 * 86400), QStringLiteral("#b5affa"));

        // Age layers are not for files only: a recent folder gets them too.
        QCOMPARE(color(scheme, "recent", true, false, now - 60, now), QStringLiteral("#36a3ff"));
        QCOMPARE(color(scheme, "old", true, false, now - 2 * 86400, now), QStringLiteral("accent"));
    }

    void adaptationKeepsColoursReadable()
    {
        const QColor dark = ColorResolver::adaptColor(
            QColor(QStringLiteral("#010004")), QColor(QStringLiteral("#e0e0e0")),
            QColor(QStringLiteral("#1a1a1a")));
        QVERIFY(dark.isValid());
        QVERIFY(dark != QColor(QStringLiteral("#010004")));

        const QColor light = ColorResolver::adaptColor(
            QColor(QStringLiteral("#ffff00")), QColor(QStringLiteral("#1a1a1a")),
            QColor(QStringLiteral("#ffffff")));
        QVERIFY(light.isValid());
        QVERIFY(light != QColor(QStringLiteral("#ffff00")));

        NamePalette palette;
        palette.foreground = QColor(QStringLiteral("#e0e0e0"));
        palette.background = QColor(QStringLiteral("#1a1a1a"));
        palette.accent = QColor(QStringLiteral("#3584e4"));

        QCOMPARE(ColorResolver::resolveColor("accent", palette, true).name(), palette.accent.name());
        QCOMPARE(ColorResolver::resolveColor("#f76cdb", palette, false).name(),
                 QStringLiteral("#f76cdb"));
    }

    void aReadableColourIsLeftAloneOnBothThemes()
    {
        QCOMPARE(ColorResolver::adaptColor(QColor(QStringLiteral("#f76cdb")),
                                           QColor(QStringLiteral("#e0e0e0")),
                                           QColor(QStringLiteral("#1a1a1a"))).name(),
                 QStringLiteral("#f76cdb"));
        QCOMPARE(ColorResolver::adaptColor(QColor(QStringLiteral("#1a5fb4")),
                                           QColor(QStringLiteral("#1a1a1a")),
                                           QColor(QStringLiteral("#ffffff"))).name(),
                 QStringLiteral("#1a5fb4"));
    }

    void configLivesNextToFolioConf()
    {
        // Organisation and application are both "folio"; the file must not
        // end up in ~/.config/folio/folio/.
        QStandardPaths::setTestModeEnabled(true);
        {
            Colors colors(nullptr);
            const QString expected =
                QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                + QStringLiteral("/folio/colors.json");
            QCOMPARE(colors.configPath(), expected);
            QVERIFY(QFileInfo::exists(expected));
            QVERIFY(colors.enabled());
        }
        QStandardPaths::setTestModeEnabled(false);
    }

    void togglingEnabledKeepsTheRules()
    {
        QStandardPaths::setTestModeEnabled(true);
        Colors colors(nullptr);
        colors.setEnabled(true);
        QVERIFY(colors.enabled());

        const QJsonObject before = readJson(colors.configPath());
        colors.setEnabled(false);
        QVERIFY(!colors.enabled());

        const QJsonObject after = readJson(colors.configPath());
        QCOMPARE(after.value("enabled").toBool(), false);
        QCOMPARE(after.value("rules").toArray().size(), before.value("rules").toArray().size());

        colors.setEnabled(true);
        QVERIFY(colors.enabled());
        QStandardPaths::setTestModeEnabled(false);
    }

    void reloadKeepsTheLastGoodRules()
    {
        QStandardPaths::setTestModeEnabled(true);
        {
            Colors colors(nullptr);
            const QString path = colors.configPath();

            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write("{\"enabled\":false,\"rules\":[]}");
            file.close();
            colors.reload();
            QVERIFY(colors.error().isEmpty());
            QVERIFY(!colors.enabled());

            QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
            file.write("{ not json");
            file.close();
            colors.reload();
            QVERIFY(!colors.error().isEmpty());
            QVERIFY(!colors.enabled());

            QFile::remove(path);
        }
        QStandardPaths::setTestModeEnabled(false);
    }

    void globMasksMatchLikeTheModel()
    {
        struct Case {
            const char *pattern;
            QStringList hits;
        };
        const QList<Case> cases{
            {"*.jpg", {"photo.jpg", "PHOTO.JPG"}},
            {"*.tar.gz", {"archive.tar.gz"}},
            {"file?.txt", {"file1.txt"}},
            {"[a-c]*.log", {"bravo.log"}},
            {"*[0-9].tmp", {"run1.tmp"}},
            {"[!a]*.cfg", {"boot.cfg", "root.cfg"}},
            {"*.[ch]", {"main.c", "main.h"}},
            {"foo*bar*", {"foo-bar-baz", "foo-bar"}},
            {"*~", {"draft~"}},
            {"*.JPG", {"photo.jpg", "PHOTO.JPG"}},
        };
        const QStringList names{
            "photo.jpg", "PHOTO.JPG", "archive.tar.gz", "file1.txt", "file12.txt",
            "bravo.log", "zulu.log", "run1.tmp", "run1.tmp.bak", "boot.cfg", "root.cfg",
            "main.c", "main.h", "main.o", "foo-bar-baz", "foo-bar", "draft~", "plain",
        };
        for (const Case &c : cases) {
            const QByteArray json = QByteArray("{\"rules\":[{\"match\":\"") + c.pattern
                + "\",\"kind\":\"file\",\"color\":\"#ffffff\"}]}";
            const auto rules = ColorScheme::parse(json);
            QVERIFY(rules);
            for (const QString &name : names) {
                const bool expected = c.hits.contains(name);
                QCOMPARE(color(rules, name, false, false, 100),
                         expected ? QStringLiteral("#ffffff") : QString());
            }
            QCOMPARE(rules->rules.size(), 1);
        }
    }
};

QTEST_GUILESS_MAIN(TestColors)
#include "test_colors.moc"
