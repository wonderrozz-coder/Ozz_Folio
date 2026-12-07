#include "colors.h"
#include "theme.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QtMath>
#include <algorithm>
#include <atomic>
#include <cmath>

namespace {

const char *const kHelp =
    "match: space-separated glob masks, case does not matter. "
    "kind: any, file, dir or link. newerThan/olderThan: 30s, 5m, 2h, 1d. "
    "color: #rrggbb, a Total Commander BGR number, accent, urgent, muted or foreground. "
    "Later rules win.";

QString pad2(int value) {
    return QStringLiteral("%1").arg(value, 2, 16, QLatin1Char('0'));
}

QString tcColor(double value) {
    const qint64 n = qBound<qint64>(0, qint64(std::floor(value)), qint64(0xffffff));
    return QLatin1Char('#') + pad2(int(n & 255)) + pad2(int((n >> 8) & 255))
        + pad2(int((n >> 16) & 255));
}

QString extensions(const QStringList &values) {
    QStringList masks;
    masks.reserve(values.size());
    for (const QString &value : values)
        masks.append(QStringLiteral("*.") + value);
    return masks.join(QLatin1Char(' '));
}

QJsonArray defaultRules() {
    QJsonArray rules;
    const auto add = [&rules](const QString &label, const QString &match,
                              const QString &color, const QString &kind = QString(),
                              const QJsonValue &newer = QJsonValue::Undefined) {
        QJsonObject rule;
        rule.insert(QStringLiteral("label"), label);
        if (!kind.isEmpty())
            rule.insert(QStringLiteral("kind"), kind);
        rule.insert(QStringLiteral("match"), match);
        rule.insert(QStringLiteral("color"), color);
        if (!newer.isUndefined())
            rule.insert(QStringLiteral("newerThan"), newer);
        rules.append(rule);
    };

    add(QStringLiteral("Folders"), QStringLiteral("*"), QStringLiteral("accent"),
        QStringLiteral("dir"));
    add(QStringLiteral("Archives"),
        extensions({"zip", "rar", "arj", "cab", "h3m", "tut", "iso", "7z", "tar", "gz", "tgz",
                    "bz2", "tbz2", "xz", "txz", "zst", "zstd", "lz", "lzma", "lzo", "cpio",
                    "rpm", "deb", "apk", "jar", "war", "ear", "mpq", "pak", "pkg"}),
        QStringLiteral("#a8a8a8"));
    add(QStringLiteral("Source code"),
        extensions({"c", "h", "cc", "cpp", "cxx", "hpp", "hxx", "cs", "java", "kt", "kts", "py",
                    "pyw", "js", "mjs", "cjs", "ts", "tsx", "jsx", "go", "rs", "rb", "php", "pl",
                    "pm", "lua", "sh", "bash", "zsh", "fish", "ps1", "psm1", "sql", "json",
                    "jsonc", "yaml", "yml", "toml", "xml", "css", "scss", "sass", "less", "qml",
                    "vue", "svelte", "astro", "dart", "r", "mm", "swift", "vim", "el", "lisp",
                    "clj", "cljs", "hs", "erl", "ex", "exs", "scala", "groovy", "gradle", "mk",
                    "cmake", "nix"}),
        QStringLiteral("#7fd4c1"));
    add(QStringLiteral("Documents"),
        extensions({"rtf", "sxw", "htm", "html", "ini", "doc", "docx", "txt", "inf", "wri",
                    "cfg", "log", "md", "markdown", "pdf", "odt", "ods", "odp", "epub", "mobi",
                    "azw3", "djvu", "chm", "tex", "csv", "tsv", "xls", "xlsx", "xlsm", "ppt",
                    "pptx", "pps", "ppsx", "pages", "numbers", "key"}),
        QStringLiteral("#b5affa"));
    add(QStringLiteral("Fonts"), extensions({"ttf", "otf", "woff", "woff2", "eot", "pfb", "pfm"}),
        QStringLiteral("#e6c07b"));
    add(QStringLiteral("Images"),
        extensions({"jpg", "jpeg", "jpe", "jfif", "bmp", "gif", "png", "tif", "tiff", "webp",
                    "avif", "heic", "heif", "jxl", "ico", "cur", "raw", "cr2", "cr3", "nef",
                    "arw", "dng", "orf", "rw2", "raf", "srw", "pef", "psd", "xcf", "exr", "hdr"}),
        QStringLiteral("#f76cdb"));
    add(QStringLiteral("Design and CAD"),
        extensions({"cdr", "eps", "cmx", "ai", "svg", "afdesign", "afphoto", "afpub", "sketch",
                    "fig", "indd", "idml", "qxd", "qxp", "dwg", "dxf", "dgn"}),
        QStringLiteral("#ffff91"));
    add(QStringLiteral("3D models"),
        extensions({"max", "obj", "3ds", "blend", "fbx", "stl", "dae", "gltf", "glb", "usd",
                    "usdz", "abc", "step", "stp", "iges", "igs", "3dm", "c4d", "ma", "mb", "skp",
                    "lwo", "lws", "x3d", "ply", "wrl", "ztl", "zpr"}),
        QStringLiteral("#ff8080"));
    add(QStringLiteral("Audio"),
        extensions({"mp3", "wav", "wma", "wv", "flac", "aac", "m4a", "ogg", "oga", "opus", "ape",
                    "alac", "aiff", "aif", "mid", "midi", "mod", "xm", "it", "s3m"}),
        QStringLiteral("#6fff6f"));
    add(QStringLiteral("Video"),
        extensions({"avi", "mpg", "mpeg", "mp4", "m4v", "mkv", "mov", "wmv", "asf", "divx",
                    "3gp", "3g2", "ogv", "webm", "flv", "f4v", "mts", "m2ts", "vob", "ts",
                    "bik"}),
        QStringLiteral("#6fd7ff"));
    add(QStringLiteral("Programs"),
        extensions({"exe", "lnk", "com", "bat", "cmd", "msi", "appimage", "run", "bin",
                    "desktop"}),
        QStringLiteral("#ffff00"));
    add(QStringLiteral("Backups and working files"),
        QStringLiteral("*.bak *.old *.orig *.backup *.tmp *.temp *.swp *.swo *.part "
                       "*.crdownload *.download *.files *_files *.fil Backup_of_*.cdr *~"),
        QStringLiteral("#4b9696"));
    add(QStringLiteral("Marked with a plus"), QStringLiteral("+*"), QStringLiteral("#fdf59f"));
    add(QStringLiteral("Changed in the last 24 hours"), QStringLiteral("*"), QStringLiteral("#5f7590"),
        QString(), QStringLiteral("1d"));
    add(QStringLiteral("Changed in the last 20 minutes"), QStringLiteral("*"), QStringLiteral("#2f7bd0"),
        QString(), QStringLiteral("20m"));
    add(QStringLiteral("Changed in the last 5 minutes"), QStringLiteral("*"), QStringLiteral("#36a3ff"),
        QString(), QStringLiteral("5m"));
    return rules;
}

QString globSource(const QString &mask) {
    QString out;
    out.reserve(mask.size() * 2);
    for (int i = 0; i < mask.size(); ++i) {
        const QChar ch = mask.at(i);
        if (ch == u'*') {
            out += QStringLiteral(".*");
        } else if (ch == u'?') {
            out += QLatin1Char('.');
        } else if (ch == u'[') {
            const int close = mask.indexOf(u']', i + 2);
            if (close < 0) {
                out += QStringLiteral("\\[");
                continue;
            }
            QString body = mask.mid(i + 1, close - i - 1);
            if (body.startsWith(u'!'))
                body = QLatin1Char('^') + body.mid(1);
            else if (body.startsWith(u'^'))
                body = QStringLiteral("\\^") + body.mid(1);
            body.replace(QStringLiteral("\\"), QStringLiteral("\\\\"));
            out += QLatin1Char('[') + body + QLatin1Char(']');
            i = close;
        } else if (QStringLiteral("\\^$.|+(){}").contains(ch)) {
            out += QLatin1Char('\\');
            out += ch;
        } else {
            out += ch;
        }
    }
    return out;
}

bool isSimpleSuffix(const QString &mask, QString *suffix) {
    // ^\*\.[^*?\[\]\\]+$ from the reference implementation, without a regex.
    if (!mask.startsWith(QStringLiteral("*.")) || mask.size() < 3)
        return false;
    for (int i = 2; i < mask.size(); ++i) {
        const QChar ch = mask.at(i);
        if (ch == u'*' || ch == u'?' || ch == u'[' || ch == u']' || ch == u'\\')
            return false;
    }
    *suffix = mask.mid(1).toLower();
    return true;
}

ColorRule::Kind parseKind(const QJsonValue &value) {
    const QString kind = value.toString(QStringLiteral("any")).trimmed().toLower();
    if (kind == QLatin1String("file"))
        return ColorRule::Kind::File;
    if (kind == QLatin1String("dir"))
        return ColorRule::Kind::Dir;
    if (kind == QLatin1String("link"))
        return ColorRule::Kind::Link;
    return ColorRule::Kind::Any;
}

std::optional<ColorRule> compileRule(const QJsonValue &value) {
    if (!value.isObject())
        return std::nullopt;
    const QJsonObject object = value.toObject();

    ColorRule rule;
    rule.color = ColorScheme::parseColor(object.value(QStringLiteral("color")));
    if (rule.color.isEmpty())
        return std::nullopt;

    const QString match = object.value(QStringLiteral("match")).toString(QStringLiteral("*")).trimmed();
    rule.masks = match.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (rule.masks.isEmpty())
        rule.masks.append(QStringLiteral("*"));

    const auto duration = [&object](const QString &key, std::optional<qint64> *out) {
        const QJsonValue value = object.value(key);
        if (value.isUndefined() || value.isNull())
            return true;
        if (value.isString() && value.toString().trimmed().isEmpty())
            return true;
        bool ok = false;
        const qint64 seconds = ColorScheme::parseDuration(value, &ok);
        if (!ok)
            return false;
        *out = seconds;
        return true;
    };
    if (!duration(QStringLiteral("newerThan"), &rule.newerThan))
        return std::nullopt;
    if (!duration(QStringLiteral("olderThan"), &rule.olderThan))
        return std::nullopt;

    QStringList regexParts;
    for (const QString &mask : std::as_const(rule.masks)) {
        if (mask == QLatin1String("*")) {
            rule.wildcard = true;
            continue;
        }
        QString suffix;
        if (isSimpleSuffix(mask, &suffix)) {
            rule.suffixes.insert(suffix);
            continue;
        }
        regexParts.append(globSource(mask));
    }
    if (!rule.wildcard && !regexParts.isEmpty()) {
        rule.regex.setPattern(QStringLiteral("^(?:") + regexParts.join(QLatin1Char('|'))
                              + QStringLiteral(")$"));
        rule.regex.setPatternOptions(QRegularExpression::CaseInsensitiveOption);
        if (!rule.regex.isValid())
            return std::nullopt;
    }

    rule.label = object.value(QStringLiteral("label")).toString();
    rule.kind = parseKind(object.value(QStringLiteral("kind")));
    return rule;
}

QColor parseHexColor(const QString &text) {
    if (!text.startsWith(QLatin1Char('#')))
        return {};
    if (text.size() == 4) {
        const int r = QString(text.at(1)).toInt(nullptr, 16);
        const int g = QString(text.at(2)).toInt(nullptr, 16);
        const int b = QString(text.at(3)).toInt(nullptr, 16);
        return QColor(r * 17, g * 17, b * 17);
    }
    if (text.size() == 7) {
        return QColor(text.mid(1, 2).toInt(nullptr, 16), text.mid(3, 2).toInt(nullptr, 16),
                      text.mid(5, 2).toInt(nullptr, 16));
    }
    if (text.size() == 9) {
        return QColor(text.mid(1, 2).toInt(nullptr, 16), text.mid(3, 2).toInt(nullptr, 16),
                      text.mid(5, 2).toInt(nullptr, 16), text.mid(7, 2).toInt(nullptr, 16));
    }
    return {};
}

double linearChannel(double value) {
    value /= 255.0;
    return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
}

double luminance(const QColor &color) {
    return 0.2126 * linearChannel(color.red()) + 0.7152 * linearChannel(color.green())
        + 0.0722 * linearChannel(color.blue());
}

double contrast(const QColor &a, const QColor &b) {
    const double first = luminance(a);
    const double second = luminance(b);
    return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}

QColor blend(const QColor &color, const QColor &toward, double amount) {
    return QColor(qRound(color.red() + (toward.red() - color.red()) * amount),
                  qRound(color.green() + (toward.green() - color.green()) * amount),
                  qRound(color.blue() + (toward.blue() - color.blue()) * amount),
                  color.alpha());
}

bool matchesMasks(const ColorRule &rule, const QString &name) {
    if (rule.wildcard)
        return true;

    if (!rule.suffixes.isEmpty()) {
        const QString lower = name.toLower();
        for (int dot = lower.indexOf(QLatin1Char('.')); dot >= 0;
             dot = lower.indexOf(QLatin1Char('.'), dot + 1)) {
            if (rule.suffixes.contains(lower.mid(dot)))
                return true;
        }
    }
    return rule.regex.isValid() && !rule.regex.pattern().isEmpty()
        && rule.regex.match(name).hasMatch();
}

bool matchesKind(ColorRule::Kind kind, bool isDir, bool isLink) {
    switch (kind) {
    case ColorRule::Kind::Dir:
        return isDir;
    case ColorRule::Kind::File:
        return !isDir;
    case ColorRule::Kind::Link:
        return isLink;
    case ColorRule::Kind::Any:
        return true;
    }
    return true;
}

bool matchesAge(const ColorRule &rule, qint64 modifiedSecs, qint64 nowSecs) {
    if (!rule.newerThan && !rule.olderThan)
        return true;
    if (modifiedSecs <= 0)
        return false;
    const qint64 age = nowSecs - modifiedSecs;
    if (rule.newerThan && age > *rule.newerThan)
        return false;
    if (rule.olderThan && age < *rule.olderThan)
        return false;
    return true;
}

} // namespace

