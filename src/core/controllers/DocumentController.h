#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

QT_BEGIN_NAMESPACE
class QUndoStack;
QT_END_NAMESPACE

namespace gb {

class AudioFileImporter;
class EditController;
class MixdownExporter;
class Project;
class SelectionModel;
class TransportController;

/// File-level operations: new / open / save / import audio / export mixdown.
class DocumentController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString windowTitle READ windowTitle NOTIFY windowTitleChanged)
    Q_PROPERTY(bool hasFilePath READ hasFilePath NOTIFY windowTitleChanged)
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    Q_PROPERTY(bool exporting READ isExporting NOTIFY busyChanged)
    Q_PROPERTY(double exportProgress READ exportProgress NOTIFY exportProgressChanged)
    Q_PROPERTY(QStringList projectNameFilters READ projectNameFilters CONSTANT)
    Q_PROPERTY(QStringList audioNameFilters READ audioNameFilters CONSTANT)
    Q_PROPERTY(QVariantList exportFormats READ exportFormats CONSTANT)
    Q_PROPERTY(QString exportFormatId READ exportFormatId WRITE setExportFormatId NOTIFY exportSettingsChanged)
    Q_PROPERTY(int exportQuality READ exportQuality WRITE setExportQuality NOTIFY exportSettingsChanged)
    Q_PROPERTY(QUrl documentsFolder READ documentsFolder CONSTANT)
    Q_PROPERTY(QString suggestedFileName READ suggestedFileName NOTIFY windowTitleChanged)

public:
    DocumentController(Project *project, QUndoStack *undoStack, SelectionModel *selection,
                       TransportController *transport, EditController *edit, QObject *parent = nullptr);

    QString windowTitle() const;
    bool hasFilePath() const;
    bool isBusy() const;
    bool isExporting() const;
    double exportProgress() const;
    QStringList projectNameFilters() const;
    QStringList audioNameFilters() const;
    /// [{id, name, extension, qualities, defaultQuality, lossless, available}, ...]
    QVariantList exportFormats() const;
    QString exportFormatId() const { return m_exportFormatId; }
    void setExportFormatId(const QString &id);
    int exportQuality() const { return m_exportQuality; }
    void setExportQuality(int quality);
    Q_INVOKABLE QStringList exportNameFilters() const;
    Q_INVOKABLE QString exportExtension() const;
    /// Human readable range that will be exported (whole song or cycle area).
    Q_INVOKABLE QString exportRangeDescription() const;
    QUrl documentsFolder() const;
    QString suggestedFileName() const;

    Q_INVOKABLE void newProject();
    Q_INVOKABLE bool open(const QUrl &url);
    /// Saves to the current file. Returns false if the song has no file yet (ask for one).
    Q_INVOKABLE bool save();
    Q_INVOKABLE bool saveAs(const QUrl &url);
    /// Imports audio files. @p trackIndex: >= 0 that track, -1 the selected track, -2 a new
    /// track. @p position < 0 means "at the playhead".
    Q_INVOKABLE void importFiles(const QList<QUrl> &urls, int trackIndex = -1, qint64 position = -1);
    /// Exports with the current exportFormatId / exportQuality.
    Q_INVOKABLE void exportSong(const QUrl &url);
    Q_INVOKABLE void cancelExport();

signals:
    void windowTitleChanged();
    void busyChanged();
    void exportProgressChanged();
    void exportSettingsChanged();
    void message(const QString &text, bool isError);

private:
    void resetEditingState();
    void createDefaultTrack();

    Project *m_project;
    QUndoStack *m_undoStack;
    SelectionModel *m_selection;
    TransportController *m_transport;
    EditController *m_edit;
    AudioFileImporter *m_importer;
    MixdownExporter *m_exporter;
    int m_pendingImports = 0;
    QString m_exportFormatId;
    int m_exportQuality = 0;
    /// Incremented whenever a different song is loaded; stale async imports are dropped.
    int m_generation = 0;
};

} // namespace gb
