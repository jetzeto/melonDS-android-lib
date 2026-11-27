#include <enet/enet.h>
#include <cassert>
#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>
#include "net/PocketWalker.h"

using namespace melonDS;
namespace PW = melonDS::PocketWalker;
using Clock = std::chrono::steady_clock;

int main(int argc, char** argv)
{
    assert(argc == 2 && enet_initialize() == 0);
    // Reserve an available test port rather than occupying the default service.
    ENetSocket reserve = enet_socket_create(ENET_SOCKET_TYPE_STREAM);
    ENetAddress addr{ENET_HOST_ANY, 0};
    assert(enet_socket_bind(reserve, &addr) == 0);
    assert(enet_socket_get_address(reserve, &addr) == 0);
    const int port = addr.port;
    enet_socket_destroy(reserve);
    int owner = 1;
    char buffer[256]{};
    assert(!PW::Configure(&owner, true, 0));
    assert(!PW::Configure(&owner, true, 65536));
    assert(!PW::IsEnabled(&owner));
    assert(PW::Receive(&owner, buffer, sizeof(buffer)) == 0);
    assert(PW::Configure(&owner, true, port));
    // PocketWalker connects before the guest's first IR receive/send command.
    ENetSocket earlyClient = enet_socket_create(ENET_SOCKET_TYPE_STREAM);
    assert(enet_address_set_host_ip(&addr, argv[1]) == 0);
    addr.port = port;
    if (enet_socket_connect(earlyClient, &addr) < 0)
    {
        std::cerr << "FAIL: listener unavailable before first guest IR poll\n";
        enet_socket_destroy(earlyClient);
        PW::Release(&owner);
        enet_deinitialize();
        return 2;
    }
    enet_socket_destroy(earlyClient);
    auto before = Clock::now();
    for (int i = 0; i < 1000; ++i) assert(PW::Receive(&owner, buffer, sizeof(buffer)) == 0);
    assert(Clock::now() - before < std::chrono::seconds(1));

    for (int connection = 0; connection < 2; ++connection)
    {
        ENetSocket client = enet_socket_create(ENET_SOCKET_TYPE_STREAM);
        assert(enet_address_set_host_ip(&addr, argv[1]) == 0);
        addr.port = port;
        assert(enet_socket_connect(client, &addr) == 0);
        assert(enet_socket_set_option(client, ENET_SOCKOPT_NONBLOCK, 1) == 0);
        const char packet[] = {0x5e, 0x01, 0x02, 0x03, 0x7f};
        ENetBuffer bytes{};
        bytes.data = const_cast<char*>(packet);
        bytes.dataLength = sizeof(packet);
        assert(enet_socket_send(client, nullptr, &bytes, 1) == sizeof(packet));
        int count = 0;
        const auto deadline = Clock::now() + std::chrono::seconds(2);
        while (!count && Clock::now() < deadline)
        {
            count = PW::Receive(&owner, buffer, sizeof(buffer));
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        assert(count == sizeof(packet) && !std::memcmp(buffer, packet, count));
        assert(PW::Send(&owner, packet, sizeof(packet)) == sizeof(packet));
        count = 0;
        while (!count && Clock::now() < deadline)
        {
            ENetBuffer incoming{};
            incoming.data = buffer;
            incoming.dataLength = sizeof(buffer);
            count = enet_socket_receive(client, nullptr, &incoming, 1);
            assert(count >= 0);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        assert(count == sizeof(packet) && !std::memcmp(buffer, packet, count));
        assert(PW::Send(&owner, packet, 256) == 0);
        enet_socket_destroy(client);
        PW::Receive(&owner, buffer, sizeof(buffer));
        // Reset closes the connection but retains this instance's configuration.
        PW::Reset(&owner);
        assert(PW::IsEnabled(&owner));
    }
    PW::Release(&owner);
    assert(!PW::IsEnabled(&owner));
    assert(PW::Configure(&owner, false, 8081));
    assert(PW::Receive(&owner, buffer, sizeof(buffer)) == 0);
    enet_deinitialize();
    std::cout << "PASS PocketWalker TCP before first guest poll, late connection, bidirectional bytes, reset/reconnect, disabled mode and port validation: " << argv[1] << '\n';
}
