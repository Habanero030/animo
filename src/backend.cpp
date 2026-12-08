#include "backend.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QMovie>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

namespace {

QStringList imageExtensions() {
    return {QStringLiteral("gif"), QStringLiteral("png"), QStringLiteral("apng"),
            QStringLiteral("webp"), QStringLiteral("bmp")};
}

QStringList videoExtensions() {
    return {QStringLiteral("mp4"), QStringLiteral("webm"), QStringLiteral("mkv"),
            QStringLiteral("mov"), QStringLiteral("m4v")};
}

bool hasExtension(const QString &path, const QStringList &exts) {
    const QString ext = QFileInfo(path).suffix().toLower();
    return exts.contains(ext);
}

} // namespace

AnimationModel::AnimationModel(QObject *parent) : QAbstractListModel(parent) {}

int AnimationModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid())
        return 0;
    return m_entries.size();
}

QVariant AnimationModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case NameRole:
        return entry.name;
    case PathRole:
        return entry.path;
    case SourceRole:
        if (entry.path.startsWith(QStringLiteral(":/")))
            return QStringLiteral("qrc") + entry.path;
        return QUrl::fromLocalFile(entry.path).toString();
    case KindRole:
        return entry.kind;
    case BuiltInRole:
        return entry.builtIn;
    default:
        return {};
    }
}

QHash<int, QByteArray> AnimationModel::roleNames() const {
    return {
        {NameRole, "name"},
        {PathRole, "path"},
        {SourceRole, "source"},
        {KindRole, "kind"},
        {BuiltInRole, "builtIn"},
    };
}

void AnimationModel::setEntries(const QVector<Entry> &entries) {
    beginResetModel();
    m_entries = entries;
    endResetModel();
}

int AnimationModel::indexForPath(const QString &path) const {
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).path == path)
            return i;
    }
    return -1;
}

Backend::Backend(QObject *parent) : QObject(parent) {
    const QString dataHome = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    m_libraryPath = QDir(dataHome).filePath(QStringLiteral("animo/animations"));
    ensureLibrary();
    reload();
}

QString Backend::currentName() const {
    if (m_currentIndex < 0 || m_currentIndex >= m_animations.entries().size())
        return {};
    return m_animations.entries().at(m_currentIndex).name;
}

QString Backend::currentSource() const {
    if (m_currentIndex < 0 || m_currentIndex >= m_animations.entries().size())
        return {};
    const auto &entry = m_animations.entries().at(m_currentIndex);
    if (entry.path.startsWith(QStringLiteral(":/")))
        return QStringLiteral("qrc") + entry.path;
    return QUrl::fromLocalFile(entry.path).toString();
}

QString Backend::currentKind() const {
    if (m_currentIndex < 0 || m_currentIndex >= m_animations.entries().size())
        return QStringLiteral("image");
    return m_animations.entries().at(m_currentIndex).kind;
}

bool Backend::currentBuiltIn() const {
    if (m_currentIndex < 0 || m_currentIndex >= m_animations.entries().size())
        return false;
    return m_animations.entries().at(m_currentIndex).builtIn;
}

int Backend::count() const {
    return m_animations.rowCount();
}

QString Backend::filterString() const {
    return tr("Animations (*.gif *.png *.apng *.webp *.bmp *.mp4 *.webm *.mkv *.mov *.m4v)");
}

void Backend::setCurrentIndex(int index) {
    if (m_animations.entries().isEmpty()) {
        if (m_currentIndex != -1) {
            m_currentIndex = -1;
            emit currentIndexChanged();
        }
        return;
    }
    const int bounded = qBound(0, index, m_animations.entries().size() - 1);
    if (bounded == m_currentIndex)
        return;
    m_currentIndex = bounded;
    emit currentIndexChanged();
}

void Backend::setPlaying(bool playing) {
    if (m_playing == playing)
        return;
    m_playing = playing;
    emit playingChanged();
}

void Backend::setSpeed(double speed) {
    const double bounded = qBound(0.25, speed, 3.0);
    if (qFuzzyCompare(m_speed + 1.0, bounded + 1.0))
        return;
    m_speed = bounded;
    emit speedChanged();
}

void Backend::next() {
    if (m_animations.entries().isEmpty())
        return;
    const int nextIndex = (m_currentIndex + 1) % m_animations.entries().size();
    setCurrentIndex(nextIndex);
}

void Backend::previous() {
    if (m_animations.entries().isEmpty())
        return;
    const int prevIndex = (m_currentIndex - 1 + m_animations.entries().size()) % m_animations.entries().size();
    setCurrentIndex(prevIndex);
}

void Backend::togglePlaying() {
    setPlaying(!m_playing);
}

void Backend::addAnimation(const QUrl &url) {
    addAnimations({url});
}

void Backend::addAnimations(const QList<QUrl> &urls) {
    QString lastAdded;
    int imported = 0;
    for (const QUrl &url : urls) {
        const QString local = url.isLocalFile() ? url.toLocalFile() : url.toString(QUrl::PreferLocalFile);
        if (local.isEmpty())
            continue;
        if (!isSupported(url)) {
            setStatus(tr("Unsupported file: %1").arg(QFileInfo(local).fileName()));
            continue;
        }
        if (importFile(local)) {
            imported++;
            lastAdded = QFileInfo(local).fileName();
        }
    }
    if (imported > 0) {
        const QString selectedName = niceName(lastAdded);
        reload();
        // Select the most recently imported item by matching name/path best-effort.
        int found = -1;
        for (int i = 0; i < m_animations.entries().size(); ++i) {
            if (m_animations.entries().at(i).name == selectedName) {
                found = i;
            }
        }
        if (found >= 0)
            setCurrentIndex(found);
        if (imported == 1)
            setStatus(tr("Added %1").arg(selectedName));
        else
            setStatus(tr("Added %Ln animation(s)", "", imported));
    }
}

