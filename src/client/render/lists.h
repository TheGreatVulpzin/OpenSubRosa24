/* Frame models, sector shadows and display modes. */
#ifndef CL_RENDER_LISTS_H
#define CL_RENDER_LISTS_H
#include "sr_types.h"
void __cdecl render_buildareasectorshadow(void);
/* Tell the shadow volumes of the sectors that a sector changed, so the next frame builds them again. */
void sector_shadow_invalidate(void);
/* 1 when the light has moved so little since a cache was built that the shadows look the same. The sun of the day cycle moves in every tick, but a
 * half turn takes 2.6 million ticks, so the volumes can wait until it has moved by SHADOW_LIGHT_TOLERANCE (a unit vector, about 10 seconds). */
#define SHADOW_LIGHT_TOLERANCE 0.0005f
int shadow_light_same(const float *built, const float *now);
/* 1 when the last call of render_buildareasectorshadow built the volumes again, 0 when it kept the ones of the frame before. */
int sector_shadow_rebuilt(void);
/* The same for the shadow volumes of the interiors of one sector, and for all of them (a new area). */
void interior_shadow_invalidate(int sector);
void interior_shadow_invalidate_all(void);
/* How many sectors took their volumes from the cache and how many built them, since the start. */
int interior_shadow_hits(void);
int interior_shadow_misses(void);
void __cdecl render_areasectorshadow(void);
void __cdecl buildhumanmodel(int human, int model);
void __cdecl frame_addmodel(int model, const int textures[4], uint32_t flags, const vec3 *pos, const vec3 rot[3]);
void __cdecl rendermodellist(int mode);
void __cdecl frame_rendermessages(void);
void __cdecl screenshot(void);
void __cdecl listvideomodes(void);
#endif
