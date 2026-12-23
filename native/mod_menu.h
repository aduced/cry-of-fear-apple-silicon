#pragma once
#include "server.h"
#include "pm_local.h"
#include "const.h"
#define COF_INCLUDE_CATALOG
#include "mod_catalog.h"

enum { PAGE_PLAYER, PAGE_VISUAL, PAGE_ITEMS, PAGE_CONSOLE, PAGE_SETTINGS, PAGE_COUNT };
enum { ACT_CLOSE = 1, ACT_RESET, ACT_HEAL, ACT_REFILL, ACT_DOWN, ACT_UP, ACT_PREV, ACT_NEXT, ACT_CLEAR, ACT_RUN,
    ACT_TAB = 20, ACT_TOGGLE = 40, ACT_ITEM = 100 };
enum { PAGE_ROWS = 7 };
typedef struct {
    int texture;
    float ratio;
    byte widths[768];
} cof_font_t;
typedef struct { int id, x, y, w, h; } cof_area_t;

static struct {
    qboolean open;
    int page, bits, offset, speed;
    char search[48], notice[128];
    double until;
    cof_area_t areas[32];
    int count;
    float left, top, scale;
    cof_font_t text, title;
    int backdrop;
    convar_t *state;
} cm;

static const char *const cof_pages[] = { "Player", "Visuals", "Weapons & Items", "Console", "Settings" };
static const char *const cof_options[] = {
    "God mode", "Infinite health", "Infinite stamina", "Infinite ammo", "No reload", "Noclip", "One-hit kill",
    "Enemy ESP", "Item and weapon ESP", "Fullbright", "Disable fog"
};
static const char *const cof_details[] = {
    "Ignore incoming damage", "Maintain current health limit", "Run without tiring",
    "Keep reserves full", "Keep magazines full", "Move through walls", "Ordinary enemies only",
    "Mark living enemies through walls", "Mark loose pickups through walls", "Disable world lightmaps", "Clear distance fog"
};

static qboolean CofAllowed(void)
{
    return cls.state == ca_active && cls.signon == SIGNONS && !cls.demoplayback &&
        !cls.changelevel && !cl.background && cl.maxclients == 1 && SV_Active() &&
        svs.maxclients == 1 && !sv.background && svs.clients && svs.clients[0].state == cs_spawned &&
        svgame.globals && !svgame.globals->deathmatch && !svgame.globals->coop &&
        NET_IsLocalAddress(svs.clients[0].netchan.remote_address) &&
        svgame.edicts && !svgame.edicts[1].free && svgame.edicts[1].pvPrivateData &&
        !Q_stristr(sv.name, "c_game_menu") && Q_stricmp(sv.name, "c_loadgame") &&
        Q_stricmp(sv.name, "c_server_settings") && Q_stricmp(sv.name, "c_difficulty_settings");
}

static void CofSync(void)
{
    int value = CofAllowed() ? cm.bits | COF_LOCAL : 0;
    if (cm.state && cm.state->value != value)
    {
        char buf[16];
        Q_snprintf(buf, sizeof(buf), "%d", value);
        Cvar_FullSet("cof_local_state", buf, FCVAR_READ_ONLY);
    }
}

qboolean CofCaptureConsole(void)
{
    return cm.open && cls.key_dest == key_console;
}

static void CofNotice(const char *s)
{
    Q_strncpy(cm.notice, s, sizeof(cm.notice));
    COM_RemoveLineFeed(cm.notice, sizeof(cm.notice));
    cm.until = host.realtime + 3;
}

static void CofReset(void)
{
    cm.bits = 0;
    cm.speed = 100;
    CofSync();
    CofNotice("All cheats off. Movement restored.");
}

static void CofPage(int page)
{
    cm.page = page;
    cm.count = 0;
    cm.until = 0;
    Key_EnableTextInput(page == PAGE_CONSOLE || page == PAGE_ITEMS, false);
}

static void CofClose(void)
{
    if (!cm.open) return;
    Key_ClearStates();
    cm.open = false;
    cm.count = 0;
    con.showlines = con.vislines = 0;
    Con_ClearNotify();
    if (cls.key_dest == key_console) Key_SetKeyDest(key_game);
}

