#pragma once

#define COF_INCLUDE_CATALOG
#include "mod_catalog.h"
#undef COF_INCLUDE_CATALOG

static cvar_t *cof_state;
static bool cof_granting;

int CofState()
{
    if (!cof_state || gpGlobals->maxClients != 1 || gpGlobals->deathmatch || gpGlobals->coop ||
        !g_pGameRules || g_pGameRules->IsMultiplayer())
        return 0;
    int state = (int)cof_state->value;
    return (state & COF_LOCAL) ? state : 0;
}

bool CofGranting()
{
    return cof_granting && (CofState() & COF_LOCAL);
}

static float CofMaxHealth(CBasePlayer *player)
{
    float cap = player->pev->max_health > 0 ? player->pev->max_health : 100;
    if (player->m_iHealthCap == 1 && cap > 80) return 80;
    if (player->m_iHealthCap == 2 && cap > 66) return 66;
    return cap;
}

static int CofSupply(CBasePlayer *player, int flags)
{
    int guns = 0;
    for (int i = 0; i < MAX_ITEM_TYPES; ++i)
    {
        for (CBasePlayerItem *item = player->m_rgpPlayerItems[i]; item; item = item->m_pNext)
        {
            if (!item->GetWeaponPtr() || item->m_iId < 1 || item->m_iId >= MAX_WEAPONS || item->iMaxClip() <= 0)
                continue;
            CBasePlayerWeapon *gun = (CBasePlayerWeapon *)item;
            int ammo = gun->m_iPrimaryAmmoType;
            if ((flags & COF_AMMO) && ammo > 0 && ammo < MAX_AMMO_SLOTS && gun->iMaxAmmo1() > player->m_rgAmmo[ammo])
                player->m_rgAmmo[ammo] = gun->iMaxAmmo1();
            if ((flags & COF_MAGAZINE) && !gun->m_fInReload && gun->m_iClip < gun->iMaxClip())
                gun->m_iClip = gun->iMaxClip();
            ++guns;
        }
    }
    return guns;
}

static void CofPlayerFrame(CBasePlayer *player)
{
    int state = CofState();
    if (!(state & (COF_HEALTH | COF_STAMINA | COF_AMMO | COF_MAGAZINE)) || !player->IsAlive())
        return;
    if ((state & COF_HEALTH) && player->pev->health < CofMaxHealth(player))
        player->pev->health = CofMaxHealth(player);
    if (state & COF_STAMINA)
        player->m_fStamina = 100;
    if (state & (COF_AMMO | COF_MAGAZINE))
        CofSupply(player, state);
}

static void CofReport(const char *text)
{
    char line[192];
    snprintf(line, sizeof(line), "[COF] %s\n", text);
    g_engfuncs.pfnServerPrint(line);
}

static const cof_entry_t *CofFindEntry(const char *name)
{
    for (const auto &entry : cof_catalog)
        if (!stricmp(name, entry.id))
            return &entry;
    return NULL;
}

static bool CofSpawnPoint(CBasePlayer *player, Vector &spot, bool monster)
{
    UTIL_MakeVectors(Vector(0, player->pev->v_angle.y, 0));
    Vector from = player->pev->origin;
    spot = from + gpGlobals->v_forward * (monster ? 152 : 80);
    TraceResult trace;
    UTIL_TraceHull(from, spot, dont_ignore_monsters, human_hull, player->edict(), &trace);
    if (trace.fStartSolid || trace.fAllSolid || trace.flFraction < 1)
        return false;
    UTIL_TraceHull(spot, spot - Vector(0, 0, 128), dont_ignore_monsters, human_hull, player->edict(), &trace);
    if (trace.flFraction == 1 || trace.fStartSolid || trace.fAllSolid)
        return false;
    spot = trace.vecEndPos + Vector(0, 0, monster ? -32 : 0);
    return true;
}

