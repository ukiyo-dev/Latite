#pragma once

#include "NetworkConnection.h"
#include "mc/Util.h"
#include "RemoteConnectorComposite.h"

namespace SDK {
    class NetworkSystem {
    public:
        CLASS_FIELD(RemoteConnectorComposite*, remoteConnector, 0x120);

        [[nodiscard]] NetworkConnection* getClientConnection() {
            const auto& connections = hat::member_at<std::vector<std::unique_ptr<NetworkConnection>>>(this, 0xE0);
            return connections.empty() ? nullptr : connections.front().get();
        }
    };
}