void CofDisconnect(void)
{
    CofClose();
    cm.bits = cm.offset = cm.page = 0;
    cm.speed = 100;
    cm.search[0] = 0;
    if (cm.state && cm.state->value) Cvar_FullSet("cof_local_state", "0", FCVAR_READ_ONLY);
}

static void CofToggle(void)
{
    if (cm.open) return CofClose();
    if (!CofAllowed() || cls.key_dest != key_game || host.mouse_visible || host.textmode) return;
    Key_ClearStates();
    cm.open = true;
    Key_SetKeyDest(key_console);
    Con_ClearSelection();
    con.showlines = con.vislines = 0;
    Platform_GetMousePos(&con.mouse_x, &con.mouse_y);
    CofPage(cm.page);
    CofSync();
}

static qboolean CofMatches(const cof_entry_t *e, const char *s)
{
    return !s[0] || Q_stristr(e->id, s) || Q_stristr(e->name, s);
}

static void CofList(void)
{
    if (!CofAllowed()) return;
    const char *s = Cmd_Argv(1);
    for (int i = 0; i < ARRAYSIZE(cof_catalog); ++i)
    {
        const cof_entry_t *e = &cof_catalog[i];
        if (e->kind < COF_REFERENCE && CofMatches(e, s))
            Con_Printf("%s   %s\n", e->id, e->name);
    }
    for (int i = 0; cof_enemies[i]; ++i)
        if (!s[0] || Q_stristr(cof_enemies[i], s))
            Con_Printf("%s\n", cof_enemies[i]);
}

static void CofInit(void)
{
    cm.state = Cvar_Get("cof_local_state", "0", FCVAR_READ_ONLY, "Local single-player options");
    cm.speed = 100;
    Cmd_AddRestrictedCommand("cof_menu", CofToggle, "Show single-player options");
    Cmd_AddRestrictedCommand("cof_reset", CofReset, "Turn off all menu cheats");
    Cmd_AddRestrictedCommand("cof_list", CofList, "Search item and enemy identifiers");
}

void CofRunMove(struct playermove_s *move, qboolean server)
{
    int type = move->movetype;
    float speed = move->clientmaxspeed, limit = move->maxspeed;
    qboolean change = (cm.speed != 100 || (cm.bits & COF_NOCLIP)) && !move->multiplayer &&
        !move->dead && type == MOVETYPE_WALK && !(move->flags & FL_FROZEN) && CofAllowed();
    if (change)
    {
        float scale = cm.speed * 0.01f;
        move->clientmaxspeed *= scale;
        if (scale > 1) move->maxspeed *= scale;
        if (cm.bits & COF_NOCLIP)
        {
            move->movetype = MOVETYPE_NOCLIP;
            move->cmd.forwardmove *= scale;
            move->cmd.sidemove *= scale;
            move->cmd.upmove *= scale;
        }
    }
    if (server) svgame.dllFuncs.pfnPM_Move(move, true);
    else clgame.dllFuncs.pfnPlayerMove(move, false);
    if (change)
    {
        if (cm.bits & COF_NOCLIP) move->movetype = type;
        move->clientmaxspeed = speed;
        move->maxspeed = limit;
    }
}

void CofRenderView(void)
{
    CofSync();
    if (cm.open && (!CofAllowed() || cls.key_dest != key_console))
        CofClose();
    if (!(cm.bits & (COF_BRIGHT | COF_NOFOG)) || !CofAllowed())
    {
        V_RenderView();
        return;
    }
    convar_t *light = (cm.bits & COF_BRIGHT) ? Cvar_FindVar("r_fullbright") : NULL;
    convar_t *fog = (cm.bits & COF_NOFOG) ? Cvar_FindVar("gl_fog") : NULL;
    float oldLight = light ? light->value : 0, oldFog = fog ? fog->value : 0;
    if (light) light->value = 1;
    if (fog) fog->value = 0;
    V_RenderView();
    if (light) light->value = oldLight;
    if (fog) fog->value = oldFog;
}

