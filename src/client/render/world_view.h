/* The copy of the world that the draw reads. See world_view.c.
 *
 * A file of the draw side includes this header as its LAST include. The header turns the names of the arrays of the world into
 * pointers, so the file reads the copy while a copy is taken and the live arrays otherwise. A file that also holds code of the ticks must
 * not include it: it uses the sr_view_ pointers in the functions of the draw only. */
#ifndef CL_RENDER_WORLD_VIEW_H
#define CL_RENDER_WORLD_VIEW_H

#include "sr_types.h"
#include "sr_input_types.h"

#ifdef SR_CLIENT_NATIVE
extern Human *sr_view_human;
extern Object *sr_view_object;
extern Item *sr_view_item;
extern Player *sr_view_player;
extern Bullet *sr_view_bullet;
extern int *sr_view_numofbullets;
extern MenuItem *sr_view_menu_items;
extern int *sr_view_menu_count;
extern int *sr_view_cursor;
extern InputMouse *sr_view_mouse;
#else
/* The build of the hook has no copy: its arrays sit at an address that is known at run time (sr_base), so a pointer cannot start there.
 * The draw reads the live arrays. */
#define sr_view_human sr_data_human
#define sr_view_object sr_data_object
#define sr_view_item sr_data_item
#define sr_view_player sr_data_player
#define sr_view_bullet sr_data_bullet
#define sr_view_numofbullets (&sr_data_numofbullets)
#define sr_view_menu_items cl_data_menu_items
#define sr_view_menu_count (&cl_data_menu_item_count)
#define sr_view_cursor (&cl_data_input_cursor)
#define sr_view_mouse (&cl_data_input_mouse)
#endif

/* 1 when SR_DRAW_SNAPSHOT is 1 or 2. */
int world_view_enabled(void);
/* The value of SR_DRAW_SNAPSHOT: 0, 1 or 2. */
int world_view_mode(void);
/* Main thread, while no tick runs: copy the active records and point the draw at the copy. */
void world_view_take(void);
/* Main thread, before the ticks run again: point the draw at the live arrays again. */
void world_view_release(void);

#if defined(SR_CLIENT_NATIVE) && !defined(WORLD_VIEW_KEEP_NAMES)
#define sr_data_human sr_view_human
#define sr_data_object sr_view_object
#define sr_data_item sr_view_item
#define sr_data_player sr_view_player
#define sr_data_bullet sr_view_bullet
#define sr_data_numofbullets (*sr_view_numofbullets)
#define cl_data_input_cursor (*sr_view_cursor)
#define cl_data_menu_items sr_view_menu_items
#define cl_data_menu_item_count (*sr_view_menu_count)
#endif

#endif /* CL_RENDER_WORLD_VIEW_H */
