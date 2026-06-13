#pragma once

#include <QFrame>

class QCheckBox;
class QLabel;

class LogPanel : public QFrame
{
public:
    using BoolCallback = void (*)(void *context, bool enabled);
    using TextCallback = void (*)(void *context, const QString &path);

    explicit LogPanel(QWidget *parent = nullptr);

    void setEnabledChangedCallback(void *context, BoolCallback callback);
    void setPathChangedCallback(void *context, TextCallback callback);

    void setLoggingEnabled(bool enabled);
    bool loggingEnabled() const;
    void setPath(const QString &path);
    QString path() const;

private:
    void buildUi();
    void browseForPath();
    void notifyEnabledChanged(bool enabled);
    void notifyPathChanged(const QString &path);

    void *m_enabledContext = nullptr;
    BoolCallback m_enabledCallback = nullptr;
    void *m_pathContext = nullptr;
    TextCallback m_pathCallback = nullptr;

    QCheckBox *m_saveLogCheck = nullptr;
    QLabel *m_pathLabel = nullptr;
    QString m_path;
    bool m_updating = false;
};