static int CofResults(void)
{
    int n = 0;
    for (int i = 0; i < ARRAYSIZE(cof_catalog); ++i)
        if (CofMatches(&cof_catalog[i], cm.search)) ++n;
    return n;
}

static void CofScroll(int delta)
{
    int last = Q_max(0, CofResults() - PAGE_ROWS);
    cm.offset = bound(0, cm.offset + delta, last);
    cm.count = 0;
}

static void CofAction(int id)
{
    if (!CofAllowed()) return;
    if (id >= ACT_ITEM && id < ACT_ITEM + ARRAYSIZE(cof_catalog))
    {
        const cof_entry_t *e = &cof_catalog[id - ACT_ITEM];
        if (e->kind < COF_REFERENCE) Cbuf_AddTextf("cof_give %s\n", e->id);
        return;
    }
    if (id >= ACT_TOGGLE && id < ACT_TOGGLE + ARRAYSIZE(cof_options))
    {
        cm.bits ^= 1 << (id - ACT_TOGGLE);
        CofSync();
        return;
    }
    if (id >= ACT_TAB && id < ACT_TAB + PAGE_COUNT)
        return CofPage(id - ACT_TAB);
    switch (id)
    {
    case ACT_CLOSE: CofClose(); break;
    case ACT_RESET: CofReset(); break;
    case ACT_HEAL: Cbuf_AddText("cof_heal\n"); break;
    case ACT_REFILL: Cbuf_AddText("cof_refill\n"); break;
    case ACT_DOWN: cm.speed = Q_max(25, cm.speed - 25); break;
    case ACT_UP: cm.speed = Q_min(300, cm.speed + 25); break;
    case ACT_PREV: CofScroll(-PAGE_ROWS); break;
    case ACT_NEXT: CofScroll(PAGE_ROWS); break;
    case ACT_CLEAR: cm.search[0] = 0; CofScroll(0); break;
    case ACT_RUN: Key_Console(K_ENTER); break;
    }
}

static qboolean CofOver(int x, int y, int w, int h)
{
    float mx = (con.mouse_x - cm.left) / cm.scale, my = (con.mouse_y - cm.top) / cm.scale;
    return mx >= x && my >= y && mx < x + w && my < y + h;
}

qboolean CofKey(int key, int down, qboolean repeated)
{
    if (key == K_F6 && (cm.open || (cls.key_dest == key_game && CofAllowed())))
    {
        if (down && !repeated) CofToggle();
        return true;
    }
    if (!cm.open) return false;
    if (!down) return true;
    if (key == K_ESCAPE || key == 96 || key == '~')
    {
        if (!repeated) CofClose();
        return true;
    }
    if (key == K_MOUSE1)
    {
        if (!repeated)
            for (int i = 0; i < cm.count; ++i)
            {
                const cof_area_t *a = &cm.areas[i];
                if (CofOver(a->x, a->y, a->w, a->h)) { CofAction(a->id); break; }
            }
        return true;
    }
    if (cm.page == PAGE_CONSOLE)
    {
        if (key != K_MOUSE2 && key != K_MOUSE3) Key_Console(key);
        return true;
    }
    if (key == K_TAB || key == K_LEFTARROW || key == K_RIGHTARROW)
    {
        int step = (key == K_LEFTARROW || Key_IsDown(K_SHIFT)) ? -1 : 1;
        CofPage((cm.page + PAGE_COUNT + step) % PAGE_COUNT);
    }
    else if (cm.page == PAGE_ITEMS)
    {
        int n = Q_strlen(cm.search);
        if (key == K_BACKSPACE && n) { cm.search[n - 1] = 0; cm.offset = 0; cm.count = 0; }
        if (key == K_MWHEELDOWN || key == K_DOWNARROW) CofScroll(1);
        if (key == K_MWHEELUP || key == K_UPARROW) CofScroll(-1);
        if (key == K_PGDN) CofScroll(PAGE_ROWS);
        if (key == K_PGUP) CofScroll(-PAGE_ROWS);
        if ((key == K_ENTER || key == K_KP_ENTER) && !repeated && CofResults() == 1)
            for (int i = 0; i < ARRAYSIZE(cof_catalog); ++i)
                if (CofMatches(&cof_catalog[i], cm.search)) CofAction(ACT_ITEM + i);
    }
    return true;
}

