#include <stdio.h>
#include <stdlib.h>
#include "batterie.h"
#include "carte.h"
#include "trajet.h"
#include "config.h"

#define LONGUEUR_IMPOSSIBLE 100000

static void batterie_allouer_table(Entrepot *e)
{
    e->distance_charge = allouer(e->hauteur * sizeof(int *));
    for (int y = 0; y < e->hauteur; y++) {
        e->distance_charge[y] = allouer(e->largeur * sizeof(int));
        for (int x = 0; x < e->largeur; x++) {
            e->distance_charge[y][x] = -1;
        }
    }
}

static int distance_charge_depuis(const Entrepot *e, Position p)
{
    int meilleure = -1, d;
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE) {
            d = trajet_longueur(e, p, s->position);
            if (d >= 0 && (meilleure < 0 || d < meilleure)) {
                meilleure = d;
            }
        }
    }
    return meilleure;
}

static int batterie_tour_de_refus(const Entrepot *e)
{
    int plus_long = 0, d;
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE) {
            d = 1 + trajet_longueur(e, carte_case_suivante(e, s->acces), s->position);
            if (d > plus_long) {
                plus_long = d;
            }
        }
    }
    return plus_long;
}

void batterie_preparer(Entrepot *e)
{
    Position p;
    batterie_allouer_table(e);
    for (int y = 0; y < e->hauteur; y++) {
        for (int x = 0; x < e->largeur; x++) {
            if (carte_est_circulation(e, x, y) || carte_est_station(e, x, y)) {
                p.x = x;
                p.y = y;
                e->distance_charge[y][x] = distance_charge_depuis(e, p);
            }
        }
    }
    e->tour_de_refus = batterie_tour_de_refus(e);
}

void batterie_liberer(Entrepot *e)
{
    if (e->distance_charge == NULL) {
        return;
    }
    for (int y = 0; y < e->hauteur; y++) {
        free(e->distance_charge[y]);
    }
    free(e->distance_charge);
    e->distance_charge = NULL;
}

int batterie_consommation(TYPE_ROBOT type)
{
    int consommations[] = {CONSO_LEGER, CONSO_STANDARD, CONSO_LOURD};
    return consommations[type];
}

int batterie_marge(const Entrepot *e, TYPE_ROBOT type)
{
    return e->tour_de_refus * batterie_consommation(type);
}

static void ajouter_etape(const Entrepot *e, Position *depuis, Position vers, int *total)
{
    int d = trajet_longueur(e, *depuis, vers);
    if (d < 0) {
        *total += LONGUEUR_IMPOSSIBLE;
    } else {
        *total += d;
    }
    *depuis = vers;
}

int batterie_besoin_tournee(const Entrepot *e, const Robot *r)
{
    Position courante = r->position;
    Position station = r->commande->station->position;
    int total = 0;
    for (NoeudTrie *n = r->arrets.tete; n != NULL; n = n->suivant) {
        Arret *a = n->donnee;
        ajouter_etape(e, &courante, a->produit->prelevement, &total);
    }
    ajouter_etape(e, &courante, station, &total);
    if (e->distance_charge[station.y][station.x] < 0) {
        total += LONGUEUR_IMPOSSIBLE;
    } else {
        total += e->distance_charge[station.y][station.x];
    }
    return total * batterie_consommation(r->type) + 2 * batterie_marge(e, r->type);
}

int batterie_en_danger(const Entrepot *e, const Robot *r, Position suivante)
{
    int d = e->distance_charge[suivante.y][suivante.x];
    int besoin;
    if (d < 0) {
        return 0;
    }
    besoin = (d + 1) * batterie_consommation(r->type) + batterie_marge(e, r->type);
    return r->batterie < besoin;
}

void batterie_consommer(Robot *r)
{
    r->batterie -= batterie_consommation(r->type);
    if (r->batterie < 0) {
        r->batterie = 0;
    }
}

void batterie_recharger(Robot *r)
{
    r->batterie += RECHARGE_PAR_TICK * 10;
    if (r->batterie > BATTERIE_PLEINE) {
        r->batterie = BATTERIE_PLEINE;
    }
}