std::shared_ptr<const ColorScheme> ColorScheme::parse(const QByteArray &json, QString *error) {
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return std::shared_ptr<const ColorScheme>();
    };

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return fail(QStringLiteral("colors.json is not valid JSON: ") + parseError.errorString());

    if (!document.isObject())
        return fail(QStringLiteral("colors.json must contain a JSON object"));
    const QJsonObject object = document.object();
    if (!object.value(QStringLiteral("rules")).isArray())
        return fail(QStringLiteral("colors.json needs a \"rules\" array"));

    auto scheme = std::make_shared<ColorScheme>();
    scheme->enabled = object.value(QStringLiteral("enabled")).toBool(true);
    scheme->adapt = object.value(QStringLiteral("adapt")).toBool(true);

    const QJsonArray rawRules = object.value(QStringLiteral("rules")).toArray();
    int usable = 0;
    for (const QJsonValue &value : rawRules) {
        std::optional<ColorRule> rule = compileRule(value);
        if (!rule)
            continue;
        ++usable;
        scheme->rules.append(std::move(*rule));
    }
    if (!rawRules.isEmpty() && usable == 0)
        return fail(QStringLiteral("colors.json has rules, but none of them are usable"));

    if (error)
        error->clear();
    return scheme;
}

QByteArray ColorScheme::defaultJson() {
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("enabled"), true);
    root.insert(QStringLiteral("adapt"), true);
    root.insert(QStringLiteral("help"), QString::fromUtf8(kHelp));
    root.insert(QStringLiteral("rules"), defaultRules());
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