qboolean CofChar(int key)
{
    if (!cm.open) return false;
    if (cm.page == PAGE_CONSOLE)
    {
        if (key != 96 && key != '~') Con_CharEvent(key);
    }
    else if (cm.page == PAGE_ITEMS && key >= 32 && key < 127)
    {
        size_t n = Q_strlen(cm.search);
        if (n + 1 < sizeof(cm.search))
        {
            cm.search[n] = key;
            cm.search[n + 1] = 0;
            cm.offset = cm.count = 0;
        }
    }
    return true;
}

static void CofMonitor(const char *text)
{
    if (!cm.open || !text) return;
    const char *p = Q_strstr(text, "[COF] ");
    if (p) CofNotice(p + 6);
}

static void CofInvalidate(void)
{
    cm.text.texture = cm.title.texture = cm.backdrop = 0;
}

enum { IVORY = 0xe2dacb, WHITE = 0xfff8ef, QUIET = 0xabaaa2, RUST = 0x993c38,
    BLOOD = 0xd87367, CHARCOAL = 0x181716, GRAPHITE = 0x292725, INK = 0x090908 };

static void CofFont(cof_font_t *font, const char *name, float ratio)
{
    char file[96];
    fs_offset_t length = 0;
    Q_snprintf(file, sizeof(file), "gfx/vgui/fonts/1280_%s.chw", name);
    byte *data = FS_LoadFile(file, &length, false);
    if (data && length == sizeof(font->widths))
    {
        memcpy(font->widths, data, length);
        Q_snprintf(file, sizeof(file), "gfx/vgui/fonts/1280_%s.tga", name);
        rgbdata_t *pix = FS_LoadImage(file, NULL, 0);
        if (pix && pix->width && pix->height && pix->width % 256 == 0)
        {
            Image_Process(&pix, 0, 0, IMAGE_FORCE_RGBA, 0);
            if (pix && pix->type == PF_RGBA_32)
            {
                for (size_t i = 0; i + 3 < pix->size; i += 4)
                {
                    byte *p = pix->buffer + i;
                    p[3] = Q_max(p[3], p[0]);
                    p[0] = p[1] = p[2] = 255;
                }
                char tex[112];
                Q_snprintf(tex, sizeof(tex), "#cof_mod_%s", name);
                font->texture = ref.dllFuncs.GL_CreateTexture(tex, pix->width, pix->height, pix->buffer, TF_FONT | TF_HAS_ALPHA);
            }
        }
        if (pix) FS_FreeImage(pix);
        font->ratio = ratio;
    }
    if (data) Mem_Free(data);
}

static void CofRect(float x, float y, float w, float h, unsigned color, int alpha)
{
    ref.dllFuncs.FillRGBA(kRenderTransTexture, cm.left + x * cm.scale, cm.top + y * cm.scale,
        w * cm.scale, h * cm.scale, color >> 16, (color >> 8) & 255, color & 255, alpha);
}

static float CofAdvance(const cof_font_t *font, byte c, float height)
{
    const byte *abc = &font->widths[3 * c];
    int advance = (signed char)abc[0] + abc[1] + (signed char)abc[2];
    return Q_max(advance, 3) * height * font->ratio + 0.5f;
}

static float CofWidth(const char *text, float height)
{
    const cof_font_t *font = height >= 28 ? &cm.title : &cm.text;
    float width = 0;
    while (*text) width += CofAdvance(font, (byte)*text++, height);
    return width;
}

