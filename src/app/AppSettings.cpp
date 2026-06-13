#include "AppSettings.h"

#include "BoundedTextList.h"

#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QtGlobal>
#include "StringUtils.h"

namespace {

QString defaultLogPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath(latin1("session.log"));
}

QStringList defaultMacros()
{
    return {
        latin1("AT"),
        latin1("AT+GMR"),
        latin1("AT+RST"),
        latin1("AT+IPR?"),
        latin1("AT+CWMODE=1"),
        latin1("AT+CWJAP=\"SSID\",\"password\""),
        latin1("AT+CIFSR"),
        latin1("AT+CIPSTART=\"TCP\",\"192.168.1.1\",80"),
    };
}

bool isSerialChoice(const QString &value, const char *allowed)
{
    const char key = value.isEmpty() ? 0 : value.at(0).toLatin1();
    for (const char *scan = allowed; *scan; ++scan) {
        if (key == *scan) {
            return true;
        }
    }
    return false;
}

SerialConfig normalizedSerialConfig(SerialConfig config)
{
    config.baudRate = qBound(1, config.baudRate, 4000000);
    config.dataBits = qBound(5, config.dataBits, 8);
    if (!isSerialChoice(config.parity, "NEOMS")) {
        config.parity = latin1("None");
    }
    if (config.stopBits != latin1("1.5") && !isSerialChoice(config.stopBits, "12")) {
        config.stopBits = latin1("1");
    }
    if (!isSerialChoice(config.flowControl, "NRX")) {
        config.flowControl = latin1("None");
    }
    return config;
}

int normalizedCurrentSessionRow(int currentRow, int sessionCount)
{
    return sessionCount > 0 ? qBound(0, currentRow, sessionCount - 1) : 0;
}

AppSettingsData normalizedSettingsData(AppSettingsData data)
{
    if (!isSerialChoice(data.theme, "DLS")) {
        data.theme = latin1("Dark");
    }
    data.uiScale = qBound(80, data.uiScale, 160);
    if (data.terminalFontFamily.trimmed().isEmpty()) {
        data.terminalFontFamily = latin1("JetBrains Mono");
    }
    data.terminalFontSize = qBound(10, data.terminalFontSize, 28);
    data.maxTerminalEntries = qBound(200, data.maxTerminalEntries, 200000);
    if (data.defaultLineEnding != latin1("CR & LF (\\r\\n)")
        && data.defaultLineEnding != latin1("LF (\\n)")
        && data.defaultLineEnding != latin1("CR (\\r)")
        && data.defaultLineEnding != latin1("None")) {
        data.defaultLineEnding = latin1("CR & LF (\\r\\n)");
    }
    data.repeatIntervalMs = qBound(50, data.repeatIntervalMs, 60000);
    if (data.logPath.trimmed().isEmpty()) {
        data.logPath = defaultLogPath();
    }
    return data;
}

struct ThemePalette {
    const char *bg;
    const char *panel;
    const char *rail;
    const char *border;
    const char *text;
    const char *muted;
    const char *button;
    const char *hover;
    const char *selected;
    const char *selectedBorder;
    const char *success;
    const char *accent;
    const char *input;
};

ThemePalette paletteForTheme(const QString &theme)
{
    switch (theme.isEmpty() ? 0 : theme.at(0).toLatin1()) {
    case 'L':
        return {
            "#f6f8fb",
            "#ffffff",
            "#edf2f7",
            "#cfd8e3",
            "#1f2a37",
            "#5e6b7a",
            "#e8eef5",
            "#dce7f2",
            "#d9ecff",
            "#7ab6ef",
            "#218a51",
            "#2563d9",
            "#ffffff",
        };
    case 'S':
        return {
            "#f3f0eb",
            "#fbfaf7",
            "#e8e4dc",
            "#d5cec2",
            "#2f3437",
            "#6f756f",
            "#ebe5dc",
            "#ded6c9",
            "#dce8df",
            "#8fb49a",
            "#327a55",
            "#4f7fbe",
            "#fffdf8",
        };
    default:
        break;
    }
    return {
        "#0f151c",
        "#151d26",
        "#131b24",
        "#26313d",
        "#d8dee9",
        "#9aa6b2",
        "#222d38",
        "#2b3845",
        "#233f63",
        "#3e679b",
        "#2d9a57",
        "#3478e5",
        "#0d141b",
    };
}
}

AppSettings::AppSettings()
{
    m_data.logPath = defaultLogPath();
}

bool AppSettings::setData(const AppSettingsData &data)
{
    const AppSettingsData normalized = normalizedSettingsData(data);
    if (normalized == m_data) {
        return false;
    }
    m_data = normalized;
    save();
    return true;
}