QString ColorScheme::parseColor(const QJsonValue &value) {
    if (value.isDouble())
        return tcColor(value.toDouble());

    const QString text = value.toString().trimmed();
    if (text.isEmpty())
        return {};
    const QString lower = text.toLower();
    if (lower == QLatin1String("accent") || lower == QLatin1String("urgent")
        || lower == QLatin1String("muted") || lower == QLatin1String("foreground"))
        return lower;

    static const QRegularExpression rgb3(QStringLiteral("^#[0-9a-f]{3}$"));
    static const QRegularExpression rgb6(QStringLiteral("^#[0-9a-f]{6}$"));
    static const QRegularExpression rgb8(QStringLiteral("^#[0-9a-f]{8}$"));
    static const QRegularExpression digits(QStringLiteral("^\\d+$"));
    if (rgb3.match(lower).hasMatch()) {
        return QLatin1Char('#') + QString(lower.at(1)) + lower.at(1) + lower.at(2) + lower.at(2)
            + lower.at(3) + lower.at(3);
    }
    if (rgb6.match(lower).hasMatch() || rgb8.match(lower).hasMatch())
        return lower;
    if (digits.match(lower).hasMatch()) {
        bool ok = false;
        const double number = lower.toDouble(&ok);
        if (ok)
            return tcColor(number);
    }
    return {};
}