static void CofText(float x, float y, float width, float height, unsigned color, const char *s)
{
    const cof_font_t *font = height >= 28 ? &cm.title : &cm.text;
    if (!font->texture)
    {
        rgba_t rgba = { color >> 16, color >> 8, color, 255 };
        Con_DrawString(cm.left + x * cm.scale, cm.top + y * cm.scale, s, rgba);
        return;
    }
    float end = x + width;
    float unit = height * font->ratio;
    float w = height * (height >= 28 ? 32.0f / 37 : 12.0f / 20);
    ref.dllFuncs.GL_SetRenderMode(kRenderTransTexture);
    ref.dllFuncs.Color4ub(color >> 16, color >> 8, color, 255);
    for (; *s; ++s)
    {
        byte ch = *s;
        float adv = CofAdvance(font, ch, height);
        if (x + adv > end) break;
        if (ch > 32)
        {
            float xx = x + (signed char)font->widths[ch * 3] * unit;
            ref.dllFuncs.R_DrawStretchPic(roundf(cm.left + xx * cm.scale), roundf(cm.top + y * cm.scale),
                w * cm.scale, height * cm.scale, (ch + unit * 0.5f / w) / 256.0f, 0,
                (ch + 1 - unit * 0.5f / w) / 256.0f, 1, font->texture);
        }
        x += adv;
    }
}

static void CofCenter(int x, int y, int w, int h, int size, unsigned color, const char *label)
{
    CofText(x + Q_max(0.0f, (w - CofWidth(label, size)) * 0.5f), y + (h - size) * 0.5f, w, size, color, label);
}

static qboolean CofArea(int id, int x, int y, int w, int h)
{
    if (cm.count < ARRAYSIZE(cm.areas))
        cm.areas[cm.count++] = (cof_area_t){ id, x, y, w, h };
    return CofOver(x, y, w, h);
}

static void CofButton(int id, int x, int y, int w, int h, const char *label)
{
    qboolean hover = CofArea(id, x, y, w, h);
    CofRect(x, y, w, h, hover ? RUST : GRAPHITE, hover ? 240 : 208);
    CofRect(x, y + h - 2, w, 2, hover ? BLOOD : 0x514a44, 255);
    CofCenter(x, y, w, h, 20, hover ? WHITE : IVORY, label);
}

static void CofSwitch(int index, int y, int h)
{
    qboolean on = (cm.bits & (1 << index)) != 0;
    qboolean hover = CofArea(ACT_TOGGLE + index, 32, y, 736, h - 2);
    CofRect(32, y, 736, h - 2, hover ? 0x4b2724 : (on ? 0x331d1c : CHARCOAL), hover ? 230 : 168);
    if (on || hover) CofRect(32, y, 3, h - 2, on ? BLOOD : RUST, 255);
    int mid = y + h / 2 - 1;
    CofText(48, mid - 11, 215, 22, hover || on ? WHITE : IVORY, cof_options[index]);
    CofText(276, mid - 9, 382, 18, QUIET, cof_details[index]);
    CofCenter(672, mid - 14, 52, 28, 18, on ? BLOOD : QUIET, on ? "ON" : "OFF");
    CofRect(730, mid - 8, 16, 16, on ? BLOOD : 0x665f58, 255);
    CofRect(732, mid - 6, 12, 12, on ? RUST : INK, 255);
    if (on) CofRect(735, mid - 3, 6, 6, IVORY, 255);
}

static void CofPlayerPage(void)
{
    for (int i = 0; i < 7; ++i) CofSwitch(i, 119 + 36 * i, 36);
    CofText(48, 387, 210, 22, IVORY, "Movement speed");
    CofRect(276, 397, 248, 3, 0x544e4a, 255);
    float length = 248.0f * (cm.speed - 25) / 275;
    CofRect(276, 397, length, 3, RUST, 255);
    CofRect(275 + length, 392, 4, 13, BLOOD, 255);
    char speed[16];
    Q_snprintf(speed, sizeof(speed), "%d%%", cm.speed);
    CofCenter(635, 378, 72, 40, 22, WHITE, speed);
    CofButton(ACT_DOWN, 587, 381, 44, 34, "-");
    CofButton(ACT_UP, 713, 381, 44, 34, "+");
    CofButton(ACT_HEAL, 32, 437, 222, 40, "Restore health");
    CofButton(ACT_REFILL, 265, 437, 224, 40, "Refill ammo");
    CofButton(ACT_RESET, 500, 437, 268, 40, "Reset all cheats");
}

