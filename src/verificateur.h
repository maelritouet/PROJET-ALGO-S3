#ifndef VERIFICATEUR_H
#define VERIFICATEUR_H

#include <stdio.h>
#include "types.h"

int verificateur_controler(TYPE_CASE **carte, int largeur, int hauteur,
                           const Position *avant, const Position *apres,
                           int nb_robots, FILE *journal, int tick);

#endif
