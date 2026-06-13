#pragma once

#include <QFrame>
#include <QList>
#include <QString>

class QListWidget;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;

struct SessionPanelRow {
    QString name;
    QString port;
    QString profile;
    bool current = false;
    bool enabled = true;
};

class SessionPanel : public QFrame
{
public:
    using VoidCallback = void (*)(void *context);
    using RowCallback = void (*)(void *context, int row);

    explicit SessionPanel(QWidget *parent = nullptr);

    void setRows(const QList<SessionPanelRow> &rows, int currentRow);
    void setActionsEnabled(bool enabled);
    void setExpanded(bool expanded);
    bool isExpanded() const;

    void setCreateRequestedCallback(void *context, VoidCallback callback);
    void setDuplicateRequestedCallback(void *context, VoidCallback callback);
    void setRenameRequestedCallback(void *context, VoidCallback callback);
    void setDeleteRequestedCallback(void *context, VoidCallback callback);
    void setRowSelectedCallback(void *context, RowCallback callback);

private:
    void buildUi();
    void refreshRows();
    void refreshActionState();
    void showContextMenu(const QPoint &pos);
    void notifyCreateRequested();
    void notifyDuplicateRequested();
    void notifyRenameRequested();
    void notifyDeleteRequested();
    void notifyRowSelected(int row);

    QList<SessionPanelRow> m_rows;
    int m_currentRow = 0;
    bool m_expanded = true;
    bool m_actionsEnabled = true;
    bool m_updating = false;

    void *m_createContext = nullptr;
    VoidCallback m_createCallback = nullptr;
    void *m_duplicateContext = nullptr;
    VoidCallback m_duplicateCallback = nullptr;
    void *m_renameContext = nullptr;
    VoidCallback m_renameCallback = nullptr;
    void *m_deleteContext = nullptr;
    VoidCallback m_deleteCallback = nullptr;
    void *m_rowSelectedContext = nullptr;
    RowCallback m_rowSelectedCallback = nullptr;

    QStackedWidget *m_headerStack = nullptr;
    QStackedWidget *m_bodyStack = nullptr;
    QListWidget *m_sessionList = nullptr;
    QWidget *m_rail = nullptr;
    QVBoxLayout *m_railLayout = nullptr;
    QToolButton *m_collapseButton = nullptr;
    QToolButton *m_newButton = nullptr;
    QToolButton *m_duplicateButton = nullptr;
    QToolButton *m_renameButton = nullptr;
    QToolButton *m_deleteButton = nullptr;
};