static void CofCreate(CBasePlayer *player, const char *id, bool spawn)
{
    const cof_entry_t *entry = CofFindEntry(id);
    bool monster = false;
    if (!entry && spawn)
    {
        for (int i = 0; cof_enemies[i]; ++i)
            if (!stricmp(cof_enemies[i], id))
            {
                monster = true;
                id = cof_enemies[i];
                break;
            }
    }
    if (!entry && !monster)
        return CofReport("Unknown entity. Use cof_list with a name to search.");
    if (entry && entry->kind >= COF_REFERENCE)
        return CofReport("This entry requires map scripts or has no usable model.");
    if (entry) id = entry->id;
    if (spawn && !strcmp(id, "item_sodacan"))
        return CofReport("No world model for soda. Use cof_give item_sodacan.");
    Vector spot = player->pev->origin;
    if (spawn && !CofSpawnPoint(player, spot, monster))
        return CofReport("Face an open area with a level floor and try again.");

    char path[120], model[128];
    bool key = entry && entry->kind == COF_KEY;
    if (key)
    {
        snprintf(path, sizeof(path), "inventoryitems/%s.txt", id + 9);
        char field[] = "3dmdl";
        snprintf(model, sizeof(model), "%s", player->GetDescriptionFromItem(field, path));
        for (char *c = model; *c; ++c)
            if (*c == '\\') *c = '/';
        if (!model[0] || strstr(model, "..") || !strstr(model, ".mdl") || g_engfuncs.pfnGetFileSize(model) <= 0)
            return CofReport("The item model is missing from the Steam installation.");
        if (!spawn)
        {
            if (player->InventoryIsFull()) return CofReport("Inventory full. Drop an item first.");
            int ok = player->AddItemToInventory(ALLOC_STRING(path), ALLOC_STRING(model), ALLOC_STRING("item_key"));
            return CofReport(ok ? "Item added to inventory." : "The inventory rejected this item.");
        }
    }
    if (!spawn && entry->kind == COF_WEAPON && player->InventoryIsFull() && !player->HasNamedPlayerItem(id))
        return CofReport("Inventory full. Drop an item first.");
    if (!spawn && !strcmp(id, "item_sodacan"))
        return CofReport(player->TakeHealth(1, DMG_GENERIC) ? "Soda used." : "Health already full.");

    if (NUMBER_OF_ENTITIES() >= gpGlobals->maxEntities - 100)
        return CofReport("Too many entities on this map. No new entity created.");
    edict_t *ent = CREATE_NAMED_ENTITY(ALLOC_STRING(key ? "item_key" : id));
    if (FNullEnt(ent)) return CofReport("The engine could not create that entity.");
    ent->v.origin = spot;
    if (monster)
        ent->v.angles.y = player->pev->v_angle.y + 180;
    else
    {
        ent->v.spawnflags |= SF_NORESPAWN;
        if (!spawn) ent->v.iuser4 = 1;
        if (key)
        {
            ent->v.message = ALLOC_STRING(path);
            ent->v.model = ALLOC_STRING(model);
        }
    }
    if (DispatchSpawn(ent) < 0 || ent->free || (ent->v.flags & FL_KILLME))
    {
        if (!ent->free && !(ent->v.flags & FL_KILLME)) REMOVE_ENTITY(ent);
        return CofReport("Entity unavailable on this map.");
    }
    if (spawn) return CofReport("Spawned ahead of the player.");
    int oldAmmo[MAX_AMMO_SLOTS];
    memcpy(oldAmmo, player->m_rgAmmo, sizeof(oldAmmo));
    int pressed = player->m_afButtonPressed;
    player->m_afButtonPressed |= IN_USE;
    cof_granting = true;
    DispatchTouch(ent, player->edict());
    cof_granting = false;
    player->m_afButtonPressed = pressed;
    bool ammoChanged = memcmp(oldAmmo, player->m_rgAmmo, sizeof(oldAmmo)) != 0;
    if (!ent->free && !(ent->v.flags & FL_KILLME) && ent->v.owner != player->edict() &&
        !(ent->v.effects & EF_NODRAW) && !ammoChanged)
    {
        REMOVE_ENTITY(ent);
        return CofReport("Pickup refused. Check capacity and equipment.");
    }
    if (entry->kind == COF_ROUNDS && !ammoChanged)
        return CofReport("Already full or ammunition unavailable.");
    char result[128];
    snprintf(result, sizeof(result), "Added %s.", entry->name);
    CofReport(result);
}

static void CofCommand()
{
    if (!(CofState() & COF_LOCAL)) return CofReport("Available only in local single-player.");
    CBasePlayer *player = (CBasePlayer *)UTIL_PlayerByIndex(1);
    if (!player || !player->IsAlive() || player->m_iUsingComputerOrPhone)
        return CofReport("Return to active play first.");
    const char *cmd = CMD_ARGV(0);
    if (!stricmp(cmd, "cof_heal"))
    {
        if (player->pev->health < CofMaxHealth(player)) player->pev->health = CofMaxHealth(player);
        return CofReport("Health restored to the current limit.");
    }
    if (!stricmp(cmd, "cof_refill"))
        return CofReport(CofSupply(player, COF_MAGAZINE | COF_AMMO) ? "Carried weapons refilled." : "No compatible weapon in inventory.");
    if (!stricmp(cmd, "cof_status"))
    {
        char line[176];
        snprintf(line, sizeof(line), "Health %.0f   Stamina %.0f   Flags %d", player->pev->health, player->m_fStamina, CofState() & ~COF_LOCAL);
        CofReport(line);
        for (int i = 0; i < MAX_ITEM_TYPES; ++i)
            for (CBasePlayerItem *p = player->m_rgpPlayerItems[i]; p; p = p->m_pNext)
            {
                CBasePlayerWeapon *gun = (CBasePlayerWeapon *)p->GetWeaponPtr();
                if (!gun) continue;
                int a = gun->m_iPrimaryAmmoType;
                snprintf(line, sizeof(line), "%s   Clip %d   Reserve %d", STRING(p->pev->classname), gun->m_iClip,
                    (a > 0 && a < MAX_AMMO_SLOTS) ? player->m_rgAmmo[a] : 0);
                CofReport(line);
            }
        for (int i = 1; i < MAX_AMMO_SLOTS; ++i)
        {
            const char *name = CBasePlayerItem::AmmoInfoArray[i].pszName;
            if (!name || player->m_rgAmmo[i] <= 0) continue;
            snprintf(line, sizeof(line), "Ammo %s   %d", name, player->m_rgAmmo[i]);
            CofReport(line);
        }
        for (int i = 1; i <= 6; ++i)
            if (player->inventorySlot[i])
                CofReport(STRING(player->inventorySlot[i]));
        return;
    }
    if (CMD_ARGC() < 2 || CMD_ARGC() > 3)
        return CofReport("Use cof_give weapon_glock or cof_spawn monster_slower.");
    char id[96];
    int n = snprintf(id, sizeof(id), "%s%s%s", CMD_ARGV(1), CMD_ARGC() == 3 ? " " : "", CMD_ARGC() == 3 ? CMD_ARGV(2) : "");
    if (n < 1 || n >= (int)sizeof(id)) return CofReport("Invalid identifier.");
    CofCreate(player, id, !stricmp(cmd, "cof_spawn"));
}

void CofRegisterCommands()
{
    cof_state = CVAR_GET_POINTER("cof_local_state");
    const char *names[] = { "cof_give", "cof_spawn", "cof_heal", "cof_refill", "cof_status" };
    for (auto name : names) g_engfuncs.pfnAddServerCommand(name, CofCommand);
}
