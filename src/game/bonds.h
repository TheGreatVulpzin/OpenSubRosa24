/* The bond solver. See bonds.c. */
#ifndef SR_BONDS_H
#define SR_BONDS_H

#include <stdint.h>

void bondsimulation2(void);

/* The slots in use, from the lowest number up. bondsimulation2 fills the lists once for each tick, so the 32 solver passes do not read the
 * empty slots of the pools. bond_list_objects gives the number of the objects in use. Outside bondsimulation2 it fills the list first. */
extern int bond_active_objects[];
int bond_list_objects(void);

/* A test hook, NULL in normal play. When it is set, bondsimulation2 calls it after each pass with the largest velocity change of that pass (one
 * number for the particles and one for the bones of the humans). It tells how many of the 32 passes still change anything. */
extern void (*bond_pass_probe)(int pass, float particles, float bones, int over_a, int over_b, int total);

/* A test hook, NULL in normal play. When it is set, each pass runs one sweep for each bond type, and the hook is called before (phase 0) and after
 * (phase 1, with the number of bonds that the sweep solved) each sweep. It times the types. The order of the bonds changes, so use it only to measure. */
extern void (*bond_type_probe)(int type, int phase, int count);

/* The bodies that one bond writes(a solver on more than one thread). Each pass reads the velocities and only adds to the changes dv
 * and dw of the bodies that a bond holds. Two bonds that hold no body in common can run at the same time, and two that do must run in bond order
 * so the sums keep their bits. A body here is a unit that is as large as it can be and still safe: a particle, a whole human (all 15 bones), an
 * item, or an object (its wheels and wheel bodies). bond_units writes the keys of the units of bond i into keys[4] and returns how many.
 * A key is kind * 65536 + index. */
enum { BOND_UNIT_PARTICLE = 0, BOND_UNIT_HUMAN = 1, BOND_UNIT_ITEM = 2, BOND_UNIT_OBJECT = 3 };
int bond_units(int i, unsigned keys[4]);

/* Solves bond i for the pass that runs now, as one step of a pass. It is the body of the loop of a pass. */
void bond_solve(int i);

/* Two hooks for a solver on more than one thread, NULL in normal play. bond_tick_hook runs once for each tick, after the lists of the passes are
 * built and before pass 0. bond_pass_hook runs for each pass with the bonds of that pass in bond order. It returns 1 if it solved them all, and 0
 * to leave them to the normal loop. */
extern void (*bond_tick_hook)(void);
extern int (*bond_pass_hook)(int pass, const uint16_t *list, int count);

#endif /* SR_BONDS_H */
