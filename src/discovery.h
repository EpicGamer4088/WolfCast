#pragma once

#include <QStringList>

namespace Discovery {

// Returns no hosts for invalid IPv4 subnets or ranges larger than maxHosts.
QStringList hostsForSubnet(const QString &cidr, int maxHosts);

} // namespace Discovery
