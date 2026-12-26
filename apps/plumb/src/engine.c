/* engine.c: Quake's renderer, map loader and sound mixer, as Plumb uses them: none of its game, server, network, console or
   menus. make.py copies the engine's files and changes the few places where they take the view's angles, the light on a model
   and the fall of dust as up and down the page, which here they are not. GPL-2.0 (LICENSE) */
#include "quakedef.h"
#include "r_local.h"
#include "d_local.h"
#include "engine.h"

/* ---- what the engine's files expect of the rest of Quake ---- */
client_state_t cl;
client_static_t cls;
server_t sv;
server_static_t svs;
quakeparms_t host_parms;
qboolean isDedicated, host_initialized, noclip_anglehack;
double host_frametime, realtime;
byte *host_basepal, *host_colormap;
int host_framecount, minimum_memory, sb_lines;
sizebuf_t net_message;
entity_t cl_entities[MAX_EDICTS];
lightstyle_t cl_lightstyle[MAX_LIGHTSTYLES];
dlight_t cl_dlights[MAX_DLIGHTS];
int cl_numvisedicts;
entity_t *cl_visedicts[MAX_VISEDICTS];
viddef_t vid;
cvar_t scr_viewsize = { "viewsize", "100" }, scr_fov = { "fov", "90" }, lcd_x = { "lcd_x", "0" }, sv_gravity = { "sv_gravity", "800" };
cvar_t developer = { "developer", "0" }, chase_active = { "chase_active", "0" };

void Con_Printf(char *fmt, ...) { (void)fmt; }
void Con_DPrintf(char *fmt, ...) { (void)fmt; }
void Con_SafePrintf(char *fmt, ...) { (void)fmt; }
void V_SetContentsColor(int contents) { (void)contents; }
void Draw_BeginDisc(void) {}
void Draw_EndDisc(void) {}
vrect_t scr_vrect;
void VID_ShiftPalette(unsigned char *p) { (void)p; }
void VID_Update(vrect_t *r) { (void)r; }
void Cmd_AddCommand(char *name, xcommand_t f) { (void)name; (void)f; }
int Cmd_Argc(void) { return 0; }
char *Cmd_Argv(int i) { (void)i; return ""; }
void Sys_Printf(char *fmt, ...) { (void)fmt; }
void SV_BroadcastPrintf(char *fmt, ...) { (void)fmt; }
void Host_Error(char *error, ...) { Sys_Error("%s", error); }

static cvar_t *vars;
void Cvar_RegisterVariable(cvar_t *v) { v->value = atof(v->string); v->next = vars; vars = v; }
void Cvar_SetValue(char *name, float value) { cvar_t *v; for(v = vars; v; v = v->next) if(!strcmp(v->name, name)) v->value = value; }
void Cvar_Set(char *name, char *value) { Cvar_SetValue(name, atof(value)); }
float Cvar_VariableValue(char *name) { cvar_t *v; for(v = vars; v; v = v->next) if(!strcmp(v->name, name)) return v->value; return 0; }

/* ---- the places changed in the engine come here ---- */
int pl_sky = 2;                                                     /* d_sky.c: the axis the sky's dome is about */
int pl_style[256];                                                  /* r_light.c: R_AnimateLight */
vec3_t pl_lightvec = { -0.3f, 0.5f, -0.8f }, pl_down = { 0, 0, -1 };   /* r_main.c: where a model's light goes; r_part.c: down */
static vec3_t view[3], bobaxes[3];
static int boblight;
void PL_View(vec3_t f, vec3_t r, vec3_t u) { VectorCopy(view[0], f); VectorCopy(view[1], r); VectorCopy(view[2], u); }          /* r_misc.c */
void PL_EntAxes(vec3_t f, vec3_t r, vec3_t u) { VectorCopy(bobaxes[0], f); VectorCopy(bobaxes[1], r); VectorCopy(bobaxes[2], u); }   /* r_alias.c */
int PL_LightAt(vec3_t p) { (void)p; return boblight; }              /* r_main.c */

