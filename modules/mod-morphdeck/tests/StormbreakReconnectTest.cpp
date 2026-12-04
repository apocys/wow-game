/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "stormbreak_reconnect.h"
#include "gtest/gtest.h"

using namespace Stormbreak::Reconnect;

namespace
{
constexpr uint32 ArenaMap = 44;
}

TEST(StormbreakReconnect, OnArenaMapIsStranded)
{
    EXPECT_TRUE(IsStrandedInArena(ArenaMap, ArenaMap));
}

TEST(StormbreakReconnect, OffArenaMapIsNotStranded)
{
    EXPECT_FALSE(IsStrandedInArena(0, ArenaMap));
    EXPECT_FALSE(IsStrandedInArena(1, ArenaMap));
    EXPECT_FALSE(IsStrandedInArena(571, ArenaMap));
    EXPECT_FALSE(IsStrandedInArena(ArenaMap + 1, ArenaMap));
}
