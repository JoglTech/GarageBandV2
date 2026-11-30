#include "Permissions.h"

#include <QCoreApplication>
#include <QTimer>

#if QT_CONFIG(permissions)
#include <QPermissions>
#endif

namespace gb::Permissions {

void requestMicrophone(QObject *context, std::function<void(bool granted)> done)
{
#if QT_CONFIG(permissions)
    QMicrophonePermission permission;
    switch (qApp->checkPermission(permission)) {
    case Qt::PermissionStatus::Granted:
        QTimer::singleShot(0, context, [done] { done(true); });
        return;
    case Qt::PermissionStatus::Denied:
        QTimer::singleShot(0, context, [done] { done(false); });
        return;
    case Qt::PermissionStatus::Undetermined:
        qApp->requestPermission(permission, context, [done](const QPermission &result) {
            done(result.status() == Qt::PermissionStatus::Granted);
        });
        return;
    }
#endif
    QTimer::singleShot(0, context, [done] { done(true); });
}

} // namespace gb::Permissions
