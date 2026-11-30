#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

QT_BEGIN_NAMESPACE
class QMediaDevices;
QT_END_NAMESPACE

namespace gb {

/// Lists every selectable input (device x channel), e.g. "1 (Scarlett Solo USB)".
class InputDeviceModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles { LabelRole = Qt::UserRole + 1, DeviceIdRole, ChannelRole };

    explicit InputDeviceModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /// Row for @p deviceId / @p channel; an empty id means "default input".
    Q_INVOKABLE int indexOf(const QString &deviceId, int channel) const;
    Q_INVOKABLE QString deviceIdAt(int row) const;
    Q_INVOKABLE int channelAt(int row) const;

signals:
    void countChanged();

private:
    void refresh();

    struct Entry
    {
        QString label;
        QString deviceId;
        int channel = 0;
        bool isDefault = false;
    };
    QVector<Entry> m_entries;
    QMediaDevices *m_devices;
};

} // namespace gb
