#pragma once

#include <QColor>
#include <QHash>
#include <QJsonValue>
#include <QMutex>
#include <QObject>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <memory>
#include <optional>

class QFileSystemWatcher;
class Theme;

// The palette a name colour is resolved against. Symbolic rules keep the
// theme live; concrete colours are adapted to the current background.
struct NamePalette {
    QColor foreground;
    QColor background;
    QColor accent;
    QColor urgent;
    QColor muted;
};

// One compiled rule. The mask list is compiled once, when the config is
// loaded, never while a folder is being listed: "*.ext" becomes a set of
// suffixes checked against the dots in the name, and anything else becomes
// one regular expression.
struct ColorRule {
    enum class Kind { Any, File, Dir, Link };

    QString label;
    QStringList masks;
    Kind kind = Kind::Any;
    QString color;
    QSet<QString> suffixes;
    QRegularExpression regex;
    bool wildcard = false;
    std::optional<qint64> newerThan;
    std::optional<qint64> olderThan;
};

// An immutable, thread-safe snapshot of colors.json. Built on the GUI thread,
// read by the listing thread. Later rules win; time rules overlay type rules.
class ColorScheme {
public:
    static std::shared_ptr<const ColorScheme> parse(const QByteArray &json, QString *error = nullptr);
    static QByteArray defaultJson();

    // The colour of the last matching rule, or an empty string. This is the
    // cheap path: no QColor construction, no adaptation.
    QString matchColor(const QString &name, bool isDir, bool isLink,
                       qint64 modifiedSecs, qint64 nowSecs) const;

    // Total Commander colours are BGR numbers; named theme colours pass
    // through unchanged. Returns "" when the value is not a colour.
    static QString parseColor(const QJsonValue &value);
    static qint64 parseDuration(const QJsonValue &value, bool *ok = nullptr);

    QVector<ColorRule> rules;
    bool enabled = true;
    bool adapt = true;

private:
    friend class ColorResolver;
};

// Rule set plus the palette it resolves against, kept together so a listing
// sees one consistent pair even while the theme changes.
struct ColorState {
    std::shared_ptr<const ColorScheme> scheme;
    NamePalette palette;
};

// Resolves rule colours to QColors for one listing, caching the (rare)
// adaptation work so 5 000 files with the same extension adapt once.
class ColorResolver {
public:
    ColorResolver(std::shared_ptr<const ColorScheme> scheme, NamePalette palette);

    QColor colorFor(const QString &name, bool isDir, bool isLink,
                    qint64 modifiedSecs, qint64 nowSecs) const;

    static QColor resolveColor(const QString &value, const NamePalette &palette, bool adapt);
    static QColor adaptColor(const QColor &color, const QColor &foreground, const QColor &background);

private:
    QColor resolve(const QString &value) const;

    std::shared_ptr<const ColorScheme> m_scheme;
    NamePalette m_palette;
    mutable QHash<QString, QColor> m_cache;
};

// Owns the loaded config, follows the file and the theme, and hands out
// snapshots. One instance lives in the app; FolderModel uses the static
// snapshot() from its listing thread.
class Colors : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(QString configPath READ configPath CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY changed)

public:
    explicit Colors(Theme *theme, QObject *parent = nullptr);
    ~Colors() override;

    static Colors *instance();
    static std::shared_ptr<const ColorState> snapshot();

    bool enabled() const;
    void setEnabled(bool enabled);
    QString configPath() const;
    QString error() const;

    Q_INVOKABLE void reload();
    Q_INVOKABLE bool openConfig();

signals:
    void changed();

private:
    void setPaletteFromTheme();
    void updateState(std::shared_ptr<const ColorScheme> scheme);
    void watch();

    Theme *m_theme = nullptr;
    QString m_path;
    QString m_error;
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer m_reloadTimer;

    mutable QMutex m_mutex;
    std::shared_ptr<const ColorState> m_state;
};
