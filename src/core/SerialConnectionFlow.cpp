#include "SerialConnectionFlow.h"
#include "StringUtils.h"

SerialOpenCheck SerialConnectionFlow::validateOpenRequest(const SerialConfig &config)
{
    if (config.portName.trimmed().isEmpty()) {
        return {false,
                latin1("NekoCom"),
                latin1("Please select or enter a serial port first."),
                latin1("Open skipped: no serial port selected")};
    }
    if (config.baudRate <= 0) {
        return {false,
                latin1("NekoCom"),
                latin1("Please enter a valid baud rate."),
                latin1("Open skipped: invalid baud rate")};
    }
    return {true, {}, {}, {}};
}

SerialOpenCheck SerialConnectionFlow::openFailure(const QString &portName, const QString &error)
{
    QString message = joinLatin1("Failed to open ", portName);
    message += QLatin1String(":\n");
    message += error;
    return {false,
            latin1("NekoCom"),
            message,
            joinLatin1("Open failed: ", error)};
}

QString SerialConnectionFlow::refreshPortsStatus(bool hasPorts)
{
    return hasPorts
        ? latin1("Serial ports refreshed")
        : latin1("No serial ports detected; enter a port manually");
}
