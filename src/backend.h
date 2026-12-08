#pragma once

#include <QAbstractListModel>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVector>

class AnimationModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        SourceRole,
        KindRole,
        BuiltInRole
    };

    explicit AnimationModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    struct Entry {
        QString name;
        QString path;
        QString kind; // "image" or "video"
        bool builtIn = false;
    };

    void setEntries(const QVector<Entry> &entries);
    const QVector<Entry> &entries() const { return m_entries; }
    int indexForPath(const QString &path) const;

private:
    QVector<Entry> m_entries;
};

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(AnimationModel *animations READ animations CONSTANT)
    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentName READ currentName NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentSource READ currentSource NOTIFY currentIndexChanged)
    Q_PROPERTY(QString currentKind READ currentKind NOTIFY currentIndexChanged)
    Q_PROPERTY(bool currentBuiltIn READ currentBuiltIn NOTIFY currentIndexChanged)
    Q_PROPERTY(bool playing READ playing WRITE setPlaying NOTIFY playingChanged)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY speedChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString libraryPath READ libraryPath CONSTANT)
    Q_PROPERTY(QString filterString READ filterString CONSTANT)

public:
    explicit Backend(QObject *parent = nullptr);

    AnimationModel *animations() { return &m_animations; }
    int currentIndex() const { return m_currentIndex; }
    QString currentName() const;
    QString currentSource() const;
    QString currentKind() const;
    bool currentBuiltIn() const;
    bool playing() const { return m_playing; }
    double speed() const { return m_speed; }
    QString status() const { return m_status; }
    int count() const;
    QString libraryPath() const { return m_libraryPath; }
    QString filterString() const;

    void setCurrentIndex(int index);
    void setPlaying(bool playing);
    void setSpeed(double speed);

    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void togglePlaying();
    Q_INVOKABLE void addAnimation(const QUrl &url);
    Q_INVOKABLE void addAnimations(const QList<QUrl> &urls);
    Q_INVOKABLE void removeCurrent();
    Q_INVOKABLE void revealLibrary();
    Q_INVOKABLE bool isSupported(const QUrl &url) const;
    Q_INVOKABLE QString displayNameForUrl(const QUrl &url) const;

signals:
    void currentIndexChanged();
    void playingChanged();
    void speedChanged();
    void statusChanged();
    void countChanged();
    void mediaError(const QString &message);

public slots:
    void reload();

private:
    void loadBundled();
    void loadUser();
    void rebuild();
    void setStatus(const QString &status);
    QString kindForPath(const QString &path) const;
    QString niceName(const QString &fileName) const;
    bool importFile(const QString &sourcePath);
    void ensureLibrary();

    AnimationModel m_animations;
    QVector<AnimationModel::Entry> m_bundled;
    QVector<AnimationModel::Entry> m_user;
    int m_currentIndex = 0;
    bool m_playing = true;
    double m_speed = 1.0;
    QString m_status;
    QString m_libraryPath;
};
