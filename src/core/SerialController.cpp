#include "SerialController.h"

#include <QTimer>
#include <QSerialPortInfo>
#include "StringUtils.h"

namespace {
constexpr int kWriteChunkSize = 4096;
constexpr qint64 kQtWriteHighWater = 16 * 1024;
constexpr int kWriteBufferCompactThreshold = 64 * 1024;
constexpr qint64 kMaxPendingWriteBytes = 1024 * 1024;
constexpr int kWriteRetryDelayMs = 10;

}

SerialController::SerialController(QObject *parent)
    : QObject(parent)
{
    connect(&m_serial, &QSerialPort::readyRead, this, [this]() {
        const QByteArray bytes = m_serial.readAll();
        if (!bytes.isEmpty()) {
            notifyReceived(bytes);
        }
    });
    connect(&m_serial, &QSerialPort::bytesWritten, this, [this]() {
        writeNextChunk();
        notifyPendingWriteBytesChanged();
    });
    connect(&m_serial, qOverload<QSerialPort::SerialPortError>(&QSerialPort::errorOccurred), this, [this](QSerialPort::SerialPortError error) {
        if (error != QSerialPort::NoError) {
            m_errorString = m_serial.errorString();
            notifyErrorOccurred(m_errorString);
        }
    });
}

QList<SerialPortItem> SerialController::availablePorts() const
{
    QList<SerialPortItem> items;
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &port : ports) {
        const QString system = port.systemLocation().isEmpty() ? port.portName() : port.systemLocation();
        const QString description = port.description();
        QString displayName = system;
        if (!description.isEmpty()) {
            displayName += QLatin1String("  -  ");
            displayName += description;
        }
        items.append({displayName, port.portName()});
    }
    return items;
}

bool SerialController::open(const SerialConfig &config)
{
    m_errorString.clear();
    if (m_serial.isOpen()) {
        close();
    }
    m_serial.setPortName(config.portName);
    applyConfig(config);
    return m_serial.open(QIODevice::ReadWrite);
}

void SerialController::close()
{
    ++m_writeGeneration;
    if (m_serial.isOpen()) {
        m_serial.close();
    }
    m_writeBuffer.clear();
    m_errorString.clear();
    m_writeOffset = 0;
    m_writePumpScheduled = false;
    notifyPendingWriteBytesChanged();
}

bool SerialController::isOpen() const
{
    return m_serial.isOpen();
}

qint64 SerialController::write(const QByteArray &payload)
{
    if (payload.isEmpty()) {
        return 0;
    }
    if (!m_serial.isOpen()) {
        m_errorString = latin1("Serial port is not open");
        return -1;
    }
    compactWriteBufferIfNeeded();
    const qint64 pending = currentPendingWriteBytes();
    if (pending >= kMaxPendingWriteBytes || payload.size() > kMaxPendingWriteBytes - pending) {
        m_errorString = latin1("TX queue limit reached");
        return -1;
    }
    m_errorString.clear();
    const bool wasEmpty = queuedWriteBufferBytes() == 0;
    m_writeBuffer.append(payload);
    notifyPendingWriteBytesChanged();
    if (wasEmpty) {
        writeNextChunk();
    }
    return payload.size();
}

qint64 SerialController::pendingWriteBytes() const
{
    return currentPendingWriteBytes();
}

bool SerialController::setDataTerminalReady(bool enabled)
{
    return m_serial.isOpen() && m_serial.setDataTerminalReady(enabled);
}

bool SerialController::setRequestToSend(bool enabled)
{
    return m_serial.isOpen() && m_serial.setRequestToSend(enabled);
}

bool SerialController::dataTerminalReady()
{
    return m_serial.isDataTerminalReady();
}

bool SerialController::requestToSend()
{
    return m_serial.isRequestToSend();
}

QString SerialController::errorString() const
{
    return m_errorString.isEmpty() ? m_serial.errorString() : m_errorString;
}

QString SerialController::portName() const
{
    return m_serial.portName();
}

void SerialController::setReceivedCallback(void *context, BytesCallback callback)
{
    m_receivedContext = context;
    m_receivedCallback = callback;
}

void SerialController::setBytesWrittenCallback(void *context, BytesCallback callback)
{
    m_bytesWrittenContext = context;
    m_bytesWrittenCallback = callback;
}

void SerialController::setPendingWriteBytesChangedCallback(void *context, PendingWriteCallback callback)
{
    m_pendingWriteBytesChangedContext = context;
    m_pendingWriteBytesChangedCallback = callback;
}

void SerialController::setErrorOccurredCallback(void *context, TextCallback callback)
{
    m_errorOccurredContext = context;
    m_errorOccurredCallback = callback;
}

