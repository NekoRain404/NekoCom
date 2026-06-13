#include "SessionPanel.h"

#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include "StringUtils.h"

namespace {
constexpr int kExpandedWidth = 276;
constexpr int kCollapsedWidth = 48;

}

SessionPanel::SessionPanel(QWidget *parent)
    : QFrame(parent)
{
    buildUi();
    setExpanded(false);
}

void SessionPanel::setRows(const QList<SessionPanelRow> &rows, int currentRow)
{
    m_rows = rows;
    m_currentRow = currentRow;
    refreshRows();
}

void SessionPanel::setActionsEnabled(bool enabled)
{
    m_actionsEnabled = enabled;
    refreshActionState();
    refreshRows();
}

void SessionPanel::setExpanded(bool expanded)
{
    m_expanded = expanded;
    setFixedWidth(expanded ? kExpandedWidth : kCollapsedWidth);
    if (m_headerStack) {
        m_headerStack->setCurrentIndex(expanded ? 0 : 1);
    }
    if (m_bodyStack) {
        m_bodyStack->setCurrentIndex(expanded ? 0 : 1);
    }
    if (m_collapseButton) {
        m_collapseButton->setText(expanded ? latin1("\u25C0") : latin1("\u25B6"));
    }
}

bool SessionPanel::isExpanded() const
{
    return m_expanded;
}

void SessionPanel::setCreateRequestedCallback(void *context, VoidCallback callback)
{
    m_createContext = context;
    m_createCallback = callback;
}

void SessionPanel::setDuplicateRequestedCallback(void *context, VoidCallback callback)
{
    m_duplicateContext = context;
    m_duplicateCallback = callback;
}

void SessionPanel::setRenameRequestedCallback(void *context, VoidCallback callback)
{
    m_renameContext = context;
    m_renameCallback = callback;
}

void SessionPanel::setDeleteRequestedCallback(void *context, VoidCallback callback)
{
    m_deleteContext = context;
    m_deleteCallback = callback;
}

void SessionPanel::setRowSelectedCallback(void *context, RowCallback callback)
{
    m_rowSelectedContext = context;
    m_rowSelectedCallback = callback;
}

void SessionPanel::buildUi()
{
    setObjectName(latin1("nav"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    m_headerStack = new QStackedWidget;
    auto *expandedHeader = new QWidget;
    auto *expandedLayout = new QVBoxLayout(expandedHeader);
    expandedLayout->setContentsMargins(0, 0, 0, 0);
    expandedLayout->setSpacing(6);

    auto *titleRow = new QHBoxLayout;
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(6);
    auto *title = new QLabel(latin1("Sessions"));
    title->setObjectName(latin1("h"));
    m_collapseButton = new QToolButton;
    m_collapseButton->setText(latin1("Hide"));
    m_collapseButton->setToolTip(latin1("Hide session details"));
    titleRow->addWidget(title);
    titleRow->addStretch(1);
    titleRow->addWidget(m_collapseButton);
    expandedLayout->addLayout(titleRow);

    m_newButton = new QToolButton;
    m_newButton->setText(latin1("New"));
    m_newButton->setToolTip(latin1("Create a session profile"));
    m_duplicateButton = new QToolButton;
    m_duplicateButton->setText(latin1("Copy"));
    m_duplicateButton->setToolTip(latin1("Duplicate current session"));
    m_renameButton = new QToolButton;
    m_renameButton->setText(latin1("Rename"));
    m_renameButton->setToolTip(latin1("Rename current session"));
    m_deleteButton = new QToolButton;
    m_deleteButton->setText(latin1("Del"));
    m_deleteButton->setToolTip(latin1("Delete current session"));

    auto *actions = new QHBoxLayout;
    actions->setContentsMargins(0, 0, 0, 0);
    actions->setSpacing(6);
    actions->addWidget(m_newButton);
    actions->addWidget(m_duplicateButton);
    actions->addWidget(m_renameButton);
    actions->addWidget(m_deleteButton);
    expandedLayout->addLayout(actions);

    auto *collapsedHeader = new QWidget;
    auto *collapsedLayout = new QHBoxLayout(collapsedHeader);
    collapsedLayout->setContentsMargins(0, 0, 0, 0);
    auto *expandButton = new QToolButton;
    expandButton->setText(latin1("\u25B6"));
    expandButton->setToolTip(latin1("Expand session panel"));
    collapsedLayout->addWidget(expandButton);
    collapsedLayout->addStretch(1);

    m_headerStack->addWidget(expandedHeader);
    m_headerStack->addWidget(collapsedHeader);
    layout->addWidget(m_headerStack);

    m_bodyStack = new QStackedWidget;
    m_sessionList = new QListWidget;
    m_sessionList->setObjectName(latin1("ses"));
    m_sessionList->setFrameShape(QFrame::NoFrame);
    m_sessionList->setSpacing(6);
    m_sessionList->setContextMenuPolicy(Qt::CustomContextMenu);
    m_bodyStack->addWidget(m_sessionList);

    m_rail = new QWidget;
    m_railLayout = new QVBoxLayout(m_rail);
    m_railLayout->setContentsMargins(0, 0, 0, 0);
    m_railLayout->setSpacing(8);
    m_railLayout->addStretch(1);
    m_bodyStack->addWidget(m_rail);
    layout->addWidget(m_bodyStack, 1);

    connect(expandButton, &QToolButton::clicked, this, [this]() {
        setExpanded(true);
    });
    connect(m_collapseButton, &QToolButton::clicked, this, [this]() {
        setExpanded(false);
    });
    connect(m_newButton, &QToolButton::clicked, this, [this]() {
        notifyCreateRequested();
    });
    connect(m_duplicateButton, &QToolButton::clicked, this, [this]() {
        notifyDuplicateRequested();
    });
    connect(m_renameButton, &QToolButton::clicked, this, [this]() {
        notifyRenameRequested();
    });
    connect(m_deleteButton, &QToolButton::clicked, this, [this]() {
        notifyDeleteRequested();
    });
    connect(m_sessionList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (!m_updating) {
            notifyRowSelected(row);
        }
    });
    connect(m_sessionList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) {
        notifyRenameRequested();
    });
    connect(m_sessionList, &QListWidget::customContextMenuRequested, this, &SessionPanel::showContextMenu);
}

