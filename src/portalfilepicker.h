// File dialogs via xdg-desktop-portal (org.freedesktop.portal.FileChooser).
// Adapted from Omacut (MIT, David Heinemeier Hansson).
#pragma once

#include "filepicker.h"

#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QPointer>

class PortalFilePicker : public FilePicker {
    Q_OBJECT

public:
    explicit PortalFilePicker(QObject *parent = nullptr);
    ~PortalFilePicker() override;

    bool available() const override;
    void openAnimations() override;

private slots:
    void handleResponse(uint response, const QVariantMap &results);

private:
    void requestOpen();
    bool connectToRequestPath(const QString &path);
    void closePendingRequest();
    void clearPending();

    QString m_pendingPath;
    QPointer<QDBusPendingCallWatcher> m_pendingWatcher;
    int m_pendingGeneration = 0;
    bool m_pending = false;
};