void SerialController::applyConfig(const SerialConfig &config)
{
    m_serial.setBaudRate(config.baudRate);
    m_serial.setDataBits(static_cast<QSerialPort::DataBits>(config.dataBits));

    switch (config.parity.isEmpty() ? 0 : config.parity.at(0).toLatin1()) {
    case 'E': m_serial.setParity(QSerialPort::EvenParity); break;
    case 'O': m_serial.setParity(QSerialPort::OddParity); break;
    case 'M': m_serial.setParity(QSerialPort::MarkParity); break;
    case 'S': m_serial.setParity(QSerialPort::SpaceParity); break;
    default: m_serial.setParity(QSerialPort::NoParity); break;
    }

    if (!config.stopBits.isEmpty() && config.stopBits.at(0) == QLatin1Char('2')) {
        m_serial.setStopBits(QSerialPort::TwoStop);
    } else if (config.stopBits.size() > 1) {
        m_serial.setStopBits(QSerialPort::OneAndHalfStop);
    } else {
        m_serial.setStopBits(QSerialPort::OneStop);
    }

    switch (config.flowControl.isEmpty() ? 0 : config.flowControl.at(0).toLatin1()) {
    case 'R': m_serial.setFlowControl(QSerialPort::HardwareControl); break;
    case 'X': m_serial.setFlowControl(QSerialPort::SoftwareControl); break;
    default: m_serial.setFlowControl(QSerialPort::NoFlowControl); break;
    }
}

int SerialController::queuedWriteBufferBytes() const
{
    if (m_writeOffset >= m_writeBuffer.size()) {
        return 0;
    }
    return m_writeBuffer.size() - m_writeOffset;
}

void SerialController::compactWriteBufferIfNeeded()
{
    if (m_writeOffset <= 0) {
        return;
    }
    if (m_writeOffset >= m_writeBuffer.size()) {
        m_writeBuffer.clear();
        m_writeOffset = 0;
        return;
    }
    if (m_writeOffset >= kWriteBufferCompactThreshold) {
        m_writeBuffer.remove(0, m_writeOffset);
        m_writeOffset = 0;
    }
}

qint64 SerialController::currentPendingWriteBytes() const
{
    return m_serial.bytesToWrite() + queuedWriteBufferBytes();
}

void SerialController::notifyPendingWriteBytesChanged()
{
    const qint64 pending = currentPendingWriteBytes();
    if (pending == m_lastPendingWriteBytes) {
        return;
    }
    m_lastPendingWriteBytes = pending;
    if (m_pendingWriteBytesChangedCallback) {
        m_pendingWriteBytesChangedCallback(m_pendingWriteBytesChangedContext, pending);
    }
}

void SerialController::writeNextChunk()
{
    writeNextChunk(m_writeGeneration);
}

void SerialController::scheduleWritePump(int delayMs)
{
    if (m_writePumpScheduled) {
        return;
    }
    m_writePumpScheduled = true;
    const quint64 generation = m_writeGeneration;
    QTimer::singleShot(delayMs, this, [this, generation]() {
        if (generation != m_writeGeneration) {
            return;
        }
        m_writePumpScheduled = false;
        writeNextChunk(generation);
    });
}

void SerialController::writeNextChunk(quint64 generation)
{
    if (generation != m_writeGeneration) {
        return;
    }
    const int available = queuedWriteBufferBytes();
    if (!m_serial.isOpen() || available <= 0) {
        return;
    }
    if (m_serial.bytesToWrite() >= kQtWriteHighWater) {
        scheduleWritePump(kWriteRetryDelayMs);
        return;
    }
    const int chunkSize = qMin(available, kWriteChunkSize);
    const char *chunkData = m_writeBuffer.constData() + m_writeOffset;
    const qint64 written = m_serial.write(chunkData, chunkSize);
    if (written <= 0) {
        m_serial.flush();
        scheduleWritePump(kWriteRetryDelayMs);
        return;
    }
    const QByteArray accepted(chunkData, static_cast<int>(written));
    m_writeOffset += static_cast<int>(written);
    compactWriteBufferIfNeeded();
    notifyBytesWritten(accepted);
    m_serial.flush();
    notifyPendingWriteBytesChanged();
    if (queuedWriteBufferBytes() > 0) {
        scheduleWritePump();
    }
}

void SerialController::notifyReceived(const QByteArray &bytes)
{
    if (m_receivedCallback) {
        m_receivedCallback(m_receivedContext, bytes);
    }
}

void SerialController::notifyBytesWritten(const QByteArray &bytes)
{
    if (m_bytesWrittenCallback) {
        m_bytesWrittenCallback(m_bytesWrittenContext, bytes);
    }
}

void SerialController::notifyErrorOccurred(const QString &message)
{
    if (m_errorOccurredCallback) {
        m_errorOccurredCallback(m_errorOccurredContext, message);
    }
}
