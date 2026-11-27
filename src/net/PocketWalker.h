// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "types.h"

namespace melonDS::PocketWalker
{
bool Configure(void* instance, bool enabled, int port);
bool IsEnabled(void* instance);
void Reset(void* instance);
void Release(void* instance);
u8 Send(void* instance, const char* data, int length);
u8 Receive(void* instance, char* data, int capacity);
}
