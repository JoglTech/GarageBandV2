#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

namespace gb {

class EditController;
class SelectionModel;

/// Drives the Library panel: browse categories, search and apply patches to the
/// selected track.
class LibraryController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(bool atRoot READ atRoot NOTIFY itemsChanged)
    Q_PROPERTY(QString categoryName READ categoryName NOTIFY itemsChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY itemsChanged)
    Q_PROPERTY(QString activePatch READ activePatch NOTIFY activePatchChanged)
    Q_PROPERTY(bool enabled READ isEnabled NOTIFY activePatchChanged)

public:
    LibraryController(SelectionModel *selection, EditController *edit, QObject *parent = nullptr);

    QStringList items() const;
    bool atRoot() const { return m_category < 0 && m_searchText.isEmpty(); }
    QString categoryName() const;
    QString searchText() const { return m_searchText; }
    void setSearchText(const QString &text);
    QString activePatch() const;
    bool isEnabled() const;

    /// Item at @p index is a category (at root) or a patch.
    Q_INVOKABLE bool isCategory(int index) const { return atRoot() && index >= 0; }
    Q_INVOKABLE void activate(int index);
    Q_INVOKABLE void back();
    /// Re-applies the selected track's patch (discarding manual tweaks).
    Q_INVOKABLE void revert();

signals:
    void itemsChanged();
    void activePatchChanged();

private:
    void applyPatch(const QString &name);
    void watchTrack();

    SelectionModel *m_selection;
    EditController *m_edit;
    int m_category = -1;
    QString m_searchText;
    QMetaObject::Connection m_trackConnection;
};

} // namespace gb
