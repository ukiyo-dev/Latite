#include "pch.h"
#include "PingDisplay.h"
#include "client/event/Eventing.h"
#include "client/event/events/LeaveGameEvent.h"
#include "client/event/events/TickEvent.h"
#include "mc/common/client/game/ClientInstance.h"
#include "mc/common/network/PacketSender.h"
#include "mc/common/network/RemoteConnectorComposite.h"
#include "mc/common/world/Minecraft.h"

PingDisplay::PingDisplay()
    : TextModule("PingDisplay", LocalizeString::get("client.textmodule.pingDisplay.name"),
                 LocalizeString::get("client.textmodule.pingDisplay.desc"), HUD) {
    this->suffix = TextValue(L" ms");

    listen<TickEvent>(&PingDisplay::onTick);
    listen<LeaveGameEvent>(&PingDisplay::onLeaveGame, true);
}

void PingDisplay::onTick(Event& ev) {
    auto* level = static_cast<TickEvent&>(ev).getLevel();
    auto* client = SDK::ClientInstance::get();
    if (!level || !client || !client->minecraft || client->minecraft->getLevel() != level ||
        !client->getLocalPlayer()) {
        ping.store(0);
        return;
    }

    auto* sender = client->packetSender;
    if (!sender || sender->mode != 0 || !sender->networkSystem) {
        ping.store(0);
        return;
    }

    auto* info = SDK::RemoteConnectorComposite::getConnectionInfo();
    if (!info || info->hostIpAddress.empty()) {
        ping.store(0);
        return;
    }

    auto* connection = sender->networkSystem->getClientConnection();
    auto* peer = connection && !connection->shouldSkip ? connection->networkPeer : nullptr;
    ping.store(peer ? static_cast<int>(peer->getNetworkStatus().currentPing) : 0);
}

std::wstringstream PingDisplay::text(bool, bool) {
    std::wstringstream wss;
    wss << ping.load();
    return wss;
}
