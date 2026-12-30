/* Writes the models, the textures and the tables of the game as plain files, for tools/blender_pack.py.
 *
 * The game has almost no model file: code makes the humans, the vehicles and the items at the start. This program calls that code, so the
 * output is what the game draws and there is no second copy of the shapes.
 *
 * Usage: dump <output folder> [pose file]. Run it in the folder of the game. The pose file has 15 lines, one for each bone: the place and the
 * three rows of the turn (12 numbers). With it, the output also has the human in that pose, from buildhumanmodel.
 *
 * The build links only the files that these calls need and leaves the other names open (see build.cmd). A call of an open name crashes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "client.h"
#include "sr_math.h"
#include "sr_runtime.h"
#include "asset_ids.h"
#include "items.h"
#include "setup/identifiers.h"
#include "textures/cash_model.h"
#include "textures/item_models.h"
#include "textures/model_parts.h"
#include "textures/models.h"
#include "textures/small_models.h"
#include "textures/textures.h"
#include "textures/type_models.h"
#include "render/lists.h"
#include "render/sprites.h"

#define g_list sr_data_modellist
#define g_textures sr_data_texturelist

enum { CLAMP = 0x812f, REPEAT = 0x2901, NEAREST = 0x2600, LINEAR = 0x2601, VEHICLES = 14, CITY_OBJECTS = 10, BONES = 15, PAINTS = 6, PANELS = 6,
       SKINS = 8, HAIRS = 4, EYES = 3, NO_TEAM = -1, CIVILIAN = 7 };

void setupcityobjecttypes(void);

/* The names of other files that the calls below reach. The dump has no map and no second view, so they do nothing. */
Human *sr_view_human = sr_data_human;

void area_createsblocks(void)
{
}

void listfiles(const char *pattern, int list, int dirs)
{
    (void)pattern;
    (void)dirs;
    sr_data_filelist.list[list].count = 0;
}

void removeflieextentions(int list)
{
    (void)list;
}

static FILE *out;
static const char *folder;
static int first_in_list;

static void item(void)
{
    fputs(first_in_list ? "\n" : ",\n", out);
    first_in_list = 0;
}

static void open_list(const char *name)
{
    item();
    fprintf(out, "\"%s\": {", name);
    first_in_list = 1;
}

static void close_list(void)
{
    fputs("\n}", out);
    first_in_list = 0;
}

static void vec(const vec3 *v)
{
    fprintf(out, "[%.9g,%.9g,%.9g]", v->x, v->y, v->z);
}

/* The render vertices: 8 numbers for each corner (place, texture coordinate, normal). */
static void model_body(int model)
{
    const Model *m = &cl_data_model[model];
    const float *v = (const float *)m->render_verts;
    int i, count = m->num_tris * 3 * m->vertex_floats;

    fprintf(out, "\"floats\":%d,\"tris\":%d,\"vertices\":[", m->vertex_floats, m->num_tris);
    for (i = 0; i < count; i++)
        fprintf(out, "%s%.9g", i ? "," : "", v[i]);
    fputs("]", out);
}

static void put_model(const char *name, int model)
{
    item();
    fprintf(out, "\"%s\": {", name);
    model_body(model);
    fputs("}", out);
}

/* The pixels of level 0 as RGBA bytes, the bottom row first. */
static void put_texture(const char *name, int texture)
{
    const Texture *t = &cl_data_texture[texture];
    char path[1024];
    FILE *file;

    if (t->levels[0] == NULL) {
        fprintf(stderr, "no pixels: %s\n", name);
        exit(1);
    }
    snprintf(path, sizeof path, "%s/%s.rgba", folder, name);
    file = fopen(path, "wb");
    if (file == NULL || fwrite(t->levels[0], 4, (size_t)(t->width * t->height), file) != (size_t)(t->width * t->height)) {
        fprintf(stderr, "cannot write %s\n", path);
        exit(1);
    }
    fclose(file);
    item();
    fprintf(out, "\"%s\": {\"width\":%d,\"height\":%d,\"repeat\":%d,\"linear\":%d}", name, t->width, t->height, t->wrap_s == REPEAT,
            t->mag_filter == LINEAR);
}

static void plain(int texture)
{
    generatetexture(texture, 1, CLAMP, CLAMP, NEAREST, NEAREST);
}

