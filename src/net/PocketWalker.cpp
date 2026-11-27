// SPDX-License-Identifier: GPL-3.0-or-later
#include "PocketWalker.h"
#include "IRTransport.h"
#include <memory>
#include <mutex>
#include <unordered_map>

namespace melonDS::PocketWalker
{
namespace
{
struct Context
{
    u16 Port;
    std::unique_ptr<IRTransport> Transport;
    IRTransport& Get()
    {
        if (!Transport)
        {
            IRSettings settings;
            settings.Mode = IRMode::TCP;
            settings.Server = true;
            settings.SelfPort = Port;
            Transport = std::make_unique<IRTransport>(settings);
        }
        return *Transport;
    }
};
std::mutex Mutex;
std::unordered_map<void*, Context> Contexts;
}

bool Configure(void* instance, bool enabled, int port)
{
    std::lock_guard lock(Mutex);
    Contexts.erase(instance);
    if (!instance || (enabled && (port < 1024 || port > 65535))) return false;
    if (enabled)
    {
        auto [it, inserted] = Contexts.emplace(instance, Context{static_cast<u16>(port), {}});
        return it->second.Get().ListenTCP();
    }
    return true;
}
bool IsEnabled(void* instance)
{
    std::lock_guard lock(Mutex);
    return Contexts.count(instance) != 0;
}
void Reset(void* instance)
{
    std::lock_guard lock(Mutex);
    const auto it = Contexts.find(instance);
    if (it != Contexts.end()) it->second.Get().ResetTCP();
}
void Release(void* instance)
{
    std::lock_guard lock(Mutex);
    Contexts.erase(instance);
}
u8 Send(void* instance, const char* data, int length)
{
    std::lock_guard lock(Mutex);
    const auto it = Contexts.find(instance);
    return it == Contexts.end() ? 0 : it->second.Get().Send(data, length);
}
u8 Receive(void* instance, char* data, int capacity)
{
    std::lock_guard lock(Mutex);
    const auto it = Contexts.find(instance);
    return it == Contexts.end() ? 0 : it->second.Get().Receive(data, capacity);
}
}
