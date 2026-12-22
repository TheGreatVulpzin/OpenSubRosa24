/* Islands of bonds for a solver on more than one thread. See bond_islands.c. */
#ifndef SR_BOND_ISLANDS_H
#define SR_BOND_ISLANDS_H

/* The key solverthreads of config.txt: -1 (the default) lets the number of solver workers follow the PC, 0 turns the workers off, n sets n workers. It counts only
 * when the button Multithreading is on and the variable SR_SOLVER_THREADS is not set. */
extern int cl_solver_threads;

/* Reads the switches (SR_ISLAND_LOG=path) and sets the hooks of the solver. Call it once, before the first tick. */
void bond_islands_install(void);

#endif /* SR_BOND_ISLANDS_H */