static void put_look(const char *name, int team, int suit, int skin, int hair, int eyes)
{
    Human *h = &sr_data_human[0];

    h->team = team;
    h->look_a = eyes;
    h->look_b = skin;
    h->look_c = hair;
    h->look_d = suit;
    cl_data_texture_human[0].team = -99; /* no look: the generator always draws */
    generatehumantexture(0);
    put_texture(name, g_textures.human_textures[0]);
}

static void put_textures(void)
{
    static const struct { const char *name; int team; } teams[] = {{"goldmen", 0}, {"monsota", 1}, {"oxs", 2}, {"nexaco", 3}, {"pentacom", 4},
                                                                {"no_team", NO_TEAM}, {"civilian", CIVILIAN}};
    char name[64];
    int i;

    open_list("textures");
    for (i = 0; i < (int)(sizeof teams / sizeof teams[0]); i++) {
        snprintf(name, sizeof name, "outfit_%s", teams[i].name);
        put_look(name, teams[i].team, 0, 0, 0, 0);
        if (teams[i].team == CIVILIAN)
            continue; /* the suit of the shop does not change it */
        snprintf(name, sizeof name, "outfit_%s_light", teams[i].name);
        put_look(name, teams[i].team, 1, 0, 0, 0);
    }
    for (i = 0; i < SKINS; i++) {
        snprintf(name, sizeof name, "skin_%d", i + 1);
        put_look(name, CIVILIAN, 0, i, 0, 0);
    }
    for (i = 0; i < HAIRS; i++) {
        snprintf(name, sizeof name, "hair_%d", i + 1);
        put_look(name, CIVILIAN, 0, 0, i, 0);
    }
    for (i = 0; i < EYES; i++) {
        snprintf(name, sizeof name, "eyes_%d", i + 1);
        put_look(name, CIVILIAN, 0, 0, 0, i);
    }
    for (i = 0; i < PAINTS; i++) {
        plain(g_textures.paint[i]);
        snprintf(name, sizeof name, "paint_%s", sr_data_carcolorname[i]);
        put_texture(name, g_textures.paint[i]);
    }
    for (i = 0; i < PANELS; i++) {
        plain(g_textures.panel[i]);
        snprintf(name, sizeof name, "panel_%d", i);
        put_texture(name, g_textures.panel[i]);
    }
    plain(g_textures.grey_disc);
    put_texture("grey_disc", g_textures.grey_disc);
    plain(g_textures.half_grey);
    put_texture("half_grey", g_textures.half_grey);
    plain(g_textures.half_brown);
    put_texture("half_brown", g_textures.half_brown);
    plain(g_textures.plain_orange);
    put_texture("plain_orange", g_textures.plain_orange);
    for (i = 0; i < 4; i++) {
        static const char *const signs[4] = {"computer", "traffic_light_red", "traffic_light_yellow", "traffic_light_green"};

        plain(g_textures.street[4 + i]);
        put_texture(signs[i], g_textures.street[4 + i]);
    }
    generatematerialtexture(0, 0, REPEAT, REPEAT, LINEAR, LINEAR);
    put_texture("concrete", g_textures.material[0]);
    close_list();
}

static void put_vehicles(void)
{
    int i, w, k;

    open_list("vehicles");
    for (i = 0; i < VEHICLES; i++) {
        const ObjectType *t = &sr_data_objecttype[i];
        const Model *m = &cl_data_model[g_list.vehicle[i]];

        createtypemodel(g_list.vehicle[i], i);
        if (m->num_tris == 0)
            continue;
        item();
        fprintf(out, "\"%d\": {\"name\":\"%s\",\"wheels\":[", i, t->name);
        for (w = 0; w < t->num_wheels; w++) {
            fprintf(out, "%s{\"radius\":%.9g,\"pos\":", w ? "," : "", t->wheels[w].radius);
            vec(&t->wheels[w].pos);
            fputs("}", out);
        }
        fputs("],\"seats\":[", out);
        for (w = 0; w < t->num_seats; w++) {
            if (w)
                fputs(",", out);
            vec(&t->seats[w]);
        }
        fputs("],\"windows\":[", out);
        for (w = 0; w < m->num_windows; w++) {
            fputs(w ? ",[" : "[", out);
            for (k = 0; k < 4; k++) {
                if (k)
                    fputs(",", out);
                vec(&m->windows[w].corners[k]);
            }
            fputs("]", out);
        }
        fputs("],", out);
        model_body(g_list.vehicle[i]);
        fputs("}", out);
    }
    close_list();
}

