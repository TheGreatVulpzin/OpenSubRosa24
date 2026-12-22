/* A hosted tick fixes the initial bond count before it moves the game pools.
 * Item logic follows the physical solvers. Expired items, objects, particles
 * and bonds are removed in that order.
 */
#include "setup/physics.h"

#include "client.h"
#include "bonds.h"
#include "humans.h"
#include "items.h"
#include "objects.h"
#include "particles.h"
#include "sr_runtime.h"
#include "render/cityobjects.h"
#include "setup/bond_islands.h"
#include "setup/frame_log.h"

/* Run one physical tick and then expire each packed pool. */
void physicssimulation(void)
{
    sr_data_numofstaticbonds = sr_numofbonds;
    frame_log_zone_begin(12);
    particlesimulation();
    frame_log_zone_end(12);
    frame_log_zone_begin(13);
    objectsimulation();
    frame_log_zone_end(13);
    frame_log_zone_begin(14);
    cityobject_simulation();
    frame_log_zone_end(14);
    frame_log_zone_begin(15);
    humansimulation();
    frame_log_zone_end(15);
    frame_log_zone_begin(16);
    itemsimulation();
    frame_log_zone_end(16);
    frame_log_zone_begin(17);
    bond_islands_install();
    bondsimulation2();
    frame_log_zone_end(17);
    frame_log_zone_begin(18);
    itemlogic();
    itemtimetolive();
    objecttimetolive();
    particletimetolive();
    bondtimetolive();
    frame_log_zone_end(18);
}
