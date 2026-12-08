#include <QAbstractItemModel>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QHash>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibraryInfo>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSet>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>
#include <QUrl>

#include "backend.h"
#include "theme.h"
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
#include "filepicker.h"
#include "portalfilepicker.h"
#endif
#include "translator.h"

class AnimoTests : public QObject {
    Q_OBJECT

private:
    QTemporaryDir m_home;
    QString m_oldHome;
    QByteArray m_oldXdg;
    QByteArray m_oldRuntime;
    QByteArray m_oldLang;
    QByteArray m_oldAppData;
    QByteArray m_oldLocalAppData;

    void setHome() {
        qputenv("HOME", m_home.path().toLocal8Bit());
        qputenv("XDG_DATA_HOME", QDir(m_home.path()).filePath("data").toLocal8Bit());
        qputenv("XDG_RUNTIME_DIR", QDir(m_home.path()).filePath("runtime").toLocal8Bit());
        // QStandardPaths on Windows ignores the XDG variables.
        qputenv("APPDATA", QDir(m_home.path()).filePath("appdata").toLocal8Bit());
        qputenv("LOCALAPPDATA", QDir(m_home.path()).filePath("localappdata").toLocal8Bit());
        QDir().mkpath(qEnvironmentVariable("XDG_DATA_HOME"));
        QDir().mkpath(qEnvironmentVariable("XDG_RUNTIME_DIR"));
        QDir().mkpath(qEnvironmentVariable("APPDATA"));
        QDir().mkpath(qEnvironmentVariable("LOCALAPPDATA"));
    }

    void restoreEnv() {
        if (m_oldHome.isEmpty()) qputenv("HOME", QByteArray());
        else qputenv("HOME", m_oldHome.toLocal8Bit());
        if (m_oldXdg.isEmpty()) qunsetenv("XDG_DATA_HOME");
        else qputenv("XDG_DATA_HOME", m_oldXdg);
        if (m_oldRuntime.isEmpty()) qunsetenv("XDG_RUNTIME_DIR");
        else qputenv("XDG_RUNTIME_DIR", m_oldRuntime);
        if (m_oldLang.isEmpty()) qunsetenv("OMARCHY_LANGUAGE");
        else qputenv("OMARCHY_LANGUAGE", m_oldLang);
        if (m_oldAppData.isEmpty()) qunsetenv("APPDATA");
        else qputenv("APPDATA", m_oldAppData);
        if (m_oldLocalAppData.isEmpty()) qunsetenv("LOCALAPPDATA");
        else qputenv("LOCALAPPDATA", m_oldLocalAppData);
    }

    QString dataFile(const QString &name) const {
        return QDir(qEnvironmentVariable("XDG_DATA_HOME")).filePath("animo/animations/" + name);
    }

    QString makeImage(const QString &path, const QSize &size = QSize(32, 32)) const {
        QImage img(size, QImage::Format_ARGB32);
        img.fill(QColor(255, 120, 80, 255));
        return img.save(path) ? path : QString();
    }

    // Extract translatable source strings from QML/C++ source files.
    // Headers are excluded because they contain doc comments with example qsTr() calls.
    QSet<QString> sourceStrings() const {
        QSet<QString> strings;
        const QDir src(QStringLiteral(SRC_DIR));
        const QStringList files = src.entryList({"*.qml", "*.cpp"}, QDir::Files);
        const QRegularExpression re(QStringLiteral("\\b(?:qsTr|tr)\\(\"((?:[^\"\\\\]|\\\\.)*)\""));
        const QRegularExpression re2(QStringLiteral("\\bQCoreApplication::translate\\(\"[^\"]*\",\\s*\"((?:[^\"\\\\]|\\\\.)*)\""));
        for (const QString &name : files) {
            QFile f(src.filePath(name));
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QString text = QString::fromUtf8(f.readAll());
            for (const QRegularExpression &rx : {re, re2}) {
                auto it = rx.globalMatch(text);
                while (it.hasNext()) {
                    const auto m = it.next();
                    QString s = m.captured(1);
                    s.replace("\\\"", "\"");
                    s.replace("\\\\", "\\");
                    strings.insert(s);
                }
            }
        }
        return strings;
    }