/* The same calls and the same sizes as make_item_models and make_other_item_models (setup/client_setup.c). */
static void build_items(void)
{
    const int *model = g_list.item;
    int i;

    creategunmodel2(model[ITEM_AK47], ITEM_AK47);
    creategunmodel2(model[ITEM_M16], ITEM_M16);
    creategunmodel2(model[ITEM_MP5], ITEM_MP5);
    createboxmodel(model[ITEM_AK47_MAGAZINE], 0.03125f, 0.0625f, 0.0625f);
    createboxmodel(model[ITEM_M16_MAGAZINE], 0.03125f, 0.0625f, 0.0625f);
    createboxmodel(model[ITEM_MP5_MAGAZINE], 0.03125f, 0.0625f, 0.0625f);
    createboxmodel(model[ITEM_9MM_MAGAZINE], 0.03125f, 0.0625f, 0.0625f);
    createboxmodel(model[ITEM_UZI_MAGAZINE], 0.03125f, 0.078125f, 0.0625f);
    createcashmodel(model[ITEM_MAGNUM], ITEM_MAGNUM);
    createcashmodel(model[ITEM_UZI], ITEM_UZI);
    createcashmodel(model[ITEM_9MM], ITEM_9MM);
    createcellphonemodel(model[ITEM_CELL_PHONE], 0.0625f, 0.1875f, 0.0625f);
    createbulletmodel(model[ITEM_45_BULLETS], 3, 0);
    createbriefcasemodel(model[ITEM_BRIEFCASE], 0.375f, 0.125f, 0.25f);
    createbriefcasemodel(model[ITEM_OPEN_BRIEFCASE], 0.375f, 0.125f, 0.25f);
    createwheelmodel(g_list.wheel[0], 0.25f, 0.375f);
    createwheelmodel(g_list.wheel[1], 0.25f, 0.225f);
    for (i = ITEM_BLACK_DISK; i <= ITEM_RED_DISK; ++i)
        createboxmodel(model[i], 0.1875f, 0.03125f, 0.1875f);
    createboxmodel(model[ITEM_BANDAGE], 0.125f, 0.0625f, 0.125f);
    createkeymodel(model[ITEM_KEY]);
    createboxmodel(model[ITEM_DOOR], 0.5f, 1.0625f, 0.03125f);
    model_createcash(model[ITEM_CASH], 0.078125f, 0.03125f, 0.1875f);
    model_createcash(model[ITEM_CASH_2], 0.068359375f, 0.01171875f, 0.1640625f);
    createboxmodel(model[ITEM_NEWSPAPER], 0.375f, 0.015625f, 0.375f);
    createrotormodel(g_list.rotor, 0.125f, 0.03125f, 2.5f);
    createsunglassmodel(g_list.sunglasses);
}

static void put_items(void)
{
    int i, k;

    build_items();
    open_list("items");
    for (i = 0; i < NUM_ITEM_TYPES; i++) {
        const ItemType *t = &sr_data_itemtype[i];

        item();
        fprintf(out, "\"%d\": {\"name\":\"%s\",\"gun\":%d,\"goes_in\":[", i, t->name, t->is_gun);
        for (k = 0; k < NUM_ITEM_TYPES; k++)
            fprintf(out, "%s%d", k ? "," : "", (int)(t->fits_in[k] != 0));
        fputs("],\"muzzle\":", out);
        vec(&t->muzzle);
        fputs(",\"grip\":", out);
        vec((const vec3 *)&t->grip);
        fputs(",", out);
        model_body(g_list.item[i]);
        fputs("}", out);
    }
    close_list();
}