void Backend::removeCurrent() {
    if (m_currentIndex < 0 || m_currentIndex >= m_animations.entries().size()) {
        setStatus(tr("Nothing to remove"));
        return;
    }
    const auto entry = m_animations.entries().at(m_currentIndex);
    if (entry.builtIn) {
        setStatus(tr("Built-in scenes can't be removed"));
        return;
    }
    QFile file(entry.path);
    if (!file.exists()) {
        setStatus(tr("File not found"));
        reload();
        return;
    }
    if (!file.remove()) {
        setStatus(tr("Couldn't remove %1").arg(entry.name));
        return;
    }
    const QString removedName = entry.name;
    const int oldIndex = m_currentIndex;
    reload();
    if (!m_animations.entries().isEmpty())
        setCurrentIndex(qMin(oldIndex, m_animations.entries().size() - 1));
    setStatus(tr("Removed %1").arg(removedName));
}

void Backend::revealLibrary() {
    ensureLibrary();
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_libraryPath));
}

bool Backend::isSupported(const QUrl &url) const {
    const QString local = url.isLocalFile() ? url.toLocalFile() : url.toString(QUrl::PreferLocalFile);
    if (local.isEmpty())
        return false;
    return hasExtension(local, imageExtensions()) || hasExtension(local, videoExtensions());
}

QString Backend::displayNameForUrl(const QUrl &url) const {
    const QString local = url.isLocalFile() ? url.toLocalFile() : url.toString(QUrl::PreferLocalFile);
    return niceName(QFileInfo(local).fileName());
}

void Backend::reload() {
    const QString previousPath = (m_currentIndex >= 0 && m_currentIndex < m_animations.entries().size())
                                     ? m_animations.entries().at(m_currentIndex).path
                                     : QString();
    loadBundled();
    loadUser();
    rebuild();
    int restored = m_animations.indexForPath(previousPath);
    if (restored < 0)
        restored = m_animations.entries().isEmpty() ? -1 : 0;
    m_currentIndex = -1; // force emit
    setCurrentIndex(restored);
    emit countChanged();
    if (m_animations.entries().isEmpty())
        setStatus(tr("No animations yet. Press A to add one."));
}

void Backend::loadBundled() {
    m_bundled.clear();
    QDir dir(QStringLiteral(":/animations"));
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name);
    for (const QFileInfo &info : files) {
        const QString path = QStringLiteral(":/animations/") + info.fileName();
        AnimationModel::Entry entry;
        entry.name = niceName(info.fileName());
        entry.path = path;
        entry.kind = kindForPath(path);
        entry.builtIn = true;
        m_bundled.push_back(entry);
    }
}

void Backend::loadUser() {
    m_user.clear();
    ensureLibrary();
    QDir dir(m_libraryPath);
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &info : files) {
        if (!isSupported(QUrl::fromLocalFile(info.absoluteFilePath())))
            continue;
        AnimationModel::Entry entry;
        entry.name = niceName(info.fileName());
        entry.path = info.absoluteFilePath();
        entry.kind = kindForPath(info.absoluteFilePath());
        entry.builtIn = false;
        m_user.push_back(entry);
    }
}

void Backend::rebuild() {
    QVector<AnimationModel::Entry> all;
    all.reserve(m_bundled.size() + m_user.size());
    for (const auto &entry : m_bundled)
        all.push_back(entry);
    for (const auto &entry : m_user)
        all.push_back(entry);
    m_animations.setEntries(all);
}

void Backend::setStatus(const QString &status) {
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged();
}

QString Backend::kindForPath(const QString &path) const {
    if (hasExtension(path, videoExtensions()))
        return QStringLiteral("video");
    return QStringLiteral("image");
}

QString Backend::niceName(const QString &fileName) const {
    QString base = QFileInfo(fileName).completeBaseName();
    base.replace(QLatin1Char('_'), QLatin1Char(' '));
    base.replace(QLatin1Char('-'), QLatin1Char(' '));
    base = base.simplified();
    if (base.isEmpty())
        return tr("Untitled");
    return base;
}

bool Backend::importFile(const QString &sourcePath) {
    ensureLibrary();
    const QFileInfo sourceInfo(sourcePath);
    const QString baseName = sourceInfo.completeBaseName();
    const QString suffix = sourceInfo.suffix().toLower();
    QString candidate = QDir(m_libraryPath).filePath(sourceInfo.fileName());
    int counter = 2;
    while (QFileInfo::exists(candidate)) {
        // If it's the exact same path, treat as success.
        if (QFileInfo(candidate).absoluteFilePath() == sourceInfo.absoluteFilePath())
            return true;
        candidate = QDir(m_libraryPath).filePath(QStringLiteral("%1-%2.%3").arg(baseName).arg(counter).arg(suffix));
        counter++;
    }

    if (QFile::copy(sourcePath, candidate))
        return true;

    // Fallback for cases where copy fails across odd setups: manual read/write.
    QFile in(sourcePath);
    QFile out(candidate);
    if (!in.open(QIODevice::ReadOnly) || !out.open(QIODevice::WriteOnly)) {
        setStatus(tr("Couldn't add %1").arg(sourceInfo.fileName()));
        return false;
    }
    while (!in.atEnd()) {
        const QByteArray chunk = in.read(65536);
        if (chunk.isEmpty())
            break;
        if (out.write(chunk) != chunk.size()) {
            out.close();
            out.remove();
            setStatus(tr("Couldn't add %1").arg(sourceInfo.fileName()));
            return false;
        }
    }
    return true;
}

void Backend::ensureLibrary() {
    QDir dir;
    if (!dir.mkpath(m_libraryPath))
        return;
}
