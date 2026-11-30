#ifndef INTERACTION_H
#define INTERACTION_H

#include "types.h"

/*
 * Commandes interactives, avec la bibliothèque standard seulement :
 * la saisie se fait avec fgets à une invite affichée sous la carte.
 */

int interaction_avant_tick(Entrepot *e);
void interaction_afficher_direct(const Entrepot *e);

#endif