static void CofInventory(void)
{
    int total = CofResults(), row = 0;
    char line[96];
    CofRect(32, 119, 622, 41, INK, 228);
    CofRect(32, 158, 622, 2, RUST, 248);
    CofText(46, 129, 594, 21, cm.search[0] ? WHITE : QUIET, cm.search[0] ? cm.search : "Type to search by name or entity ID");
    if ((int)(host.realtime * 2) % 2 == 0)
        CofRect(44 + CofWidth(cm.search, 21), 130, 2, 19, BLOOD, 255);
    CofButton(ACT_CLEAR, 664, 119, 104, 41, "Clear");
    for (int i = 0, found = 0; i < ARRAYSIZE(cof_catalog) && row < PAGE_ROWS; ++i)
    {
        const cof_entry_t *e = &cof_catalog[i];
        if (!CofMatches(e, cm.search) || found++ < cm.offset) continue;
        int y = 172 + row++ * 37;
        qboolean usable = e->kind < COF_REFERENCE;
        qboolean hover = usable && CofArea(ACT_ITEM + i, 32, y, 736, 35);
        CofRect(32, y, 736, 35, hover ? 0x542b26 : CHARCOAL, 196);
        CofText(45, y + 7, 245, 20, usable ? IVORY : QUIET, e->name);
        CofText(298, y + 8, 365, 18, QUIET, e->id);
        CofCenter(662, y, 100, 35, 18, hover ? WHITE : (usable ? BLOOD : QUIET), usable ? "Give" : e->kind == COF_MISSING ? "No model" : "Script only");
    }
    if (!total) CofCenter(32, 258, 736, 40, 22, QUIET, "No matching entries");
    Q_snprintf(line, sizeof(line), "%d - %d  /  %d", total ? cm.offset + 1 : 0, cm.offset + row, total);
    CofText(42, 450, 164, 19, QUIET, line);
    if (cm.offset) CofButton(ACT_PREV, 214, 440, 121, 37, "Previous");
    if (cm.offset + row < total) CofButton(ACT_NEXT, 345, 440, 104, 37, "Next");
    CofButton(ACT_REFILL, 557, 440, 211, 37, "Refill ammo");
}

static void CofConsole(void)
{
    CofRect(32, 119, 736, 309, INK, 218);
    CofText(44, 128, 708, 18, BLOOD, "cof_list     /     cof_give weapon_glock     /     cof_spawn monster_slower");
    CofRect(44, 154, 710, 1, GRAPHITE, 255);
    int last = -1;
    if (CON_LINES_COUNT) Con_LastVisibleLine(&last);
    int y = 398;
    for (int i = last; i >= 0 && y >= 160; --i)
    {
        char buf[MAX_STRING];
        const char *s = CON_LINES(i).start;
        if (!s || s[0] == 1) continue;
        int n = 0;
        for (; *s && n < (int)sizeof(buf) - 1; ++s)
        {
            if (IsColorString(s)) { ++s; continue; }
            if (*s >= 32) buf[n++] = *s;
        }
        buf[n] = 0;
        if (!n) continue;
        CofText(45, y, 710, 18, buf[0] == '>' ? BLOOD : IVORY, buf);
        y -= 21;
    }
    CofRect(32, 437, 620, 40, INK, 236);
    CofRect(32, 475, 620, 2, RUST, 255);
    CofText(46, 446, 18, 21, BLOOD, ">");
    const char *s = con.input.buffer;
    int cursor = bound(0, con.input.cursor, (int)Q_strlen(s));
    int start = cursor;
    float dx = 0;
    while (start && dx + CofAdvance(&cm.text, (byte)s[start-1], 20) < 560)
        dx += CofAdvance(&cm.text, (byte)s[--start], 20);
    if (!start && *s && con_showcompletion.value && !Q_strncmp(con.input_completion.buffer, s, Q_strlen(s)))
        CofText(67, 447, 570, 20, 0x716a64, con.input_completion.buffer);
    CofText(67, 447, 570, 20, WHITE, s + start);
    if ((int)(host.realtime * 2) % 2 == 0) CofRect(68 + dx, 447, 2, 20, BLOOD, 255);
    CofButton(ACT_RUN, 664, 437, 104, 40, "Run");
}