bool AppSettings::load()
{
    const AppSettingsData previous = m_data;
    QSettings settings;
    m_data.theme = settings.value(latin1("ui/theme"), m_data.theme).toString();
    m_data.uiScale = settings.value(latin1("ui/scale"), m_data.uiScale).toInt();
    m_data.terminalFontFamily = settings.value(latin1("terminal/fontFamily"), m_data.terminalFontFamily).toString();
    m_data.terminalFontSize = settings.value(latin1("terminal/fontSize"), m_data.terminalFontSize).toInt();
    m_data.autoScroll = settings.value(latin1("terminal/autoScroll"), m_data.autoScroll).toBool();
    m_data.showTimestamp = settings.value(latin1("terminal/showTimestamp"), m_data.showTimestamp).toBool();
    m_data.wrapLines = settings.value(latin1("terminal/wrapLines"), m_data.wrapLines).toBool();
    m_data.receiveHex = settings.value(latin1("terminal/receiveHex"), m_data.receiveHex).toBool();
    m_data.maxTerminalEntries = settings.value(latin1("terminal/maxEntries"), m_data.maxTerminalEntries).toInt();
    m_data.defaultLineEnding = settings.value(latin1("send/defaultLineEnding"), m_data.defaultLineEnding).toString();
    m_data.repeatIntervalMs = settings.value(latin1("send/repeatIntervalMs"), m_data.repeatIntervalMs).toInt();
    m_data.saveLog = settings.value(latin1("log/save"), m_data.saveLog).toBool();
    m_data.logPath = settings.value(latin1("log/path"), m_data.logPath).toString();
    m_data = normalizedSettingsData(m_data);
    return m_data != previous;
}

void AppSettings::save() const
{
    QSettings settings;
    settings.setValue(latin1("ui/theme"), m_data.theme);
    settings.setValue(latin1("ui/scale"), m_data.uiScale);
    settings.setValue(latin1("terminal/fontFamily"), m_data.terminalFontFamily);
    settings.setValue(latin1("terminal/fontSize"), m_data.terminalFontSize);
    settings.setValue(latin1("terminal/autoScroll"), m_data.autoScroll);
    settings.setValue(latin1("terminal/showTimestamp"), m_data.showTimestamp);
    settings.setValue(latin1("terminal/wrapLines"), m_data.wrapLines);
    settings.setValue(latin1("terminal/receiveHex"), m_data.receiveHex);
    settings.setValue(latin1("terminal/maxEntries"), m_data.maxTerminalEntries);
    settings.setValue(latin1("send/defaultLineEnding"), m_data.defaultLineEnding);
    settings.setValue(latin1("send/repeatIntervalMs"), m_data.repeatIntervalMs);
    settings.setValue(latin1("log/save"), m_data.saveLog);
    settings.setValue(latin1("log/path"), m_data.logPath);
}

QList<SavedSession> AppSettings::loadSessions() const
{
    QList<SavedSession> sessions;
    QSettings settings;
    const int size = settings.beginReadArray(latin1("sessions/items"));
    for (int i = 0; i < size; ++i) {
        settings.setArrayIndex(i);
        SavedSession session;
        session.name = settings.value(latin1("name"), latin1("Session %1").arg(i + 1)).toString();
        session.config.portName = settings.value(latin1("portName")).toString();
        session.config.baudRate = settings.value(latin1("baudRate"), 115200).toInt();
        session.config.dataBits = settings.value(latin1("dataBits"), 8).toInt();
        session.config.parity = settings.value(latin1("parity"), latin1("None")).toString();
        session.config.stopBits = settings.value(latin1("stopBits"), latin1("1")).toString();
        session.config.flowControl = settings.value(latin1("flowControl"), latin1("None")).toString();
        session.config.dtr = settings.value(latin1("dtr"), false).toBool();
        session.config.rts = settings.value(latin1("rts"), false).toBool();
        session.config = normalizedSerialConfig(session.config);
        sessions.append(session);
    }
    settings.endArray();
    return sessions;
}

void AppSettings::saveSessions(const QList<SavedSession> &sessions, int currentRow) const
{
    QSettings settings;
    settings.remove(latin1("sessions/items"));
    settings.beginWriteArray(latin1("sessions/items"));
    for (int i = 0; i < sessions.size(); ++i) {
        const SerialConfig config = normalizedSerialConfig(sessions[i].config);
        settings.setArrayIndex(i);
        settings.setValue(latin1("name"), sessions[i].name);
        settings.setValue(latin1("portName"), config.portName);
        settings.setValue(latin1("baudRate"), config.baudRate);
        settings.setValue(latin1("dataBits"), config.dataBits);
        settings.setValue(latin1("parity"), config.parity);
        settings.setValue(latin1("stopBits"), config.stopBits);
        settings.setValue(latin1("flowControl"), config.flowControl);
        settings.setValue(latin1("dtr"), config.dtr);
        settings.setValue(latin1("rts"), config.rts);
    }
    settings.endArray();
    settings.setValue(latin1("sessions/currentRow"), normalizedCurrentSessionRow(currentRow, sessions.size()));
}