    QJsonObject loadJson(const QString &path) const {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return {};
        return QJsonDocument::fromJson(f.readAll()).object();
    }

    void waitForWindow(QQuickWindow *window) {
        QVERIFY(window);
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCoreApplication::processEvents();
        QTest::qWait(50);
        QCoreApplication::processEvents();
    }

private slots:
    void initTestCase() {
        m_oldHome = QString::fromLocal8Bit(qgetenv("HOME"));
        m_oldXdg = qgetenv("XDG_DATA_HOME");
        m_oldRuntime = qgetenv("XDG_RUNTIME_DIR");
        m_oldLang = qgetenv("OMARCHY_LANGUAGE");
        m_oldAppData = qgetenv("APPDATA");
        m_oldLocalAppData = qgetenv("LOCALAPPDATA");
        QVERIFY(m_home.isValid());
    }

    void cleanupTestCase() {
        restoreEnv();
    }

    void init() {
        setHome();
        qunsetenv("OMARCHY_LANGUAGE");
    }

    void cleanup() {
        restoreEnv();
    }

    void backendLoadsBundledAnimations() {
        Backend backend;
        QVERIFY(backend.count() >= 3);
        QCOMPARE(backend.currentIndex(), 0);
        QVERIFY(!backend.currentName().isEmpty());
        QVERIFY(!backend.currentSource().isEmpty());
        QCOMPARE(backend.currentKind(), QStringLiteral("image"));
        QVERIFY(backend.currentBuiltIn());
    }

    void backendNavigationWraps() {
        Backend backend;
        const int n = backend.count();
        QVERIFY(n >= 2);
        backend.setCurrentIndex(0);
        backend.previous();
        QCOMPARE(backend.currentIndex(), n - 1);
        backend.next();
        QCOMPARE(backend.currentIndex(), 0);
    }

    void backendAddAndRemoveUserAnimation() {
        Backend backend;
        const int initial = backend.count();
        const QString src = QDir(m_home.path()).filePath("my test.png");
        QVERIFY(!makeImage(src).isEmpty());

        backend.addAnimation(QUrl::fromLocalFile(src));
        QCOMPARE(backend.count(), initial + 1);
        QVERIFY(backend.currentName().contains(QStringLiteral("my test")));
        QVERIFY(!backend.currentBuiltIn());
        const QString copied = backend.animations()->index(backend.currentIndex(), 0).data(AnimationModel::PathRole).toString();
        QVERIFY(QFile::exists(copied));
#if !defined(Q_OS_WIN)
        QVERIFY(copied.startsWith(qEnvironmentVariable("XDG_DATA_HOME")));
#endif

        backend.removeCurrent();
        QCOMPARE(backend.count(), initial);
        QVERIFY(!QFile::exists(copied));
    }

    void backendRejectsUnsupportedFile() {
        Backend backend;
        const int initial = backend.count();
        const QString src = QDir(m_home.path()).filePath("notes.txt");
        QFile f(src);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("hello");
        f.close();
        backend.addAnimation(QUrl::fromLocalFile(src));
        QCOMPARE(backend.count(), initial);
        QVERIFY(backend.status().contains(QStringLiteral("Unsupported")));
    }

    void backendSpeedClamps() {
        Backend backend;
        backend.setSpeed(10.0);
        QCOMPARE(backend.speed(), 3.0);
        backend.setSpeed(0.01);
        QCOMPARE(backend.speed(), 0.25);
        backend.setSpeed(1.5);
        QCOMPARE(backend.speed(), 1.5);
    }

    void backendTogglePlaying() {
        Backend backend;
        QVERIFY(backend.playing());
        backend.togglePlaying();
        QVERIFY(!backend.playing());
        backend.togglePlaying();
        QVERIFY(backend.playing());
    }

