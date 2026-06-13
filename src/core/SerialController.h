#pragma once

#include <QObject>
#include <QSerialPort>
#include <QStringList>

#include "StringUtils.h"


struct SerialConfig {
    QString portName;
    int baudRate = 115200;
    int dataBits = 8;
    QString parity = latin1("None");
    QString stopBits = latin1("1");
    QString flowControl = latin1("None");
    bool dtr = false;
    bool rts = false;
};

struct SerialPortItem {
    QString displayName;
    QString portName;
};

class SerialController : public QObject
{
public:
    using BytesCallback = void (*)(void *context, const QByteArray &bytes);
    using PendingWriteCallback = void (*)(void *context, qint64 bytes);
    using TextCallback = void (*)(void *context, const QString &text);

    explicit SerialController(QObject *parent = nullptr);

    QList<SerialPortItem> availablePorts() const;
    bool open(const SerialConfig &config);
    void close();
    bool isOpen() const;
    qint64 write(const QByteArray &payload);
    qint64 pendingWriteBytes() const;
    bool setDataTerminalReady(bool enabled);
    bool setRequestToSend(bool enabled);
    bool dataTerminalReady();
    bool requestToSend();
    QString errorString() const;
    QString portName() const;

    void setReceivedCallback(void *context, BytesCallback callback);
    void setBytesWrittenCallback(void *context, BytesCallback callback);
    void setPendingWriteBytesChangedCallback(void *context, PendingWriteCallback callback);
    void setErrorOccurredCallback(void *context, TextCallback callback);

private:
    void applyConfig(const SerialConfig &config);
    int queuedWriteBufferBytes() const;
    void compactWriteBufferIfNeeded();
    qint64 currentPendingWriteBytes() const;
    void notifyPendingWriteBytesChanged();
    void scheduleWritePump(int delayMs = 0);
    void writeNextChunk();
    void writeNextChunk(quint64 generation);
    void notifyReceived(const QByteArray &bytes);
    void notifyBytesWritten(const QByteArray &bytes);
    void notifyErrorOccurred(const QString &message);

    QSerialPort m_serial;
    void *m_receivedContext = nullptr;
    BytesCallback m_receivedCallback = nullptr;
    void *m_bytesWrittenContext = nullptr;
    BytesCallback m_bytesWrittenCallback = nullptr;
    void *m_pendingWriteBytesChangedContext = nullptr;
    PendingWriteCallback m_pendingWriteBytesChangedCallback = nullptr;
    void *m_errorOccurredContext = nullptr;
    TextCallback m_errorOccurredCallback = nullptr;
    QByteArray m_writeBuffer;
    QString m_errorString;
    int m_writeOffset = 0;
    qint64 m_lastPendingWriteBytes = 0;
    quint64 m_writeGeneration = 1;
    bool m_writePumpScheduled = false;
};