void SessionPanel::refreshRows()
{
    if (!m_sessionList) {
        return;
    }
    m_updating = true;
    m_sessionList->clear();
    for (int i = 0; i < m_rows.size(); ++i) {
        const SessionPanelRow &row = m_rows[i];
        auto *item = new QListWidgetItem;
        QString text = row.current ? QLatin1String("*  ") : QLatin1String("   ");
        text += row.name;
        text += QLatin1String("\n    ");
        text += row.port;
        text += QLatin1String("\n    ");
        text += row.profile;
        item->setText(text);
        item->setSizeHint(QSize(236, 68));
        if (!row.enabled) {
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        }
        m_sessionList->addItem(item);
    }
    if (m_sessionList->count() > 0) {
        m_sessionList->setCurrentRow(m_currentRow);
    }
    m_updating = false;

    if (!m_railLayout) {
        return;
    }
    while (m_railLayout->count() > 1) {
        QLayoutItem *layoutItem = m_railLayout->takeAt(0);
        QWidget *widget = layoutItem ? layoutItem->widget() : nullptr;
        delete widget;
        delete layoutItem;
    }
    for (int i = 0; i < m_rows.size(); ++i) {
        const SessionPanelRow &row = m_rows[i];
        auto *button = new QToolButton;
        QString firstChar = row.name.trimmed().left(1).toUpper();
        QString label = firstChar + QString::number(i + 1);
        if (firstChar.isEmpty()) {
            label = QString::number(i + 1);
        }
        button->setText(label);
        button->setToolTip(row.name);
        button->setFixedSize(40, 40);
        button->setProperty("rb", true);
        button->setProperty("on", row.current);
        button->setEnabled(row.enabled);
        m_railLayout->insertWidget(i, button);
        connect(button, &QToolButton::clicked, this, [this, i]() {
            notifyRowSelected(i);
        });
    }
}

void SessionPanel::refreshActionState()
{
    if (m_newButton) m_newButton->setEnabled(m_actionsEnabled);
    if (m_duplicateButton) m_duplicateButton->setEnabled(m_actionsEnabled);
    if (m_renameButton) m_renameButton->setEnabled(m_actionsEnabled);
    if (m_deleteButton) m_deleteButton->setEnabled(m_actionsEnabled);
}

void SessionPanel::showContextMenu(const QPoint &pos)
{
    if (!m_actionsEnabled) {
        return;
    }
    QMenu menu(this);
    QAction *renameAction = menu.addAction(latin1("Rename"));
    QAction *duplicateAction = menu.addAction(latin1("Duplicate"));
    QAction *deleteAction = menu.addAction(latin1("Delete"));
    const QAction *chosen = menu.exec(m_sessionList->viewport()->mapToGlobal(pos));
    if (chosen == renameAction) {
        notifyRenameRequested();
    } else if (chosen == duplicateAction) {
        notifyDuplicateRequested();
    } else if (chosen == deleteAction) {
        notifyDeleteRequested();
    }
}

void SessionPanel::notifyCreateRequested()
{
    if (m_createCallback) {
        m_createCallback(m_createContext);
    }
}

void SessionPanel::notifyDuplicateRequested()
{
    if (m_duplicateCallback) {
        m_duplicateCallback(m_duplicateContext);
    }
}

void SessionPanel::notifyRenameRequested()
{
    if (m_renameCallback) {
        m_renameCallback(m_renameContext);
    }
}

void SessionPanel::notifyDeleteRequested()
{
    if (m_deleteCallback) {
        m_deleteCallback(m_deleteContext);
    }
}

void SessionPanel::notifyRowSelected(int row)
{
    if (m_rowSelectedCallback) {
        m_rowSelectedCallback(m_rowSelectedContext, row);
    }
}
