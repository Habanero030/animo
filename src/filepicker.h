#pragma once

#include <QList>
#include <QObject>
#include <QUrl>

class FilePicker : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit FilePicker(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~FilePicker() = default;

    virtual bool available() const { return false; }
    Q_INVOKABLE virtual void openAnimations() = 0;

signals:
    void filesSelected(const QList<QUrl> &urls);
    void failed(const QString &message);
};
