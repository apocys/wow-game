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

#include "morphdeck_creatures.h"
#include "morphdeck_larder.h"
#include "gtest/gtest.h"

using namespace MorphDeck;

// --- C.3: ids are a frozen contract with 2026_09_14_03_morphdeck_hollow_larder.sql ---

TEST(MorphdeckLarder, IdsMatchWorldSql)
{
    EXPECT_EQ(Larder::MapId, 36u);
    EXPECT_EQ(Larder::NpcLarderKeeper, 900155u);
    EXPECT_EQ(Larder::NpcBroodmother, 900156u);
    EXPECT_EQ(Larder::NpcFadingKit, 900157u);
    EXPECT_EQ(Larder::NpcLarderEcho, 900158u);
    EXPECT_EQ(Larder::NpcLarderVault, 900159u);
    EXPECT_EQ(Larder::NpcKitKept, 900161u);
    EXPECT_NE(Larder::NpcKitKept, Larder::NpcLarderEcho); // rooms and kits count on different proxies
    EXPECT_EQ(Larder::QuestPortionControl, 900028u);
    EXPECT_EQ(Larder::QuestFadingKits, 900029u);
    EXPECT_EQ(Larder::QuestBroodmother, 900030u);
    EXPECT_EQ(Larder::GoWardLock1, 900510u);
    EXPECT_EQ(Larder::GoWardLock3, 900512u);
}

// The Larder phase must not collide with the normal world phase.
TEST(MorphdeckLarder, PhaseIsPrivate)
{
    EXPECT_EQ(Larder::LarderPhase & 1u, 0u);
}

// Every room creature is a roster creature (absorbable), rooms don't share
// creatures, and each room has its own door.
TEST(MorphdeckLarder, RoomsAreRosterCreaturesAndDisjoint)
{
    for (Larder::Room const& room : Larder::Rooms)
    {
        for (uint32 entry : room.order)
        {
            EXPECT_TRUE(Creatures::IsRosterEntry(entry)) << entry;
            EXPECT_EQ(Larder::FindRoomByEntry(entry), &room) << entry;
        }
        EXPECT_EQ(Larder::FindRoomByDoor(room.door), &room);
    }
    EXPECT_NE(Larder::Rooms[0].door, Larder::Rooms[1].door);
    EXPECT_NE(Larder::Rooms[1].door, Larder::Rooms[2].door);
    EXPECT_EQ(Larder::FindRoomByEntry(900150), nullptr);   // Hungerling: not a Larder creature
    EXPECT_EQ(Larder::FindRoomByDoor(13965), nullptr);     // vanilla Factory Door
}

// Smallest-first is the entire gimmick: the exact sequence advances, anything
// else is kept-but-out-of-order, and a cleared room stays cleared.
TEST(MorphdeckLarder, PortionControlOrder)
{
    Larder::Room const& room = Larder::Rooms[0];
    Larder::RoomProgress p;

    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[1]), Larder::AbsorbOutcome::OutOfOrder);
    EXPECT_EQ(p.done, 0u);
    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[0]), Larder::AbsorbOutcome::Advanced);
    EXPECT_EQ(p.done, 1u);
    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[0]), Larder::AbsorbOutcome::OutOfOrder); // respawned filler
    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[2]), Larder::AbsorbOutcome::OutOfOrder);
    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[1]), Larder::AbsorbOutcome::Advanced);
    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[2]), Larder::AbsorbOutcome::RoomCleared);
    EXPECT_EQ(p.done, 3u);
    EXPECT_EQ(Larder::OnRoomAbsorb(&room, p, room.order[0]), Larder::AbsorbOutcome::AlreadyCleared);
    EXPECT_EQ(Larder::OnRoomAbsorb(nullptr, p, 900001), Larder::AbsorbOutcome::NotInLarder);
}

// Broodmother: untouchable until all kits are preserved; a killed kit never counts.
TEST(MorphdeckLarder, BroodmotherShieldedByKits)
{
    Larder::BossState s;
    EXPECT_FALSE(Larder::BroodmotherVulnerable(s));
    s.kitsPreserved = Larder::KitCount - 1;
    EXPECT_FALSE(Larder::BroodmotherVulnerable(s));
    s.kitsPreserved = Larder::KitCount;
    EXPECT_TRUE(Larder::BroodmotherVulnerable(s));
    s.broodmotherPreserved = true;
    EXPECT_FALSE(Larder::BroodmotherVulnerable(s));
    EXPECT_FALSE(Larder::KitDeathCounts());
}

// Boss + kits preserve as Bunbelle; everything else is itself.
TEST(MorphdeckLarder, VariantsAliasToBunbelle)
{
    EXPECT_EQ(Larder::AbsorbAlias(Larder::NpcBroodmother), Larder::BunbelleEntry);
    EXPECT_EQ(Larder::AbsorbAlias(Larder::NpcFadingKit), Larder::BunbelleEntry);
    EXPECT_EQ(Larder::AbsorbAlias(900001u), 900001u);
    EXPECT_EQ(Larder::AbsorbAlias(Larder::NpcLarderKeeper), Larder::NpcLarderKeeper);
    EXPECT_TRUE(Creatures::IsRosterEntry(Larder::AbsorbAlias(Larder::NpcFadingKit)));
    EXPECT_FALSE(Creatures::IsRosterEntry(Larder::NpcFadingKit));
}

// The party reward is the Bunbelle family's fragment, and more than one.
TEST(MorphdeckLarder, PartyRewardIsBunbelleFragment)
{
    Creatures::CreatureDef const* bunbelle = Creatures::FindByEntry(900117);
    ASSERT_NE(bunbelle, nullptr);
    EXPECT_EQ(Larder::BroodmotherFragmentId, bunbelle->fragmentId);
    EXPECT_GE(Larder::PartyFragmentBonus, 1u);
}
