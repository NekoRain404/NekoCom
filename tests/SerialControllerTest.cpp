#include "SerialController.h"

#include <QtTest>

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <pty.h>
#include <termios.h>
#include <unistd.h>

namespace {
constexpr int kExpectedWriteChunkSize = 4096;

struct ChunkProbe {
    QByteArray bytes;
    QList<int> sizes;
};

class PtyPair
{
public:
    PtyPair()
    {
        char slaveName[128] = {};
        if (openpty(&m_masterFd, &m_slaveFd, slaveName, nullptr, nullptr) == 0) {
            m_slaveName = QString::fromLocal8Bit(slaveName);

            termios rawMode {};
            if (tcgetattr(m_masterFd, &rawMode) == 0) {
                cfmakeraw(&rawMode);
                tcsetattr(m_masterFd, TCSANOW, &rawMode);
            }
            if (tcgetattr(m_slaveFd, &rawMode) == 0) {
                cfmakeraw(&rawMode);
                tcsetattr(m_slaveFd, TCSANOW, &rawMode);
            }
            fcntl(m_masterFd, F_SETFL, fcntl(m_masterFd, F_GETFL, 0) | O_NONBLOCK);
        }
    }

    ~PtyPair()
    {
        if (m_masterFd >= 0) {
            close(m_masterFd);
        }
        if (m_slaveFd >= 0) {
            close(m_slaveFd);
        }
    }

    bool isValid() const { return m_masterFd >= 0 && !m_slaveName.isEmpty(); }
    int masterFd() const { return m_masterFd; }
    QString slaveName() const { return m_slaveName; }

private:
    int m_masterFd = -1;
    int m_slaveFd = -1;
    QString m_slaveName;
};

void appendBytes(void *context, const QByteArray &bytes)
{
    static_cast<QByteArray *>(context)->append(bytes);
}

void appendChunk(void *context, const QByteArray &bytes)
{
    auto *probe = static_cast<ChunkProbe *>(context);
    probe->sizes.append(bytes.size());
    probe->bytes.append(bytes);
}

void appendPendingBytes(void *context, qint64 bytes)
{
    static_cast<QList<qint64> *>(context)->append(bytes);
}
}

class SerialControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void opensPseudoTerminal();
    void receivesBytesFromMaster();
    void writesBytesToMaster();
    void emitsAcceptedWriteChunks();
    void splitsLargeWritesIntoBoundedChunks();
    void drainsLargeWritePastCompactionThreshold();
    void preservesQueuedWriteOrder();
    void reportsPendingWriteBytes();
    void clearsPendingWriteBytesOnClose();
    void ignoresStaleWritePumpAfterCloseAndReopen();
    void rejectsWritesBeyondPendingLimit();
    void acceptsEmptyWriteAsNoop();
};

void SerialControllerTest::opensPseudoTerminal()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();

    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));
    QVERIFY(serial.isOpen());
    QVERIFY2(config.portName.endsWith(serial.portName()), qPrintable(serial.portName()));
}

void SerialControllerTest::receivesBytesFromMaster()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    QByteArray received;
    serial.setReceivedCallback(&received, appendBytes);

    const QByteArray payload("rx-test-123");
    QCOMPARE(write(pty.masterFd(), payload.constData(), payload.size()), static_cast<ssize_t>(payload.size()));
    QTRY_COMPARE_WITH_TIMEOUT(received, payload, 1000);
}

void SerialControllerTest::writesBytesToMaster()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    const QByteArray payload("tx-test-456");
    QCOMPARE(serial.write(payload), static_cast<qint64>(payload.size()));

    QByteArray readBack;
    QTRY_VERIFY_WITH_TIMEOUT([&]() {
        char buffer[128] = {};
        const ssize_t count = read(pty.masterFd(), buffer, sizeof(buffer));
        if (count > 0) {
            readBack.append(buffer, static_cast<int>(count));
        }
        return readBack.contains(payload);
    }(), 1000);
}

void SerialControllerTest::emitsAcceptedWriteChunks()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    QByteArray accepted;
    serial.setBytesWrittenCallback(&accepted, appendBytes);

    const QByteArray payload("queued-write-test");
    QCOMPARE(serial.write(payload), static_cast<qint64>(payload.size()));
    QTRY_COMPARE_WITH_TIMEOUT(accepted, payload, 1000);
}

void SerialControllerTest::splitsLargeWritesIntoBoundedChunks()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    ChunkProbe accepted;
    serial.setBytesWrittenCallback(&accepted, appendChunk);

    const QByteArray payload(9000, 'z');
    QCOMPARE(serial.write(payload), static_cast<qint64>(payload.size()));

    QByteArray readBack;
    QTRY_VERIFY_WITH_TIMEOUT([&]() {
        char buffer[1024] = {};
        const ssize_t count = read(pty.masterFd(), buffer, sizeof(buffer));
        if (count > 0) {
            readBack.append(buffer, static_cast<int>(count));
        }
        return readBack.size() >= payload.size() && accepted.bytes.size() == payload.size();
    }(), 1000);

    QVERIFY(accepted.sizes.size() >= 3);
    for (int size : accepted.sizes) {
        QVERIFY(size <= kExpectedWriteChunkSize);
    }
    QCOMPARE(accepted.bytes, payload);
    QCOMPARE(readBack.left(payload.size()), payload);
}