static void CofESP(void)
{
    if (!(cm.bits & (COF_ENEMIES | COF_PICKUPS)) || cls.key_dest != key_game || !CofAllowed())
        return;
    float labelX[80], labelY[80], labelW[80];
    int drawn = 0;
    for (int i = 2; i < svgame.numEntities && drawn < 80; ++i)
    {
        const edict_t *ent = &svgame.edicts[i];
        const entvars_t *v = &ent->v;
        if (ent->free || !v->classname || !v->modelindex || (v->effects & EF_NODRAW) || (v->flags & FL_KILLME))
            continue;
        const char *id = SV_GetString(v->classname);
        qboolean enemy = !Q_strncmp(id, "monster_", 8);
        if (enemy)
        {
            if (!(cm.bits & COF_ENEMIES) || !(v->flags & FL_MONSTER) || v->deadflag || v->health <= 0 || !v->takedamage)
                continue;
        }
        else if (!(cm.bits & COF_PICKUPS) || v->owner == &svgame.edicts[1] || v->movetype == MOVETYPE_FOLLOW ||
            (Q_strncmp(id, "item_", 5) && Q_strncmp(id, "weapon_", 7) && Q_strncmp(id, "ammo_", 5)))
            continue;
        vec3_t center, screen;
        VectorAverage(v->absmin, v->absmax, center);
        if (ref.dllFuncs.WorldToScreen(center, screen) || fabsf(screen[0]) > 1 || fabsf(screen[1]) > 1) continue;
        float x = (1 + screen[0]) * refState.width / (2 * cm.scale);
        float y = (1 - screen[1]) * refState.height / (2 * cm.scale);
        char label[64];
        Q_snprintf(label, sizeof(label), "%s", id + (enemy ? 8 : !Q_strncmp(id, "weapon_", 7) ? 7 : 5));
        if (!Q_strcmp(id, "item_key") && v->message)
            COM_FileBase(SV_GetString(v->message), label, sizeof(label));
        unsigned color = enemy ? 0xff8c77 : 0xe2ce98;
        float w = Q_min(CofWidth(label, 15) + 14, 165);
        CofRect(x - 2, y - 2, 5, 5, color, 247);
        x = bound(w / 2, x, refState.width / cm.scale - w / 2);
        float top = Q_max(0, y - 26);
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            int j;
            for (j = 0; j < drawn; ++j)
                if (fabsf(labelX[j] - x) < (labelW[j] + w) * 0.5f + 1 && fabsf(labelY[j] - top) < 21) break;
            if (j == drawn) break;
            top -= 21;
        }
        if (top < 0 || top < y - 90) continue;
        labelX[drawn] = x;
        labelY[drawn] = top;
        labelW[drawn] = w;
        CofRect(x - w / 2, top, w, 20, INK, 202);
        CofCenter(x - w / 2, top, w, 20, 15, color, label);
        ++drawn;
    }
}