int AppSettings::savedCurrentSessionRow() const
{
    QSettings settings;
    const int currentRow = settings.value(latin1("sessions/currentRow"), 0).toInt();
    const int sessionCount = settings.beginReadArray(latin1("sessions/items"));
    settings.endArray();
    return normalizedCurrentSessionRow(currentRow, sessionCount);
}

QStringList AppSettings::loadSendHistory() const
{
    QSettings settings;
    return BoundedTextList::normalize(settings.value(latin1("send/history")).toStringList(), 50);
}

void AppSettings::saveSendHistory(const QStringList &history) const
{
    QSettings settings;
    const QString key = latin1("send/history");
    const QStringList normalized = BoundedTextList::normalize(history, 50);
    if (normalized == BoundedTextList::normalize(settings.value(key).toStringList(), 50)) {
        return;
    }
    settings.setValue(key, normalized);
}

QStringList AppSettings::loadMacros() const
{
    QSettings settings;
    const QString key = latin1("send/macros");
    if (!settings.contains(key)) {
        return defaultMacros();
    }
    return BoundedTextList::normalize(settings.value(key).toStringList(), 24);
}

void AppSettings::saveMacros(const QStringList &macros) const
{
    QSettings settings;
    const QString key = latin1("send/macros");
    const QStringList normalized = BoundedTextList::normalize(macros, 24);
    const QStringList current = settings.contains(key)
        ? BoundedTextList::normalize(settings.value(key).toStringList(), 24)
        : defaultMacros();
    if (normalized == current) {
        return;
    }
    settings.setValue(key, normalized);
}