void SerialControllerTest::drainsLargeWritePastCompactionThreshold()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    QByteArray accepted;
    serial.setBytesWrittenCallback(&accepted, appendBytes);

    QByteArray payload;
    payload.reserve(96 * 1024);
    for (int i = 0; i < 96 * 1024; ++i) {
        payload.append(static_cast<char>('A' + (i % 26)));
    }

    QCOMPARE(serial.write(payload), static_cast<qint64>(payload.size()));

    QByteArray readBack;
    QTRY_VERIFY_WITH_TIMEOUT([&]() {
        char buffer[4096] = {};
        const ssize_t count = read(pty.masterFd(), buffer, sizeof(buffer));
        if (count > 0) {
            readBack.append(buffer, static_cast<int>(count));
        }
        return readBack.size() >= payload.size() && accepted.size() == payload.size();
    }(), 3000);

    QCOMPARE(accepted, payload);
    QCOMPARE(readBack.left(payload.size()), payload);
    QCOMPARE(serial.pendingWriteBytes(), qint64(0));
}

void SerialControllerTest::preservesQueuedWriteOrder()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    const QByteArray first("first:");
    const QByteArray second("second");
    QCOMPARE(serial.write(first), static_cast<qint64>(first.size()));
    QCOMPARE(serial.write(second), static_cast<qint64>(second.size()));

    QByteArray readBack;
    QTRY_VERIFY_WITH_TIMEOUT([&]() {
        char buffer[128] = {};
        const ssize_t count = read(pty.masterFd(), buffer, sizeof(buffer));
        if (count > 0) {
            readBack.append(buffer, static_cast<int>(count));
        }
        return readBack.contains(first + second);
    }(), 1000);
}

void SerialControllerTest::reportsPendingWriteBytes()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));
    QList<qint64> pendingChanges;
    serial.setPendingWriteBytesChangedCallback(&pendingChanges, appendPendingBytes);

    QByteArray payload(4096, 'x');
    QCOMPARE(serial.pendingWriteBytes(), qint64(0));
    QCOMPARE(serial.write(payload), static_cast<qint64>(payload.size()));
    QVERIFY(serial.pendingWriteBytes() >= 0);

    QByteArray readBack;
    QTRY_VERIFY_WITH_TIMEOUT([&]() {
        char buffer[512] = {};
        const ssize_t count = read(pty.masterFd(), buffer, sizeof(buffer));
        if (count > 0) {
            readBack.append(buffer, static_cast<int>(count));
        }
        return readBack.size() >= payload.size() && serial.pendingWriteBytes() == 0;
    }(), 1000);
    QVERIFY(!pendingChanges.isEmpty());
    QCOMPARE(pendingChanges.last(), qint64(0));
}

void SerialControllerTest::clearsPendingWriteBytesOnClose()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    QList<qint64> pendingChanges;
    serial.setPendingWriteBytesChangedCallback(&pendingChanges, appendPendingBytes);

    QByteArray payload(4096, 'x');
    QCOMPARE(serial.write(payload), static_cast<qint64>(payload.size()));
    serial.close();

    QCOMPARE(serial.pendingWriteBytes(), qint64(0));
    QVERIFY(!pendingChanges.isEmpty());
    QCOMPARE(pendingChanges.last(), qint64(0));
}

void SerialControllerTest::ignoresStaleWritePumpAfterCloseAndReopen()
{
    PtyPair firstPty;
    PtyPair secondPty;
    QVERIFY2(firstPty.isValid(), "first openpty failed");
    QVERIFY2(secondPty.isValid(), "second openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = firstPty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    const QByteArray oldPayload(128 * 1024, 'o');
    QCOMPARE(serial.write(oldPayload), static_cast<qint64>(oldPayload.size()));
    serial.close();

    config.portName = secondPty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));
    QTest::qWait(50);

    char buffer[512] = {};
    errno = 0;
    QCOMPARE(read(secondPty.masterFd(), buffer, sizeof(buffer)), ssize_t(-1));
    QVERIFY(errno == EAGAIN || errno == EWOULDBLOCK);

    const QByteArray newPayload("new-session");
    QCOMPARE(serial.write(newPayload), static_cast<qint64>(newPayload.size()));
    QByteArray readBack;
    QTRY_VERIFY_WITH_TIMEOUT([&]() {
        char readBuffer[128] = {};
        const ssize_t count = read(secondPty.masterFd(), readBuffer, sizeof(readBuffer));
        if (count > 0) {
            readBack.append(readBuffer, static_cast<int>(count));
        }
        return readBack.contains(newPayload);
    }(), 1000);
    QVERIFY(!readBack.contains(QByteArray(16, 'o')));
}

void SerialControllerTest::rejectsWritesBeyondPendingLimit()
{
    PtyPair pty;
    QVERIFY2(pty.isValid(), "openpty failed");

    SerialController serial;
    SerialConfig config;
    config.portName = pty.slaveName();
    QVERIFY2(serial.open(config), qPrintable(serial.errorString()));

    QByteArray accepted;
    serial.setBytesWrittenCallback(&accepted, appendBytes);

    QCOMPARE(serial.write(QByteArray(2 * 1024 * 1024, 'x')), qint64(-1));
    QCOMPARE(serial.pendingWriteBytes(), qint64(0));
    QCOMPARE(serial.errorString(), QStringLiteral("TX queue limit reached"));
    QVERIFY(accepted.isEmpty());

    const QByteArray smallPayload("after-limit");
    QCOMPARE(serial.write(smallPayload), static_cast<qint64>(smallPayload.size()));
    QTRY_COMPARE_WITH_TIMEOUT(accepted, smallPayload, 1000);
}

void SerialControllerTest::acceptsEmptyWriteAsNoop()
{
    SerialController serial;
    QCOMPARE(serial.write({}), qint64(0));
}

QTEST_MAIN(SerialControllerTest)
#include "SerialControllerTest.moc"