    void backendPersistsUserLibraryAcrossReload() {
        const QString src = QDir(m_home.path()).filePath("persisted.webp");
        QVERIFY(!makeImage(src).isEmpty());
        {
            Backend backend;
            backend.addAnimation(QUrl::fromLocalFile(src));
            QVERIFY(backend.count() >= 4);
        }
        {
            Backend backend;
            bool found = false;
            for (int i = 0; i < backend.animations()->rowCount(); ++i) {
                const QString name = backend.animations()->index(i, 0).data(AnimationModel::NameRole).toString();
                if (name == QStringLiteral("persisted"))
                    found = true;
            }
            QVERIFY(found);
        }
    }

    void themeReadsColorsAndLightMode() {
#if defined(Q_OS_WIN)
        QSKIP("The fake hyprctl is a shell script");
#endif
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // Theme reads colors from <current>/theme/colors.toml.
        const QString currentDir = dir.filePath("current");
        const QString themeDir = currentDir + "/theme";
        QVERIFY(QDir().mkpath(themeDir));
        QFile colors(themeDir + "/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#ff00aa\"\n");
        colors.write("background = \"#f5f5f5\"\n");
        colors.write("foreground = \"#101010\"\n");
        colors.write("cursor = \"#222222\"\n");
        colors.write("selection_foreground = \"#000000\"\n");
        colors.write("selection_background = \"#cccccc\"\n");
        colors.close();

        // Fake hyprctl that reports rounding 8.
        const QString fakeBin = dir.filePath("bin");
        QVERIFY(QDir().mkpath(fakeBin));
        const QString hyprctl = fakeBin + "/hyprctl";
        QFile script(hyprctl);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n");
        script.write("echo '{\"int\": 8}'\n");
        script.close();
        QVERIFY(script.setPermissions(QFile::permissions(hyprctl) | QFileDevice::ExeUser | QFileDevice::ReadUser | QFileDevice::WriteUser));

        Theme theme(currentDir, nullptr, hyprctl, QString());
        QTRY_COMPARE(theme.accent().name(), QStringLiteral("#ff00aa"));
        QCOMPARE(theme.background().name(), QStringLiteral("#f5f5f5"));
        QCOMPARE(theme.foreground().name(), QStringLiteral("#101010"));
        QVERIFY(theme.light());
        QTRY_COMPARE(theme.radius(), 8);
    }

    void translatorLoadsDanishCatalog() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString langFile = dir.filePath("language");
        QFile f(langFile);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("da\n");
        f.close();

