#include "InputDeviceModel.h"

#include <QAudioDevice>
#include <QMediaDevices>

#include <algorithm>

namespace gb {

namespace {
constexpr int kMaxChannelsListed = 16;
}

InputDeviceModel::InputDeviceModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_devices(new QMediaDevices(this))
{
    connect(m_devices, &QMediaDevices::audioInputsChanged, this, &InputDeviceModel::refresh);
    refresh();
}

void InputDeviceModel::refresh()
{
    beginResetModel();
    m_entries.clear();
    const QAudioDevice defaultDevice = QMediaDevices::defaultAudioInput();
    const auto devices = QMediaDevices::audioInputs();
    for (const QAudioDevice &device : devices) {
        const int channels = std::clamp(device.maximumChannelCount(), 1, kMaxChannelsListed);
        for (int c = 0; c < channels; ++c) {
            Entry e;
            e.label = QStringLiteral("%1 (%2)").arg(c + 1).arg(device.description());
            e.deviceId = QString::fromUtf8(device.id());
            e.channel = c;
            e.isDefault = device == defaultDevice;
            m_entries.append(e);
        }
    }
    endResetModel();
    emit countChanged();
}

int InputDeviceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant InputDeviceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case LabelRole:
        return e.label;
    case DeviceIdRole:
        return e.deviceId;
    case ChannelRole:
        return e.channel;
    default:
        return {};
    }
}

QHash<int, QByteArray> InputDeviceModel::roleNames() const
{
    return {{LabelRole, "label"}, {DeviceIdRole, "deviceId"}, {ChannelRole, "channel"}};
}

int InputDeviceModel::indexOf(const QString &deviceId, int channel) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        const Entry &e = m_entries.at(i);
        const bool deviceMatches = deviceId.isEmpty() ? e.isDefault : e.deviceId == deviceId;
        if (deviceMatches && e.channel == channel)
            return i;
    }
    return -1;
}

QString InputDeviceModel::deviceIdAt(int row) const
{
    return (row >= 0 && row < m_entries.size()) ? m_entries.at(row).deviceId : QString();
}

int InputDeviceModel::channelAt(int row) const
{
    return (row >= 0 && row < m_entries.size()) ? m_entries.at(row).channel : 0;
}

} // namespace gb
