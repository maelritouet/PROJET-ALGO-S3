#ifndef VERIFICATEUR_H
#define VERIFICATEUR_H

#include <stdio.h>
#include "types.h"

/*
 * Vérificateur indépendant : il ne connaît pas la logique de la
 * simulation. Il reçoit seulement la carte et les positions des robots
 * avant et après un tick, et compte les erreurs :
 *   - deux robots sur une même case ;
 *   - un robot sur un mur ou une étagère ;
 *   - un déplacement de plus d'une case ;
 *   - un déplacement interdit par les flèches et les règles ;
 *   - un robot entré dans une case qui était occupée au début du tick.
 */

int verificateur_controler(TYPE_CASE **carte, int largeur, int hauteur,
                           const Position *avant, const Position *apres,
                           int nb_robots, FILE *journal, int tick);

#endif