qint64 ColorScheme::parseDuration(const QJsonValue &value, bool *ok) {
    if (ok)
        *ok = true;
    if (value.isDouble())
        return qRound64(std::max(0.0, value.toDouble()) * 60.0);

    const QString text = value.toString().trimmed().toLower();
    static const QRegularExpression pattern(
        QStringLiteral("(\\d+(?:\\.\\d+)?)\\s*(s|m|h|d|w)?"));
    qint64 total = 0;
    bool found = false;
    for (QRegularExpressionMatchIterator it = pattern.globalMatch(text); it.hasNext();) {
        const QRegularExpressionMatch match = it.next();
        found = true;
        const double amount = match.captured(1).toDouble();
        const QString unit = match.captured(2);
        if (unit == QLatin1String("s"))
            total += qRound64(amount);
        else if (unit == QLatin1String("h"))
            total += qRound64(amount * 3600.0);
        else if (unit == QLatin1String("d"))
            total += qRound64(amount * 86400.0);
        else if (unit == QLatin1String("w"))
            total += qRound64(amount * 604800.0);
        else
            total += qRound64(amount * 60.0);
    }
    if (!found) {
        if (ok)
            *ok = false;
        return 0;
    }
    return total;
}

QString ColorScheme::matchColor(const QString &name, bool isDir, bool isLink,
                                qint64 modifiedSecs, qint64 nowSecs) const {
    if (!enabled)
        return {};
    QString color;
    for (const ColorRule &rule : rules) {
        if (!matchesKind(rule.kind, isDir, isLink))
            continue;
        if (!matchesMasks(rule, name))
            continue;
        if (!matchesAge(rule, modifiedSecs, nowSecs))
            continue;
        color = rule.color;
    }
    return color;
}

