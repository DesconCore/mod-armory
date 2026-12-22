/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Affero General Public License as published by the
 * Free Software Foundation; either version 3 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "Battleground.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "Player.h"
#include "ScriptMgr.h"
#include <unordered_map>

namespace
{
    // Total attack power as shown in game: base + mods, times multiplier.
    // Stock character_stats only stores the base field, which is why the
    // armory website could not show talent/aspect/equipment contributions.
    int32 GetTotalAttackPower(Player* player, bool ranged)
    {
        uint16 baseField = ranged ? UNIT_FIELD_RANGED_ATTACK_POWER : UNIT_FIELD_ATTACK_POWER;
        uint16 modsField = ranged ? UNIT_FIELD_RANGED_ATTACK_POWER_MODS : UNIT_FIELD_ATTACK_POWER_MODS;
        uint16 multField = ranged ? UNIT_FIELD_RANGED_ATTACK_POWER_MULTIPLIER : UNIT_FIELD_ATTACK_POWER_MULTIPLIER;

        int32 base = player->GetInt32Value(baseField);
        int32 posMod = static_cast<int16>(player->GetUInt16Value(modsField, 0));
        int32 negMod = static_cast<int16>(player->GetUInt16Value(modsField, 1));
        float multiplier = player->GetFloatValue(multField);
        if (multiplier <= 0.0f)
            multiplier = 1.0f;

        return static_cast<int32>((base + posMod - negMod) * multiplier);
    }