static void put_human(const char *pose)
{
    static const vec3 axes[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    Human *h = &sr_data_human[0];
    int b, i, count;

    createhumanmodel(g_list.human[0]);
    count = cl_data_model[g_list.human[0]].num_tris * 3;
    open_list("bones");
    for (b = 0; b < BONES; b++) {
        const Body *body = &sr_data_body[b];

        item();
        fprintf(out, "\"%d\": {\"parent\":%d,\"pos\":", b, body->parent);
        vec(&body->pos);
        fputs(",\"joint\":", out);
        vec(&body->joint);
        fputs(",\"half_size\":", out);
        vec(&body->half_size);
        fputs("}", out);
    }
    close_list();
    item();
    fputs("\"human_corners\": [", out);
    for (i = 0; i < count; i++) {
        const BoneVert *c = &cl_data_cornervert[i];

        if (c->bone < 0 || c->bone >= BONES) {
            fprintf(stderr, "corner %d has the bone %d\n", i, c->bone);
            exit(1);
        }
        fprintf(out, "%s{\"bone\":%d,\"pos\":", i ? "," : "", c->bone);
        vec(&c->pos);
        fputs("}", out);
    }
    fputs("]", out);
    /* The rest pose: each bone at the sum of the places up to the hips, with no turn (createhuman). */
    for (b = 0; b < BONES; b++) {
        const Body *body = &sr_data_body[b];
        Bone *bone = &h->bones[b];

        memcpy(bone->rot, axes, sizeof axes);
        bone->pos = body->pos;
        if (b != 0) {
            bone->pos.x += h->bones[body->parent].pos.x;
            bone->pos.y += h->bones[body->parent].pos.y;
            bone->pos.z += h->bones[body->parent].pos.z;
        }
    }
    buildhumanmodel(0, g_list.human[0]);
    put_model("human_rest", g_list.human[0]);
    if (pose != NULL) {
        FILE *file = fopen(pose, "r");

        for (b = 0; b < BONES; b++) {
            float *r = &h->bones[b].rot[0].x, *p = &h->bones[b].pos.x;

            for (i = 0; i < 12; i++)
                if (file == NULL || fscanf(file, "%f", i < 3 ? &p[i] : &r[i - 3]) != 1) {
                    fprintf(stderr, "cannot read %s\n", pose);
                    exit(1);
                }
        }
        fclose(file);
        buildhumanmodel(0, g_list.human[0]);
        put_model("human_posed", g_list.human[0]);
    }
}

static void put_other_models(void)
{
    char name[32];
    int i;

    createheadmodel(g_list.head);
    createhairmodel(g_list.hair);
    createfootmodel(g_list.foot, 0.09375f, 0.0625f, 0.1875f);
    createspritemodel(g_list.sprite[1], 1);
    open_list("models");
    put_model("head", g_list.head);
    put_model("hair", g_list.hair);
    put_model("foot", g_list.foot);
    put_model("sunglasses", g_list.sunglasses);
    put_model("wheel", g_list.wheel[0]);
    put_model("wheel_flat", g_list.wheel[1]);
    put_model("rotor", g_list.rotor);
    put_model("debris", g_list.sprite[1]);
    for (i = 0; i < 4; i++) {
        createbulletmodel(g_list.bullet[i], i, 0);
        createbulletmodel(g_list.bullet_flat[i], i, 1);
        snprintf(name, sizeof name, "bullet_%d", i);
        put_model(name, g_list.bullet[i]);
        snprintf(name, sizeof name, "casing_%d", i);
        put_model(name, g_list.bullet_flat[i]);
    }
    for (i = 0; i < CITY_OBJECTS; i++) {
        createmodel_cityobject(g_list.city_object[i], i);
        if (cl_data_model[g_list.city_object[i]].num_tris == 0)
            continue;
        snprintf(name, sizeof name, "city_%d", i);
        put_model(name, g_list.city_object[i]);
    }
    close_list();
}

int main(int argc, char **argv)
{
    char path[1024];

    if (argc < 2) {
        fprintf(stderr, "usage: dump <output folder> [pose file]\n");
        return 2;
    }
    folder = argv[1];
    x87_init();
    setupgame();
    snprintf(path, sizeof path, "%s/dump.json", folder);
    out = fopen(path, "w");
    if (out == NULL) {
        fprintf(stderr, "cannot write %s\n", path);
        return 1;
    }
    fputs("{", out);
    first_in_list = 1;
    put_textures();
    put_vehicles();
    put_items();
    put_other_models();
    put_human(argc > 2 ? argv[2] : NULL);
    fputs("\n}\n", out);
    return fclose(out) == 0 ? 0 : 1;
}