ColorResolver::ColorResolver(std::shared_ptr<const ColorScheme> scheme, NamePalette palette)
    : m_scheme(std::move(scheme)), m_palette(std::move(palette)) {}

QColor ColorResolver::resolve(const QString &value) const {
    const auto cached = m_cache.constFind(value);
    if (cached != m_cache.constEnd())
        return *cached;
    const QColor color = resolveColor(value, m_palette, m_scheme && m_scheme->adapt);
    m_cache.insert(value, color);
    return color;
}

QColor ColorResolver::resolveColor(const QString &value, const NamePalette &palette, bool adapt) {
    if (value == QLatin1String("accent"))
        return palette.accent;
    if (value == QLatin1String("urgent"))
        return palette.urgent;
    if (value == QLatin1String("muted"))
        return palette.muted;
    if (value == QLatin1String("foreground"))
        return palette.foreground;

    QColor color = parseHexColor(value);
    if (!color.isValid() || !adapt)
        return color;
    return adaptColor(color, palette.foreground, palette.background);
}

QColor ColorResolver::adaptColor(const QColor &color, const QColor &foreground,
                                 const QColor &background) {
    if (!color.isValid() || !foreground.isValid() || !background.isValid())
        return color;
    if (contrast(color, background) >= 3.2)
        return color;
    // Follow the theme by blending toward its text colour until the name is
    // readable, keeping as much of the rule's hue as possible.
    for (int step = 1; step <= 10; ++step) {
        const QColor candidate = blend(color, foreground, step / 10.0);
        if (contrast(candidate, background) >= 3.2)
            return candidate;
    }
    return foreground;
}

QColor ColorResolver::colorFor(const QString &name, bool isDir, bool isLink,
                               qint64 modifiedSecs, qint64 nowSecs) const {
    if (!m_scheme)
        return {};
    const QString value = m_scheme->matchColor(name, isDir, isLink, modifiedSecs, nowSecs);
    if (value.isEmpty())
        return {};
    return resolve(value);
}

static std::atomic<Colors *> g_instance{nullptr};

Colors::Colors(Theme *theme, QObject *parent) : QObject(parent), m_theme(theme) {
    g_instance.store(this, std::memory_order_release);

    // AppConfigLocation includes both organisation and application, and both
    // are "folio"; build the path from GenericConfigLocation so the file is
    // ~/.config/folio/colors.json next to folio.conf.
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                        + QStringLiteral("/folio");
    m_path = dir + QStringLiteral("/colors.json");

    QDir().mkpath(dir);
    if (!QFileInfo::exists(m_path)) {
        QSaveFile file(m_path);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(ColorScheme::defaultJson());
            file.commit();
        }
    }

    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(120);
    connect(&m_reloadTimer, &QTimer::timeout, this, &Colors::reload);
    connect(this, &Colors::changed, &Colors::watch);

    reload();
    watch();

    if (m_theme) {
        setPaletteFromTheme();
        connect(m_theme, &Theme::changed, this, [this] {
            setPaletteFromTheme();
            emit changed();
        });
    }
}

Colors::~Colors() {
    Colors *expected = this;
    g_instance.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel);
}

Colors *Colors::instance() {
    return g_instance.load(std::memory_order_acquire);
}

std::shared_ptr<const ColorState> Colors::snapshot() {
    Colors *colors = instance();
    if (!colors)
        return {};
    QMutexLocker locker(&colors->m_mutex);
    return colors->m_state;
}

