#ifndef BATTERIE_H
#define BATTERIE_H

#include "types.h"

#define BATTERIE_PLEINE 1000

void batterie_preparer(Entrepot *e);
void batterie_liberer(Entrepot *e);

int batterie_consommation(TYPE_ROBOT type);
int batterie_marge(const Entrepot *e, TYPE_ROBOT type);
int batterie_besoin_tournee(const Entrepot *e, const Robot *r);
int batterie_en_danger(const Entrepot *e, const Robot *r, Position suivante);

void batterie_consommer(Robot *r);
void batterie_recharger(Robot *r);

#endif
