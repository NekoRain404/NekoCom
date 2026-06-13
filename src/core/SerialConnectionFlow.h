#pragma once

#include "SerialController.h"

#include <QString>

struct SerialOpenCheck {
    bool ok = false;
    QString warningTitle;
    QString warningMessage;
    QString logMessage;
};

class SerialConnectionFlow
{
public:
    static SerialOpenCheck validateOpenRequest(const SerialConfig &config);
    static SerialOpenCheck openFailure(const QString &portName, const QString &error);
    static QString refreshPortsStatus(bool hasPorts);
};