    uint32 GetRating(Player* player, CombatRating rating)
    {
        return player->GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + static_cast<uint16>(rating));
    }

    void SaveArmoryStats(Player* player)
    {
        if (!sConfigMgr->GetOption<bool>("Armory.Enabled", true))
            return;

        uint32 minLevel = sConfigMgr->GetOption<uint32>("Armory.MinLevel", 1);
        if (player->GetLevel() < minLevel)
            return;

        CharacterDatabase.Execute(
            "REPLACE INTO `armory_character_stats` ("
            "`guid`, `maxhealth`, `maxmana`, "
            "`strength`, `agility`, `stamina`, `intellect`, `spirit`, `armor`, "
            "`meleeMinDamage`, `meleeMaxDamage`, `meleeSpeed`, "
            "`offhandMinDamage`, `offhandMaxDamage`, `offhandSpeed`, "
            "`rangedMinDamage`, `rangedMaxDamage`, `rangedSpeed`, "
            "`attackPower`, `rangedAttackPower`, `spellPower`, `healingPower`, "
            "`hitRating`, `rangedHitRating`, `spellHitRating`, "
            "`critRating`, `rangedCritRating`, `spellCritRating`, "
            "`critPct`, `rangedCritPct`, `spellCritPct`, "
            "`hasteRating`, `rangedHasteRating`, `spellHasteRating`, "
            "`expertiseRating`, `armorPenetrationRating`, `resilienceRating`, "
            "`dodgePct`, `parryPct`, `blockPct`, `blockValue`, `defenseRating`, `manaRegen`, `manaRegenCasting`, "
            "`updatedAt`) VALUES ("
            "{}, {}, {}, "
            "{}, {}, {}, {}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, "
            "{}, {}, {}, {}, {}, {}, {}, "
            "UNIX_TIMESTAMP())",
            player->GetGUID().GetCounter(),
            player->GetMaxHealth(),
            player->GetMaxPower(POWER_MANA),
            static_cast<uint32>(player->GetStat(STAT_STRENGTH)),
            static_cast<uint32>(player->GetStat(STAT_AGILITY)),
            static_cast<uint32>(player->GetStat(STAT_STAMINA)),
            static_cast<uint32>(player->GetStat(STAT_INTELLECT)),
            static_cast<uint32>(player->GetStat(STAT_SPIRIT)),
            player->GetArmor(),
            player->GetFloatValue(UNIT_FIELD_MINDAMAGE),
            player->GetFloatValue(UNIT_FIELD_MAXDAMAGE),
            static_cast<uint32>(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME)),
            player->GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE),
            player->GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE),
            static_cast<uint32>(player->GetFloatValue(UNIT_FIELD_BASEATTACKTIME + 1)),
            player->GetFloatValue(UNIT_FIELD_MINRANGEDDAMAGE),
            player->GetFloatValue(UNIT_FIELD_MAXRANGEDDAMAGE),
            static_cast<uint32>(player->GetFloatValue(UNIT_FIELD_RANGEDATTACKTIME)),
            GetTotalAttackPower(player, false),
            GetTotalAttackPower(player, true),
            player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + SPELL_SCHOOL_HOLY),
            player->GetInt32Value(PLAYER_FIELD_MOD_HEALING_DONE_POS),
            GetRating(player, CR_HIT_MELEE),
            GetRating(player, CR_HIT_RANGED),
            GetRating(player, CR_HIT_SPELL),
            GetRating(player, CR_CRIT_MELEE),
            GetRating(player, CR_CRIT_RANGED),
            GetRating(player, CR_CRIT_SPELL),
            player->GetFloatValue(PLAYER_CRIT_PERCENTAGE),
            player->GetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE),
            player->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + 1),
            GetRating(player, CR_HASTE_MELEE),
            GetRating(player, CR_HASTE_RANGED),
            GetRating(player, CR_HASTE_SPELL),
            GetRating(player, CR_EXPERTISE),
            GetRating(player, CR_ARMOR_PENETRATION),
            GetRating(player, CR_CRIT_TAKEN_SPELL),
            player->GetFloatValue(PLAYER_DODGE_PERCENTAGE),
            player->GetFloatValue(PLAYER_PARRY_PERCENTAGE),
            player->GetFloatValue(PLAYER_BLOCK_PERCENTAGE),
            player->GetUInt32Value(PLAYER_SHIELD_BLOCK),
            GetRating(player, CR_DEFENSE_SKILL),
            // POWER_MANA is 0, so mana regen lives in the base fields
            // themselves; +1 would read rage regen, which is always 0.
            player->GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + POWER_MANA),
            player->GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + POWER_MANA));
    }
    // Arena match history (armory_arena_history).
    //
    // OnBattlegroundEnd runs after Arena::EndBattleground has already
    // applied and saved the new team ratings, so the ratings from before
    // the match are captured in OnArenaStart and kept here, keyed by the
    // battleground instance id, until the match ends.
    struct PendingArenaMatch
    {
        uint32 allianceRatingBefore = 0;
        uint32 hordeRatingBefore = 0;
        bool hasAllianceRating = false;
        bool hasHordeRating = false;
        uint32 startTimeAtGatesOpen = 0;
    };

    std::unordered_map<uint32, PendingArenaMatch>& PendingArenaMatches()
    {
        static std::unordered_map<uint32, PendingArenaMatch> pending;
        return pending;
    }

    bool ArenaHistoryEnabled()
    {
        return sConfigMgr->GetOption<bool>("Armory.Enabled", true)
            && sConfigMgr->GetOption<bool>("Armory.ArenaHistory", true);
    }

    void CaptureArenaRatings(Battleground* bg)
    {
        if (!ArenaHistoryEnabled() || !bg->isArena() || !bg->isRated())
            return;

        PendingArenaMatch pending;
        pending.startTimeAtGatesOpen = bg->GetStartTime();
        if (ArenaTeam* team = sArenaTeamMgr->GetArenaTeamById(bg->GetArenaTeamIdForTeam(TEAM_ALLIANCE)))
        {
            pending.allianceRatingBefore = team->GetRating();
            pending.hasAllianceRating = true;
        }
        if (ArenaTeam* team = sArenaTeamMgr->GetArenaTeamById(bg->GetArenaTeamIdForTeam(TEAM_HORDE)))
        {
            pending.hordeRatingBefore = team->GetRating();
            pending.hasHordeRating = true;
        }
        PendingArenaMatches()[bg->GetInstanceID()] = pending;
    }

    void RecordArenaMatch(Battleground* bg, TeamId winnerTeamId)
    {
        auto pendingItr = PendingArenaMatches().find(bg->GetInstanceID());
        PendingArenaMatch pending;
        if (pendingItr != PendingArenaMatches().end())
        {
            pending = pendingItr->second;
            PendingArenaMatches().erase(pendingItr);
        }

        if (!ArenaHistoryEnabled() || !bg->isArena() || !bg->isRated())
            return;

        // A draw (time limit) has no winner; both teams lose rating.
        // The horde team is stored in the winner columns and the
        // alliance team in the loser columns, with isDraw = 1, so the
        // website can still find the match from either team.
        bool const isDraw = winnerTeamId == TEAM_NEUTRAL;
        TeamId const winnerSide = isDraw ? TEAM_HORDE : winnerTeamId;
        TeamId const loserSide = Battleground::GetOtherTeamId(winnerSide);

        ArenaTeam* winnerTeam = sArenaTeamMgr->GetArenaTeamById(bg->GetArenaTeamIdForTeam(winnerSide));
        ArenaTeam* loserTeam = sArenaTeamMgr->GetArenaTeamById(bg->GetArenaTeamIdForTeam(loserSide));
        if (!winnerTeam || !loserTeam || winnerTeam == loserTeam)
            return;

        uint32 const winnerRatingAfter = winnerTeam->GetRating();
        uint32 const loserRatingAfter = loserTeam->GetRating();
        // If the start of the match was not captured (for example the
        // module was enabled mid-match), fall back to the final rating
        // so the row is still recorded with a zero change.
        uint32 const winnerRatingBefore = (winnerSide == TEAM_ALLIANCE ? pending.hasAllianceRating : pending.hasHordeRating)
            ? (winnerSide == TEAM_ALLIANCE ? pending.allianceRatingBefore : pending.hordeRatingBefore)
            : winnerRatingAfter;
        uint32 const loserRatingBefore = (loserSide == TEAM_ALLIANCE ? pending.hasAllianceRating : pending.hasHordeRating)
            ? (loserSide == TEAM_ALLIANCE ? pending.allianceRatingBefore : pending.hordeRatingBefore)
            : loserRatingAfter;

        // GetStartTime() counts from battleground creation, including
        // preparation; the value captured when the gates opened is
        // subtracted so duration is the fight itself.
        uint32 const duration = bg->GetStartTime() > pending.startTimeAtGatesOpen
            ? (bg->GetStartTime() - pending.startTimeAtGatesOpen) / 1000
            : 0;

        std::string winnerName = winnerTeam->GetName();
        std::string loserName = loserTeam->GetName();
        CharacterDatabase.EscapeString(winnerName);
        CharacterDatabase.EscapeString(loserName);

        CharacterDatabase.Execute(
            "INSERT INTO `armory_arena_history` ("
            "`matchTime`, `arenaType`, `mapId`, `duration`, `isDraw`, "
            "`winnerTeamId`, `winnerTeamName`, `winnerRatingBefore`, `winnerRatingAfter`, `winnerRatingChange`, "
            "`loserTeamId`, `loserTeamName`, `loserRatingBefore`, `loserRatingAfter`, `loserRatingChange`) "
            "VALUES (UNIX_TIMESTAMP(), {}, {}, {}, {}, {}, '{}', {}, {}, {}, {}, '{}', {}, {}, {})",
            static_cast<uint32>(bg->GetArenaType()),
            bg->GetMapId(),
            duration,
            isDraw ? 1 : 0,
            winnerTeam->GetId(),
            winnerName,
            winnerRatingBefore,
            winnerRatingAfter,
            static_cast<int32>(winnerRatingAfter) - static_cast<int32>(winnerRatingBefore),
            loserTeam->GetId(),
            loserName,
            loserRatingBefore,
            loserRatingAfter,
            static_cast<int32>(loserRatingAfter) - static_cast<int32>(loserRatingBefore));
    }
}

