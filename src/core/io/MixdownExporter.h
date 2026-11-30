#pragma once

#include <QObject>
#include <QString>

#include <atomic>
#include <cstdint>

QT_BEGIN_NAMESPACE
class QThread;
QT_END_NAMESPACE

namespace gb {

class Project;

/// Renders the song offline on a worker thread and encodes it with the chosen
/// export format (see ExportFormats).
class MixdownExporter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)

public:
    explicit MixdownExporter(QObject *parent = nullptr);
    ~MixdownExporter() override;

    /// Starts the export of @p formatId at quality index @p quality.
    /// Range: the cycle area if enabled, otherwise the whole song.
    bool start(const Project &project, const QString &path, const QString &formatId, int quality, QString *error);
    void cancel();

    bool isRunning() const { return m_thread != nullptr; }
    double progress() const { return m_progressValue; }

    /// Number of extra seconds rendered after the last region for reverb tails.
    static constexpr double kTailSeconds = 2.0;

signals:
    void runningChanged();
    void progressChanged();
    void finished(bool success, const QString &message);

private:
    void pollProgress();

    QThread *m_thread = nullptr;
    std::atomic<double> m_progress{0.0};
    std::atomic<bool> m_cancel{false};
    double m_progressValue = 0.0;
};

} // namespace gb