static qboolean CofDraw(void)
{
    if ((!cm.open && !(cm.bits & (COF_ENEMIES | COF_PICKUPS))) || !CofAllowed()) return false;
    cm.scale = Q_min(refState.width / 875.0f, refState.height / 612.0f);
    if (cm.scale <= 0) return false;
    if (!cm.text.texture) CofFont(&cm.text, "inventory", 1.0f / 20);
    if (!cm.open)
    {
        cm.left = cm.top = 0;
        CofESP();
        return false;
    }
    if (!cm.title.texture) CofFont(&cm.title, "creditstitle", 1.0f / 37);
    if (!cm.backdrop) cm.backdrop = ref.dllFuncs.GL_LoadTexture("gfx/vgui/backgroundtoall.TGA", NULL, 0, TF_IMAGE);
    cm.count = 0;
    cm.left = (refState.width - 800 * cm.scale) * 0.5f;
    cm.top = (refState.height - 540 * cm.scale) * 0.5f;
    ref.dllFuncs.FillRGBA(kRenderTransTexture, 0, 0, refState.width, refState.height, 0, 0, 0, 148);
    CofRect(-6, -6, 812, 552, 0, 128);
    CofRect(0, 0, 800, 540, INK, 252);
    if (cm.backdrop)
    {
        ref.dllFuncs.GL_SetRenderMode(kRenderTransTexture);
        ref.dllFuncs.Color4ub(226, 205, 197, 56);
        ref.dllFuncs.R_DrawStretchPic(cm.left, cm.top, cm.scale * 800, cm.scale * 540,
            0.05f, 0.07f, 0.95f, 0.93f, cm.backdrop);
    }
    CofRect(0, 0, 800, 3, RUST, 255);
    CofText(32, 14, 395, 37, IVORY, "CRY OF FEAR");
    CofText(458, 25, 192, 17, QUIET, "SINGLE PLAYER");
    CofButton(ACT_CLOSE, 649, 18, 119, 34, "F6   Close");
    static const int tabX[] = { 32, 155, 283, 489, 622, 768 };
    for (int i = 0; i < PAGE_COUNT; ++i)
    {
        int x = tabX[i], w = tabX[i+1] - x;
        qboolean hover = CofArea(ACT_TAB + i, x, 65, w, 40);
        qboolean selected = i == cm.page;
        CofRect(x, 65, w - 2, 40, selected ? 0x582321 : hover ? GRAPHITE : INK, 221);
        CofRect(x, 103, w - 2, 2, selected ? BLOOD : 0x473834, 240);
        CofCenter(x, 65, w, 40, 21, selected || hover ? WHITE : QUIET, cof_pages[i]);
    }
    const char *hint = "F6 or Esc to resume   /   Arrow keys to change tabs";
    switch (cm.page)
    {
    case PAGE_PLAYER: CofPlayerPage(); break;
    case PAGE_VISUAL:
        for (int i = 0; i < 4; ++i) CofSwitch(i + 7, 119 + 52 * i, 52);
        CofText(46, 352, 688, 19, QUIET, "Markers appear in play. Hidden and collected objects are excluded.");
        CofText(46, 381, 688, 19, QUIET, "Lighting changes leave the original video settings intact.");
        CofButton(ACT_RESET, 500, 437, 268, 40, "Reset all cheats");
        break;
    case PAGE_ITEMS:
        CofInventory();
        hint = "Click to give   /   Scroll to browse   /   Enter for a single result";
        break;
    case PAGE_CONSOLE:
        CofConsole();
        hint = "Return to run   /   Up and down for history   /   Tab to complete";
        break;
    case PAGE_SETTINGS:
        CofText(43, 137, 715, 28, IVORY, "Session settings");
        CofText(45, 190, 704, 21, IVORY, "F6 opens and closes this menu. Esc returns to play.");
        CofText(45, 230, 704, 21, QUIET, "All options start off. Toggle settings are kept out of save files.");
        CofText(45, 267, 704, 21, QUIET, "Items and health are part of your save. Reset leaves those changes in place.");
        CofText(45, 304, 704, 21, QUIET, "Keep a separate save before spawning items or moving through walls.");
        CofText(45, 341, 704, 21, QUIET, "Return to open ground before turning noclip off.");
        CofButton(ACT_RESET, 32, 437, 280, 40, "Reset all cheats");
        break;
    }
    CofRect(32, 492, 736, 1, 0x66534e, 195);
    qboolean message = cm.page != PAGE_CONSOLE && cm.until > host.realtime;
    CofText(35, 506, 610, 18, message ? BLOOD : QUIET, message ? cm.notice : hint);
    qboolean any = cm.bits || cm.speed != 100;
    CofCenter(643, 500, 125, 30, 17, any ? BLOOD : QUIET, any ? "MODS ON" : "ALL OFF");
    ref.dllFuncs.Color4ub(255, 255, 255, 255);
    return true;
}
