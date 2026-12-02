#include "discovery.h"
#include <QHostAddress>

QStringList Discovery::hostsForSubnet(const QString &cidr, int maxHosts) {
    const auto subnet = QHostAddress::parseSubnet(cidr);
    if (subnet.first.protocol() != QAbstractSocket::IPv4Protocol ||
        subnet.second < 0 || subnet.second > 32 || maxHosts < 1) return {};

    const int prefix = subnet.second;
    const quint32 mask = prefix == 0 ? 0 : 0xffffffffU << (32 - prefix);
    const quint64 first = subnet.first.toIPv4Address() & mask;
    const quint64 count = quint64(1) << (32 - prefix);
    const quint64 start = first + (prefix <= 30 ? 1 : 0);
    const quint64 end = first + count - (prefix <= 30 ? 1 : 0);
    if (end - start > quint64(maxHosts)) return {};

    QStringList hosts;
    hosts.reserve(int(end - start));
    for (quint64 address = start; address < end; ++address)
        hosts.append(QHostAddress(quint32(address)).toString());
    return hosts;
}