int pl_lightsig(msurface_t *s) {                                    /* d_surf.c: what falls on a wall, as a number (0: nothing) */
    unsigned h = 2166136261u;
    if(s->dlightframe != r_framecount) return 0;
    for(int i = 0; i < MAX_DLIGHTS; i++) if(s->dlightbits >> i & 1) {
        const dlight_t *l = &cl_dlights[i];
        int v[5] = { (int)(l->origin[0] * 2), (int)(l->origin[1] * 2), (int)(l->origin[2] * 2), (int)l->radius, l->key };
        for(int k = 0; k < 5; k++) h = (h ^ v[k]) * 16777619u;
    }
    return (h & 0x7FFFFFFF) | 1;
}

/* ---- the picture ---- */
uint8_t eng_screen[SCR_W * SCR_H];
const uint8_t *eng_colours;
static short zbuffer[SCR_W * SCR_H];
static int mark;                                                    /* the memory kept from map to map */

void eng_init(int argc, char **argv, void *mem, int size) {
    int cache;
    void *p;
    COM_InitArgv(argc, argv);
    Memory_Init(mem, size);
    host_parms.membase = mem;
    host_parms.memsize = size;
    host_parms.basedir = ".";
    COM_Init(".");
    COM_AddGameDirectory(".");
    Cvar_RegisterVariable(&scr_viewsize);
    Cvar_RegisterVariable(&scr_fov);
    Cvar_RegisterVariable(&lcd_x);
    Cvar_RegisterVariable(&sv_gravity);
    Cvar_RegisterVariable(&developer);
    Cvar_RegisterVariable(&chase_active);
    host_basepal = COM_LoadHunkFile("gfx/palette.lmp");
    host_colormap = COM_LoadHunkFile("gfx/colormap.lmp");
    if(!host_basepal || !host_colormap) Sys_Error("pak0.pak is not here: CHDIR to the folder it is in first");
    eng_colours = host_colormap;
    vid.maxwarpwidth = vid.width = vid.conwidth = SCR_W;
    vid.maxwarpheight = vid.height = vid.conheight = SCR_H;
    vid.aspect = 1.0;
    vid.numpages = 1;
    vid.colormap = host_colormap;
    vid.buffer = vid.conbuffer = vid.direct = eng_screen;
    vid.rowbytes = vid.conrowbytes = SCR_W;
    d_pzbuffer = zbuffer;
    cache = D_SurfaceCacheForRes(SCR_W, SCR_H);
    p = Hunk_AllocName(cache, "surfaces");
    D_InitCaches(p, cache);
    plat_palette(host_basepal);
    Mod_Init();
    R_InitTextures();
    R_Init();
    S_Init();
    Cvar_SetValue("ambient_level", 0);
    cl.stats[STAT_HEALTH] = 100;
    cl.maxclients = 1;
    cl.viewentity = 1;
    sv.active = true;
    host_initialized = true;
    for(int i = 0; i < 256; i++) pl_style[i] = 256;
    mark = Hunk_LowMark();
}

static entity_t ents[64];
static int nents, nlights;
static model_t *bob;

int eng_map(const char *name, void *lvl, int size) {
    char path[64];
    vrect_t all = { 0, 0, SCR_W, SCR_H };
    byte *f;
    D_FlushCaches();
    Mod_ClearAll();
    S_StopAllSounds(true);
    Hunk_FreeToLowMark(mark);
    cl_numvisedicts = nents = nlights = 0;
    sprintf(path, "maps/%s.lvl", name);
    if((f = COM_LoadTempFile(path)) == NULL || com_filesize != size) return 0;
    memcpy(lvl, f, size);
    sprintf(path, "maps/%s.bsp", name);
    cl.worldmodel = Mod_ForName(path, true);
    cl_entities[0].model = cl.worldmodel;
    bob = Mod_ForName("progs/bob.mdl", true);
    r_refdef.fov_x = 90;
    r_refdef.fov_y = 73.74f;
    R_NewMap();
    sb_lines = 0;
    R_ViewChanged(&all, 0, vid.aspect);
    r_viewchanged = false;
    return 1;
}

void eng_time(double now, float dt) {
    cl.oldtime = cl.time;
    cl.time = now;
    if(cl.oldtime > cl.time || cl.time - cl.oldtime > 0.2) cl.oldtime = cl.time - dt;
    host_frametime = dt;
    realtime = now;
    cl_numvisedicts = nents = 0;
    for(int i = 0; i < nlights; i++) cl_dlights[i].radius = cl_dlights[i].die = 0;
    nlights = 0;
    cl.viewent.model = NULL;
}