class ArmoryPlayerScript : public PlayerScript
{
public:
    ArmoryPlayerScript()
        : PlayerScript("ArmoryPlayerScript", { PLAYERHOOK_ON_LOGOUT, PLAYERHOOK_ON_SAVE }) { }

    void OnPlayerLogout(Player* player) override
    {
        SaveArmoryStats(player);
    }

    void OnPlayerSave(Player* player) override
    {
        // Keep the website fresh for long sessions too, not only on logout.
        // PlayerSave.Stats.SaveOnlyOnLogout does not affect this hook.
        if (sConfigMgr->GetOption<bool>("Armory.SaveOnPlayerSave", true))
            SaveArmoryStats(player);
    }
};

class ArmoryArenaScript : public ArenaScript
{
public:
    ArmoryArenaScript()
        : ArenaScript("ArmoryArenaScript", { ARENAHOOK_ON_ARENA_START }) { }

    void OnArenaStart(Battleground* bg) override
    {
        CaptureArenaRatings(bg);
    }
};

class ArmoryBattlegroundScript : public AllBattlegroundScript
{
public:
    ArmoryBattlegroundScript()
        : AllBattlegroundScript("ArmoryBattlegroundScript",
            { ALLBATTLEGROUNDHOOK_ON_BATTLEGROUND_END, ALLBATTLEGROUNDHOOK_ON_BATTLEGROUND_DESTROY }) { }

    void OnBattlegroundEnd(Battleground* bg, TeamId winnerTeamId) override
    {
        RecordArenaMatch(bg, winnerTeamId);
    }

    void OnBattlegroundDestroy(Battleground* bg) override
    {
        // Match never ended normally: drop the captured ratings.
        PendingArenaMatches().erase(bg->GetInstanceID());
    }
};

void AddSC_Armory()
{
    new ArmoryPlayerScript();
    new ArmoryArenaScript();
    new ArmoryBattlegroundScript();
}
