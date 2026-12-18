#pragma once
#include <QJsonObject>
#include <QByteArray>

namespace Protocol {
constexpr quint16 ChatPort = 45454;
constexpr quint16 DiscoveryPort = 45455;
constexpr int MaxSize = 1400;
QByteArray encode(const QJsonObject &packet);
bool decode(const QByteArray &bytes, QJsonObject &packet, QString &error);
}
