#pragma once

#include <QHash>
#include <QObject>
#include <QTimer>

namespace gb {

class Project;

/// Periodically collects the peak values written by the audio thread and turns
/// them into smoothly falling meter values on the GUI objects.
class MeterPoller : public QObject
{
    Q_OBJECT

public:
    explicit MeterPoller(Project *project, QObject *parent = nullptr);

private:
    void poll();

    struct Display
    {
        double left = 0.0;
        double right = 0.0;
    };

    Project *m_project;
    QTimer m_timer;
    QHash<QString, Display> m_tracks;
    Display m_master;
};

} // namespace gb