        Translator t(langFile);
        QCoreApplication::installTranslator(&t);
        QCOMPARE(t.language(), QStringLiteral("da"));
        // The translator should have loaded da.json from resources.
        const QString translated = QCoreApplication::translate("Main", "Scenes");
        QCOMPARE(translated, QStringLiteral("Scener"));
        QCoreApplication::removeTranslator(&t);
    }

    void enCatalogCoversSourceStrings() {
        const QJsonObject en = loadJson(QStringLiteral(SRC_DIR "/i18n/en.json"));
        QVERIFY(!en.isEmpty());
        const QSet<QString> strings = sourceStrings();
        for (const QString &s : strings) {
            QVERIFY2(en.contains(s), qPrintable(QStringLiteral("Missing en.json key: %1").arg(s)));
        }
        // And en.json should not contain stale keys.
        for (auto it = en.begin(); it != en.end(); ++it) {
            QVERIFY2(strings.contains(it.key()), qPrintable(QStringLiteral("Stale en.json key: %1").arg(it.key())));
        }
    }

    void daCatalogMatchesEn() {
        const QJsonObject en = loadJson(QStringLiteral(SRC_DIR "/i18n/en.json"));
        const QJsonObject da = loadJson(QStringLiteral(SRC_DIR "/i18n/da.json"));
        QVERIFY(!en.isEmpty());
        QVERIFY(!da.isEmpty());

        // Every en key must exist in da.
        for (auto it = en.begin(); it != en.end(); ++it) {
            QVERIFY2(da.contains(it.key()), qPrintable(QStringLiteral("Missing da key: %1").arg(it.key())));
        }
        // No extra keys.
        for (auto it = da.begin(); it != da.end(); ++it) {
            QVERIFY2(en.contains(it.key()), qPrintable(QStringLiteral("Stale da key: %1").arg(it.key())));
        }
        // Plural forms must have "one" and "other".
        const QJsonValue plural = da.value(QStringLiteral("Added %Ln animation(s)"));
        QVERIFY(plural.isObject());
        const QJsonObject p = plural.toObject();
        QVERIFY(p.contains(QStringLiteral("one")));
        QVERIFY(p.contains(QStringLiteral("other")));
    }

    void filePickerExposesOpenAnimationsToQml() {
#if !defined(Q_OS_UNIX) || defined(Q_OS_MACOS)
        QSKIP("The portal file picker only exists on Linux");
#else
        // Regression: a plain virtual method isn't callable from QML; the
        // "Add" button did nothing until it was Q_INVOKABLE.
        PortalFilePicker picker;
        QVERIFY(picker.metaObject()->indexOfMethod("openAnimations()") >= 0);
#endif
    }

    void fullscreenHidesChromeAndCoversStage() {
        Backend backend;
        Theme theme;
        Translator translator;

        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
        QVERIFY2(!engine.rootObjects().isEmpty(), "Main.qml failed to load");

        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        waitForWindow(window);

        QCOMPARE(window->property("sceneFullscreen").toBool(), false);
        QCOMPARE(window->property("chromeVisible").toBool(), true);

        // Press F through the window's Shortcut, like the user does.
        bool pressed = false;
        for (QObject *shortcut : window->findChildren<QObject *>()) {
            if (qstrcmp(shortcut->metaObject()->className(), "QQuickShortcut") == 0
                && shortcut->property("sequence").toString() == QStringLiteral("F")
                && shortcut->property("enabled").toBool()) {
                QMetaObject::invokeMethod(shortcut, "activated");
                pressed = true;
                break;
            }
        }
        QVERIFY(pressed);
        QCOMPARE(window->property("sceneFullscreen").toBool(), true);
        QCOMPARE(window->property("chromeVisible").toBool(), false);

        // The scene fills the stage: no margins, and crop (cover) fill mode.
        auto *image = window->findChild<QQuickItem *>(QStringLiteral("sceneImage"));
        QVERIFY(image);
        QCOMPARE(image->property("fillMode").toInt(), 2); // Image.PreserveAspectCrop

        // Escape leaves fullscreen again.
        for (QObject *shortcut : window->findChildren<QObject *>()) {
            if (qstrcmp(shortcut->metaObject()->className(), "QQuickShortcut") == 0
                && shortcut->property("sequence").toString() == QStringLiteral("Escape")
                && shortcut->property("enabled").toBool()) {
                QMetaObject::invokeMethod(shortcut, "activated");
                break;
            }
        }
        QCOMPARE(window->property("sceneFullscreen").toBool(), false);
    }

    void mainWindowLoadsAndShowsScene() {
        Backend backend;
        Theme theme;
        Translator translator;

        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
        QVERIFY2(!engine.rootObjects().isEmpty(), "Main.qml failed to load");

        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QCOMPARE(window->title(), QStringLiteral("Animo"));
        waitForWindow(window);

        // The picker button / scenes label should be present and the app should have scenes.
        QVERIFY(backend.count() >= 3);
        QCOMPARE(backend.currentIndex(), 0);

        // Navigate via shortcuts by calling backend directly and ensure window survives.
        backend.next();
        QCoreApplication::processEvents();
        QCOMPARE(backend.currentIndex(), 1);
        backend.togglePlaying();
        QCoreApplication::processEvents();
        QVERIFY(!backend.playing());
    }
};

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    AnimoTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "animo_tests.moc"
