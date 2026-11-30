#ifndef STATION_H
#define STATION_H

#include "types.h"

/*
 * Stations de préparation (P) et de charge (C) : création, files
 * d'attente (3 robots au plus), entrée / sortie, choix d'une station.
 */

void station_creer_toutes(Entrepot *e);
void station_liberer_toutes(Entrepot *e);
Station *station_trouver(const Entrepot *e, Position p);

int station_rejoindre_file(Station *s, Robot *r);
void station_quitter_file(Station *s, Robot *r);
int station_est_son_tour(const Station *s, const Robot *r);
Station *station_charge_libre_a_acces(const Entrepot *e, Position p);
int station_charge_demandee(const Entrepot *e);
void station_entrer(Station *s, Robot *r);
void station_sortir(Station *s, Robot *r);

Station *station_choisir_preparation(const Entrepot *e);
Station *station_choisir_charge(const Entrepot *e, const Robot *r, int exiger_libre);

#endif
