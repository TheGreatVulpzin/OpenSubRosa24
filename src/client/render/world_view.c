/* The copy of the world that the draw reads.
 *
 * The draw reads the humans, the objects, the items, the players and the bullets. The ticks write them. To let the two run together,
 * the draw reads a copy that the main thread takes between two ticks. Only an active record is copied: the draw skips a record with
 * active 0 and reads nothing else of it, so the copy of an empty slot is the flag only.
 *
 * SR_DRAW_SNAPSHOT=1 takes the copy. SR_DRAW_SNAPSHOT=2 also fills the live arrays with zeros while the draw runs and puts them back
 * before the ticks. It is a test: a read of the live state that the draw still makes then shows as an empty world in the capture.
 *
 * This step still waits for the ticks, so the picture does not change. The test has two parts: the captures must be the same with the
 * switch off and on, and the hash of the physics must not change. */
#define WORLD_VIEW_KEEP_NAMES
#include "render/world_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sr_runtime.h"
#include "client.h"
#include "setup/tick_thread.h"

#ifndef SR_CLIENT_NATIVE
/* The build of the hook never takes a copy. */
int world_view_enabled(void)
{
    return 0;
}

int world_view_mode(void)
{
    return 0;
}

void world_view_take(void)
{
}

void world_view_release(void)
{
}
#else
Human *sr_view_human = sr_data_human;
Object *sr_view_object = sr_data_object;
Item *sr_view_item = sr_data_item;
Player *sr_view_player = sr_data_player;
Bullet *sr_view_bullet = sr_data_bullet;
static int copy_numofbullets;
int *sr_view_numofbullets = &sr_data_numofbullets;
static int copy_cursor;
static InputMouse copy_mouse;
int *sr_view_cursor = &cl_data_input_cursor;
InputMouse *sr_view_mouse = &cl_data_input_mouse;
static MenuItem copy_menu[256];
static int copy_menu_count;
MenuItem *sr_view_menu_items = cl_data_menu_items;
int *sr_view_menu_count = &cl_data_menu_item_count;

static int mode = -1;
static Human *copy_human;
static Object *copy_object;
static Item *copy_item;
static Player *copy_player;
static Bullet *copy_bullet;
/* The test keeps the live arrays here while they are zero. */
static void *backup[5];

#define PLAYER_COUNT ((int)(sizeof(sr_data_player) / sizeof(sr_data_player[0])))
#define BULLET_COUNT ((int)(sizeof(sr_data_bullet) / sizeof(sr_data_bullet[0])))

int world_view_enabled(void)
{
    if (mode < 0) {
        const int value = threading_switch("SR_DRAW_SNAPSHOT");

        mode = value == 1 || value == 2 ? value : 0;
    }
    return mode != 0;
}

/* Copy the records with active set, and clear the flag of the others. */
#define COPY_ACTIVE(Type, live, copy, count)                                 \
    do {                                                                     \
        int i_;                                                              \
        for (i_ = 0; i_ < (count); i_++) {                                   \
            if ((live)[i_].active != 0)                                      \
                memcpy(&(copy)[i_], &(live)[i_], sizeof(Type));              \
            else                                                             \
                (copy)[i_].active = 0;                                       \
        }                                                                    \
    } while (0)

static void *zero_block(size_t bytes)
{
    void *block = calloc(1, bytes);

    if (block == NULL) {
        fprintf(stderr, "world_view: no memory for the copy\n");
        exit(1);
    }
    return block;
}

static void backup_and_clear(int slot, void *live, size_t bytes)
{
    if (backup[slot] == NULL)
        backup[slot] = zero_block(bytes);
    memcpy(backup[slot], live, bytes);
    memset(live, 0, bytes);
}

int world_view_mode(void)
{
    world_view_enabled();
    return mode;
}

void world_view_take(void)
{
    if (!world_view_enabled())
        return;
    if (copy_human == NULL) {
        copy_human = zero_block(sizeof(sr_data_human));
        copy_object = zero_block(sizeof(sr_data_object));
        copy_item = zero_block(sizeof(sr_data_item));
        copy_player = zero_block(sizeof(sr_data_player));
        copy_bullet = zero_block(sizeof(sr_data_bullet));
    }
    COPY_ACTIVE(Human, sr_data_human, copy_human, SR_MAX_HUMAN);
    COPY_ACTIVE(Object, sr_data_object, copy_object, SR_MAX_OBJECT);
    COPY_ACTIVE(Item, sr_data_item, copy_item, SR_MAX_ITEM);
    COPY_ACTIVE(Player, sr_data_player, copy_player, PLAYER_COUNT);
    copy_numofbullets = sr_data_numofbullets;
    if (copy_numofbullets > BULLET_COUNT)
        copy_numofbullets = BULLET_COUNT;
    memcpy(copy_bullet, sr_data_bullet, sizeof(Bullet) * (size_t)copy_numofbullets);
    sr_view_numofbullets = &copy_numofbullets;
    /* The ticks build the list of menu items again in each tick, so the draw needs its own copy. */
    copy_menu_count = cl_data_menu_item_count;
    if (copy_menu_count < 0 || copy_menu_count > 256)
        copy_menu_count = 256;
    memcpy(copy_menu, cl_data_menu_items, sizeof(MenuItem) * (size_t)copy_menu_count);
    sr_view_menu_items = copy_menu;
    sr_view_menu_count = &copy_menu_count;
    /* The cursor flag and the place of the mouse change in a tick when a menu opens or closes. The draw takes both from the same moment. */
    copy_cursor = cl_data_input_cursor;
    copy_mouse = cl_data_input_mouse;
    sr_view_cursor = &copy_cursor;
    sr_view_mouse = &copy_mouse;
    sr_view_human = copy_human;
    sr_view_object = copy_object;
    sr_view_item = copy_item;
    sr_view_player = copy_player;
    sr_view_bullet = copy_bullet;
    if (mode == 2) {
        backup_and_clear(0, sr_data_human, sizeof(sr_data_human));
        backup_and_clear(1, sr_data_object, sizeof(sr_data_object));
        backup_and_clear(2, sr_data_item, sizeof(sr_data_item));
        backup_and_clear(3, sr_data_player, sizeof(sr_data_player));
        backup_and_clear(4, sr_data_bullet, sizeof(sr_data_bullet));
    }
}

void world_view_release(void)
{
    if (!world_view_enabled() || copy_human == NULL)
        return;
    if (mode == 2) {
        memcpy(sr_data_human, backup[0], sizeof(sr_data_human));
        memcpy(sr_data_object, backup[1], sizeof(sr_data_object));
        memcpy(sr_data_item, backup[2], sizeof(sr_data_item));
        memcpy(sr_data_player, backup[3], sizeof(sr_data_player));
        memcpy(sr_data_bullet, backup[4], sizeof(sr_data_bullet));
    }
    sr_view_human = sr_data_human;
    sr_view_object = sr_data_object;
    sr_view_item = sr_data_item;
    sr_view_player = sr_data_player;
    sr_view_bullet = sr_data_bullet;
    sr_view_numofbullets = &sr_data_numofbullets;
    sr_view_menu_items = cl_data_menu_items;
    sr_view_menu_count = &cl_data_menu_item_count;
    sr_view_cursor = &cl_data_input_cursor;
    sr_view_mouse = &cl_data_input_mouse;
}
#endif /* SR_CLIENT_NATIVE */