QString AppSettings::styleSheet() const
{
    const ThemePalette p = paletteForTheme(m_data.theme);
    const double scale = qBound(80, m_data.uiScale, 160) / 100.0;
    const int baseFont = qRound(13 * scale);
    const int sectionFont = qRound(14 * scale);
    const int radius = qRound(6 * scale);
    const int buttonV = qRound(5 * scale);
    const int buttonH = qRound(9 * scale);
    const int fieldV = qRound(5 * scale);
    const int fieldH = qRound(8 * scale);
    const int tabV = qRound(7 * scale);
    const int tabH = qRound(10 * scale);
    const int indicator = qRound(15 * scale);
    const int scrollbar = qRound(10 * scale);
    const int terminalPadding = qRound(8 * scale);
    const int comboArrowBox = qRound(24 * scale);
    const int comboArrowSize = qRound(6 * scale);
    const int topControlHeight = qRound(32 * scale);
    const int compactButton = qRound(28 * scale);
    const int spinButtonWidth = qRound(20 * scale);
    const int spinArrow = qRound(5 * scale);

    return QString::fromLatin1(R"(*{font-family:"Inter","Segoe UI","Noto Sans",sans-serif;font-size:%11px;color:%1}QMainWindow,QWidget{background:%2}QLabel,QCheckBox,QRadioButton{background:transparent}#nav{background:%3;border-right:1px solid %4}#top,#bot{background:%3;border-bottom:1px solid %4}#bot{border-top:1px solid %4;border-bottom:none}#p{background:%5;border:1px solid %4;border-radius:%12px}#tt{background:%5;border-bottom:1px solid %4;border-top-left-radius:%12px;border-top-right-radius:%12px}#h{font-size:%13px;font-weight:700;color:%1}QLabel[t="m"]{color:%6}QLabel[t="e"]{color:#ff6b5d}QLabel[t="ok"]{color:#2aa85a}#msg{color:#2aa85a;background:transparent}QPushButton,QToolButton{background:%7;border:1px solid %4;border-radius:%12px;padding:%14px %15px;color:%1}QPushButton:disabled,QToolButton:disabled,QComboBox:disabled,QSpinBox:disabled{color:%6;background:%2;border-color:%4}QToolButton{padding:%14px %16px}QToolButton[c="true"]{min-width:%31px;max-width:%31px;min-height:%31px;max-height:%31px;padding:0}QToolButton[rb="true"]{padding:0;font-weight:800;color:%6}QToolButton[rb="true"][on="true"],QToolButton:checked{background:%10;border-color:%26;color:%1}QPushButton:hover,QToolButton:hover{background:%8}#pri{background:%24;border-color:%24;color:white;font-weight:700}#pri:disabled{background:%7;border-color:%4;color:%6}#set{font-weight:700}#con{min-width:108px;font-weight:800;background:%24;border-color:%24;color:white}#con[on="true"]{background:%25;border-color:%25;color:white}QComboBox,QLineEdit,QTextEdit,QSpinBox{background:%9;border:1px solid %4;border-radius:%12px;padding:%17px %18px;selection-background-color:#2e72d2}QSpinBox{padding-right:%32px}QSpinBox::up-button,QSpinBox::down-button{subcontrol-origin:border;width:%32px;border-left:1px solid %4;background:transparent}QSpinBox::up-button{subcontrol-position:top right;border-top-right-radius:%12px;border-bottom:1px solid %4}QSpinBox::down-button{subcontrol-position:bottom right;border-bottom-right-radius:%12px}QSpinBox::up-button:hover,QSpinBox::down-button:hover{background:%8}QSpinBox::up-arrow{image:none;width:0;height:0;border-left:%33px solid transparent;border-right:%33px solid transparent;border-bottom:%33px solid %6}QSpinBox::down-arrow{image:none;width:0;height:0;border-left:%33px solid transparent;border-right:%33px solid transparent;border-top:%33px solid %6}QComboBox{padding-right:%27px}QComboBox:hover,QLineEdit:hover,QSpinBox:hover{border-color:%26}QComboBox:focus,QLineEdit:focus,QSpinBox:focus{border-color:%24}QComboBox::drop-down{subcontrol-origin:padding;subcontrol-position:top right;width:%27px;border-left:1px solid %4;border-top-right-radius:%12px;border-bottom-right-radius:%12px;background:transparent}QComboBox::drop-down:hover{background:%8}QComboBox::down-arrow{image:none;width:0;height:0;border-left:%28px solid transparent;border-right:%28px solid transparent;border-top:%28px solid %6;margin-right:%28px}QComboBox QAbstractItemView{background:%5;border:1px solid %4;border-radius:%12px;padding:4px;outline:none;selection-background-color:%10;selection-color:%1}#tc{min-height:%29px;padding-top:0;padding-bottom:0}#tb,#set,#con{min-height:%29px;padding-top:0;padding-bottom:0}#set{padding-left:%30px;padding-right:%30px}QTextEdit{padding:%19px}#term,#mono{color:%1;background:%9;border:none}#term{border-bottom-left-radius:%12px;border-bottom-right-radius:%12px}QCheckBox,QRadioButton{spacing:%16px}QCheckBox::indicator,QRadioButton::indicator{width:%20px;height:%20px}QCheckBox::indicator{border:1px solid %4;border-radius:4px;background:%5}QCheckBox::indicator:checked{background:#3478e5;border-color:#4d91ff}QRadioButton::indicator{border:1px solid %4;border-radius:9px;background:%5}QRadioButton::indicator:checked{background:#3478e5;border:4px solid %5}QListWidget{background:%9;border:1px solid %4;border-radius:%12px;outline:none}QListWidget::item{padding:%16px;border-bottom:1px solid %4}QListWidget::item:selected{background:%10;color:%1}#ses::item{background:transparent;border:1px solid transparent;border-radius:%12px;padding:%19px;color:%6}#ses::item:selected{background:%10;border-color:%26;color:%1}QTabWidget::pane{border:1px solid %4;border-radius:%12px;background:%5}QTabBar::tab{background:transparent;color:%6;padding:%21px %22px;border-bottom:2px solid transparent}QTabBar::tab:selected{color:%1;border-bottom:2px solid %24}QSplitter::handle{background:%2}QScrollBar:vertical{background:%9;width:%23px}QScrollBar::handle:vertical{background:%4;border-radius:%12px;min-height:28px}QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0})")
        .arg(QLatin1String(p.text),
             QLatin1String(p.bg),
             QLatin1String(p.rail),
             QLatin1String(p.border),
             QLatin1String(p.panel),
             QLatin1String(p.muted),
             QLatin1String(p.button),
             QLatin1String(p.hover),
             QLatin1String(p.input))
        .arg(QLatin1String(p.selected))
        .arg(baseFont)
        .arg(radius)
        .arg(sectionFont)
        .arg(buttonV)
        .arg(buttonH)
        .arg(qRound(9 * scale))
        .arg(fieldV)
        .arg(fieldH)
        .arg(terminalPadding)
        .arg(indicator)
        .arg(tabV)
        .arg(tabH)
        .arg(scrollbar)
        .arg(QLatin1String(p.accent))
        .arg(QLatin1String(p.success))
        .arg(QLatin1String(p.selectedBorder))
        .arg(comboArrowBox)
        .arg(comboArrowSize)
        .arg(topControlHeight)
        .arg(qRound(10 * scale))
        .arg(compactButton)
        .arg(spinButtonWidth)
        .arg(spinArrow);
}

QFont AppSettings::terminalFont() const
{
    QFont font(m_data.terminalFontFamily);
    font.setPointSize(qRound(m_data.terminalFontSize * (qBound(80, m_data.uiScale, 160) / 100.0)));
    font.setStyleHint(QFont::Monospace);
    return font;
}
