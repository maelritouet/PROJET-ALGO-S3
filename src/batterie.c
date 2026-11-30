#include <stdio.h>
#include <stdlib.h>
#include "batterie.h"
#include "carte.h"
#include "trajet.h"
#include "config.h"

/*
 * Règles de sécurité de la batterie (en dixièmes de %) :
 *   - "tour de refus" : nombre de cases que fait un robot refusé devant une
 *     station de charge (pas son tour) pour revenir devant elle. On prend
 *     le plus long sur toutes les stations C. La marge de sécurité vaut un
 *     tour de refus.
 *   - avant une tournée : batterie >= (tournée + retour vers une C) + 2 marges ;
 *   - à chaque pas : batterie après le pas >= (distance vers une C) + 1 marge,
 *     sinon le robot part se recharger tout de suite (urgence).
 * La marge d'urgence est plus petite que celle d'avant tournée : une
 * tournée acceptée ne déclenche donc pas d'urgence en chemin (sinon le
 * robot pourrait faire recharge / départ / recharge... sans avancer).
 */

/* Longueur utilisée quand un trajet est impossible (batterie jamais suffisante). */
#define LONGUEUR_IMPOSSIBLE 100000

/*
 * Alloue la table e->distance_charge (toutes les cases à -1).
 */
static void batterie_allouer_table(Entrepot *e)
{
    int x, y;

    e->distance_charge = malloc(e->hauteur * sizeof(int *));
    if (e->distance_charge == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (batterie)\n");
        exit(EXIT_FAILURE);
    }
    for (y = 0; y < e->hauteur; y++) {
        e->distance_charge[y] = malloc(e->largeur * sizeof(int));
        if (e->distance_charge[y] == NULL) {
            fprintf(stderr, "Erreur : memoire insuffisante (batterie)\n");
            exit(EXIT_FAILURE);
        }
        for (x = 0; x < e->largeur; x++) {
            e->distance_charge[y][x] = -1;
        }
    }
}

/*
 * Renvoie la longueur du trajet de p jusqu'à la station de charge la plus
 * proche, ou -1 si aucune n'est accessible.
 */
static int distance_charge_depuis(const Entrepot *e, Position p)
{
    int meilleure = -1, d;
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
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

/*
 * Calcule la longueur du plus long "tour de refus" parmi les stations C :
 * le robot quitte la case d'accès dans le sens de la flèche puis revient
 * dans la station.
 */
static int batterie_tour_de_refus(const Entrepot *e)
{
    int plus_long = 0, d;
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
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

/*
 * Prépare les données de batterie qui ne dépendent que de la carte
 * (calculées une seule fois, ce qui évite de refaire des BFS à chaque
 * tick) : la distance de chaque case à la station C la plus proche, et la
 * longueur du tour de refus.
 */
void batterie_preparer(Entrepot *e)
{
    int x, y;
    Position p;

    batterie_allouer_table(e);
    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            if (carte_est_circulation(e, x, y) || carte_est_station(e, x, y)) {
                p.x = x;
                p.y = y;
                e->distance_charge[y][x] = distance_charge_depuis(e, p);
            }
        }
    }
    e->tour_de_refus = batterie_tour_de_refus(e);
}

/*
 * Libère la table des distances (sans effet si elle n'existe pas).
 */
void batterie_liberer(Entrepot *e)
{
    int y;

    if (e->distance_charge == NULL) {
        return;
    }
    for (y = 0; y < e->hauteur; y++) {
        free(e->distance_charge[y]);
    }
    free(e->distance_charge);
    e->distance_charge = NULL;
}

/*
 * Renvoie la consommation d'un type de robot, en dixièmes de % par case.
 */
int batterie_consommation(TYPE_ROBOT type)
{
    if (type == ROBOT_LEGER) {
        return CONSO_LEGER;
    }
    if (type == ROBOT_STANDARD) {
        return CONSO_STANDARD;
    }
    return CONSO_LOURD;
}

/*
 * Marge de sécurité d'un robot : de quoi faire un tour de refus.
 */
int batterie_marge(const Entrepot *e, TYPE_ROBOT type)
{
    return e->tour_de_refus * batterie_consommation(type);
}

/*
 * Ajoute à *total la longueur du trajet de *depuis à "vers", puis avance
 * *depuis jusqu'à "vers". Si le trajet est impossible, *total devient très
 * grand.
 */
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

/*
 * Batterie nécessaire (dixièmes de %) pour la prochaine tournée du robot :
 * de sa position jusqu'à chaque arrêt dans l'ordre, puis jusqu'à la
 * station P de sa commande, puis jusqu'à la station C la plus proche,
 * plus deux marges. Le robot doit avoir une commande.
 */
int batterie_besoin_tournee(const Entrepot *e, const Robot *r)
{
    Position courante = r->position;
    Position station = r->commande->station->position;
    int total = 0;
    NoeudTrie *n;

    for (n = r->arrets.tete; n != NULL; n = n->suivant) {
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

/*
 * Renvoie 1 si le robot ne doit PAS aller sur la case "suivante" : après
 * ce pas, sa batterie ne suffirait plus pour atteindre la station C la
 * plus proche avec une marge. Il doit alors partir se recharger.
 * On regarde la case suivante et pas la case actuelle : sans raccourcis,
 * dépasser la dernière station C de la colonne de retour fait passer la
 * distance de recharge de quelques cases à un tour complet en un seul pas.
 */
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

/*
 * Retire la consommation d'une case à la batterie du robot (minimum 0).
 */
void batterie_consommer(Robot *r)
{
    r->batterie -= batterie_consommation(r->type);
    if (r->batterie < 0) {
        r->batterie = 0;
    }
}

/*
 * Recharge le robot de RECHARGE_PAR_TICK % (au maximum 100 %).
 */
void batterie_recharger(Robot *r)
{
    r->batterie += RECHARGE_PAR_TICK * 10;
    if (r->batterie > BATTERIE_PLEINE) {
        r->batterie = BATTERIE_PLEINE;
    }
}
