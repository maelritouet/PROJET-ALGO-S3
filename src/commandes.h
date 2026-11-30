#ifndef COMMANDES_H
#define COMMANDES_H

#include "types.h"

/*
 * Commandes : arrivée (acceptation ou refus selon le stock), priorités,
 * affectation à un robot, découpage en tournées, dépôts et fin.
 */

double commandes_charge_max(TYPE_ROBOT type);
int commandes_robot_compatible(const Commande *c, const Robot *r);

void commandes_gerer_arrivees(Entrepot *e);
void commandes_affecter(Entrepot *e);

int commandes_reste_a_planifier(const Commande *c);
void commandes_planifier_tournee(Entrepot *e, Robot *r);
void commandes_annuler_dernier_arret(Robot *r);
void commandes_deposer(Entrepot *e, Robot *r, Produit *p);

Commande *commandes_chercher(const Entrepot *e, const char *id);
const char *commandes_nom_etat(ETAT_COMMANDE etat);

#endif