void eng_sky(int axis) { pl_sky = axis; }
void eng_style(int i, int value) { pl_style[i & 255] = value; }

void eng_brush(int model, const vec at, int frame) {
    entity_t *e;
    char name[8];
    if(nents >= 64) return;
    e = &ents[nents++];
    memset(e, 0, sizeof *e);
    sprintf(name, "*%d", model);
    e->model = Mod_ForName(name, false);
    VectorCopy(at, e->origin);
    e->frame = frame;
    e->colormap = vid.colormap;
    if(e->model) cl_visedicts[cl_numvisedicts++] = e;
}

void eng_light(const vec at, float radius, int dark) {
    dlight_t *l;
    if(nlights >= MAX_DLIGHTS) return;
    l = &cl_dlights[nlights++];
    memset(l, 0, sizeof *l);
    VectorCopy(at, l->origin);
    l->radius = radius;
    l->die = cl.time + 1;
    l->key = dark ? -1 : 0;                                         /* (r_surf.c: R_AddDynamicLights takes a dark one away) */
}

void eng_bob(const vec at, const vec down, int light) {
    vec3_t f, t = { 1, 0, 0 };
    float d;
    if(fabs(down[0]) > 0.7) { t[0] = 0; t[1] = 1; }
    d = DotProduct(t, down);
    VectorMA(t, -d, down, f);
    VectorNormalize(f);
    VectorCopy(f, bobaxes[0]);
    for(int i = 0; i < 3; i++) bobaxes[2][i] = -down[i];
    CrossProduct(bobaxes[0], bobaxes[2], bobaxes[1]);
    boblight = light;
    cl.viewent.model = bob;
    cl.viewent.colormap = vid.colormap;
    VectorCopy(at, cl.viewent.origin);
}

void eng_gravity(const vec down) { VectorCopy(down, pl_down); for(int i = 0; i < 3; i++) pl_lightvec[i] = down[i] * 0.8f + (i == 0 ? 0.45f : i == 1 ? 0.35f : -0.2f); }

void eng_dust(const vec at, const vec dir, int colour, int count) {
    vec3_t a, d;
    VectorCopy(at, a);
    VectorCopy(dir, d);
    R_RunParticleEffect(a, d, colour, count);
}

void eng_render(const vec eye, const vec fwd, const vec right, const vec up) {
    VectorCopy(fwd, view[0]);
    VectorCopy(right, view[1]);
    VectorCopy(up, view[2]);
    VectorCopy(eye, r_refdef.vieworg);
    R_PushDlights();
    R_RenderView();
}

void eng_hear(const vec eye, const vec fwd, const vec right, const vec up) {
    vec3_t o, f, r, u;
    VectorCopy(eye, o); VectorCopy(fwd, f); VectorCopy(right, r); VectorCopy(up, u);
    S_Update(o, f, r, u);
}

void eng_sound(const char *name, const float *at, float v) {
    char path[32];
    vec3_t o;
    static int ch;
    sfx_t *s;
    sprintf(path, "%s.wav", name);
    if((s = S_PrecacheSound(path)) == NULL) return;
    if(at) { VectorCopy(at, o); S_StartSound(2 + (ch++ & 7), 0, s, o, v, 0.6f); }
    else { VectorCopy(r_origin, o); S_StartSound(1, 0, s, o, v, 0); }
}

void eng_air(const char *name, float v) {
    char path[32];
    sfx_t *s;
    sprintf(path, "%s.wav", name);
    if((s = S_PrecacheSound(path)) != NULL) S_StartSound(1, 7, s, vec3_origin, v, 0);
}

void eng_volume(float v) { Cvar_SetValue("volume", v); }

const uint8_t *eng_file(const char *name, int *size) {
    char path[64];
    byte *f;
    strncpy(path, name, 63);
    path[63] = 0;
    f = COM_LoadHunkFile(path);
    if(size) *size = f ? com_filesize : 0;
    mark = Hunk_LowMark();
    return f;
}
