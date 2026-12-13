#ifndef SIMULATION_H
#define SIMULATION_H

#include "types.h"

void simulation_initialiser(Entrepot *e);
void simulation_tick(Entrepot *e);
int simulation_terminee(const Entrepot *e);
void simulation_liberer(Entrepot *e);

Robot *simulation_robot_en(const Entrepot *e, Position p);
Robot *simulation_chercher_robot(const Entrepot *e, const char *id);

#endif