bool Colors::enabled() const {
    QMutexLocker locker(&m_mutex);
    return m_state && m_state->scheme && m_state->scheme->enabled;
}

void Colors::setEnabled(bool enabled) {
    std::shared_ptr<const ColorScheme> scheme;
    {
        QMutexLocker locker(&m_mutex);
        if (m_state && m_state->scheme)
            scheme = m_state->scheme;
    }
    if (!scheme || scheme->enabled == enabled)
        return;

    // Rewrite only the top-level switch, so the rules and the user's
    // formatting survive. A file that won't parse is left alone.
    QJsonObject root;
    QFile file(m_path);
    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly)) {
            m_error = QStringLiteral("Cannot read %1").arg(m_path);
            emit changed();
            return;
        }
        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) {
            m_error = QStringLiteral("%1: %2").arg(m_path, error.errorString());
            emit changed();
            return;
        }
        root = document.object();
    } else {
        root = QJsonDocument::fromJson(ColorScheme::defaultJson()).object();
    }
    root.insert(QStringLiteral("enabled"), enabled);

    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile out(m_path);
    if (!out.open(QIODevice::WriteOnly)
        || out.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0
        || !out.commit()) {
        m_error = QStringLiteral("Cannot write %1").arg(m_path);
        emit changed();
        return;
    }

    // The write also wakes the watcher; switch now rather than a moment later.
    auto copy = std::make_shared<ColorScheme>(*scheme);
    copy->enabled = enabled;
    m_error.clear();
    updateState(std::move(copy));
    emit changed();
}

QString Colors::configPath() const {
    return m_path;
}

QString Colors::error() const {
    return m_error;
}

void Colors::setPaletteFromTheme() {
    NamePalette palette;
    if (m_theme) {
        palette.foreground = m_theme->foreground();
        palette.background = m_theme->background();
        palette.accent = m_theme->accent();
        palette.urgent = m_theme->red();
        palette.muted = m_theme->secondaryForeground();
    }
    std::shared_ptr<const ColorScheme> scheme;
    {
        QMutexLocker locker(&m_mutex);
        if (m_state)
            scheme = m_state->scheme;
    }
    auto state = std::make_shared<ColorState>();
    state->scheme = std::move(scheme);
    state->palette = palette;
    {
        QMutexLocker locker(&m_mutex);
        m_state = std::move(state);
    }
}

void Colors::updateState(std::shared_ptr<const ColorScheme> scheme) {
    NamePalette palette;
    if (m_theme) {
        palette.foreground = m_theme->foreground();
        palette.background = m_theme->background();
        palette.accent = m_theme->accent();
        palette.urgent = m_theme->red();
        palette.muted = m_theme->secondaryForeground();
    }
    auto state = std::make_shared<ColorState>();
    state->scheme = std::move(scheme);
    state->palette = palette;
    {
        QMutexLocker locker(&m_mutex);
        m_state = std::move(state);
    }
}

void Colors::reload() {
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) {
        m_error = QStringLiteral("Cannot read %1").arg(m_path);
        emit changed();
        return;
    }
    QString error;
    std::shared_ptr<const ColorScheme> scheme
        = ColorScheme::parse(file.readAll(), &error);
    if (!scheme) {
        m_error = error;
        emit changed();
        return;
    }
    m_error.clear();
    updateState(std::move(scheme));
    emit changed();
}

void Colors::watch() {
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this] {
            // Editors replace the file; re-add it once the replacement is in
            // place, and wait for a burst of writes to settle.
            if (QFileInfo::exists(m_path) && !m_watcher->files().contains(m_path))
                m_watcher->addPath(m_path);
            m_reloadTimer.start();
        });
        connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] {
            if (QFileInfo::exists(m_path) && !m_watcher->files().contains(m_path))
                m_watcher->addPath(m_path);
            m_reloadTimer.start();
        });
    }
    const QString dir = QFileInfo(m_path).absolutePath();
    if (QFileInfo::exists(dir) && !m_watcher->directories().contains(dir))
        m_watcher->addPath(dir);
    if (QFileInfo::exists(m_path) && !m_watcher->files().contains(m_path))
        m_watcher->addPath(m_path);
}

bool Colors::openConfig() {
    if (!QFileInfo::exists(m_path)) {
        QDir().mkpath(QFileInfo(m_path).absolutePath());
        QSaveFile file(m_path);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(ColorScheme::defaultJson());
            file.commit();
        }
        reload();
        watch();
    }
    return QDesktopServices::openUrl(QUrl::fromLocalFile(m_path));
}
