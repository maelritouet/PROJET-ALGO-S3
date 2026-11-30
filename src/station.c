#include <stdio.h>
#include <stdlib.h>
#include "station.h"
#include "carte.h"
#include "trajet.h"
#include "config.h"

/*
 * Crée une station à la position p et l'ajoute à la liste des stations.
 * numero : numéro de la station dans son type (1 pour P1 ou C1...).
 */
static void station_creer(Entrepot *e, Position p, TYPE_CASE type, int numero)
{
    Station *s = malloc(sizeof(Station));
    if (s == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (station)\n");
        exit(EXIT_FAILURE);
    }
    snprintf(s->id, TAILLE_ID, "%c%d", type == STATION_PREPARATION ? 'P' : 'C', numero);
    s->type = type;
    s->position = p;
    carte_case_acces(e, p, &s->acces);
    file_initialiser(&s->file);
    s->present = NULL;
    s->nb_commandes = 0;
    liste_ajouter_fin(&e->stations, s);
}

/*
 * Parcourt la carte dans l'ordre de lecture (gauche à droite, puis haut en
 * bas) et crée les stations P1, P2... et C1, C2...
 * La carte doit avoir été vérifiée avant (chaque station a une case d'accès).
 */
void station_creer_toutes(Entrepot *e)
{
    int x, y, nb_p = 0, nb_c = 0;
    Position p;

    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            p.x = x;
            p.y = y;
            if (e->carte[y][x] == STATION_PREPARATION) {
                nb_p++;
                station_creer(e, p, STATION_PREPARATION, nb_p);
            } else if (e->carte[y][x] == STATION_CHARGE) {
                nb_c++;
                station_creer(e, p, STATION_CHARGE, nb_c);
            }
        }
    }
}

/*
 * Libère toutes les stations (leurs files ne contiennent que des pointeurs
 * vers des robots, qui ne sont pas libérés ici).
 */
void station_liberer_toutes(Entrepot *e)
{
    Station *s;

    while (!liste_est_vide(&e->stations)) {
        s = liste_retirer_tete(&e->stations);
        file_vider(&s->file, 0);
        free(s);
    }
}

/*
 * Renvoie la station située en p, ou NULL s'il n'y en a pas.
 */
Station *station_trouver(const Entrepot *e, Position p)
{
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (carte_meme_position(s->position, p)) {
            return s;
        }
    }
    return NULL;
}

/*
 * Met le robot dans la file d'attente de la station s'il n'y est pas déjà
 * et s'il reste de la place (TAILLE_FILE_STATION robots au plus).
 * Renvoie 1 si le robot est dans la file (ou déjà dans la station), 0 si
 * la file est pleine.
 */
int station_rejoindre_file(Station *s, Robot *r)
{
    if (s->present == r || file_contient(&s->file, r)) {
        return 1;
    }
    if (file_taille(&s->file) >= TAILLE_FILE_STATION) {
        return 0;
    }
    file_enfiler(&s->file, r);
    return 1;
}

/*
 * Retire le robot de la file d'attente de la station (s'il y est).
 */
void station_quitter_file(Station *s, Robot *r)
{
    file_retirer(&s->file, r);
}

/*
 * C'est le tour du robot si la station est vide et que la file est vide
 * ou qu'il en est le premier. Renvoie 1 si c'est son tour, 0 sinon.
 */
int station_est_son_tour(const Station *s, const Robot *r)
{
    if (s->present != NULL) {
        return 0;
    }
    return file_est_vide(&s->file) || file_premier(&s->file) == r;
}

/*
 * Renvoie la station de charge complètement libre (personne dedans, file
 * vide) dont la case d'accès est p, ou NULL s'il n'y en a pas.
 */
Station *station_charge_libre_a_acces(const Entrepot *e, Position p)
{
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE && s->present == NULL && file_est_vide(&s->file)
            && carte_meme_position(s->acces, p)) {
            return s;
        }
    }
    return NULL;
}

/*
 * Renvoie 1 si au moins un robot attend dans la file d'une station de
 * charge (un robot garé doit alors libérer sa place).
 */
int station_charge_demandee(const Entrepot *e)
{
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE && !file_est_vide(&s->file)) {
            return 1;
        }
    }
    return 0;
}

/*
 * Le robot entre dans la station : il sort de la file et devient le robot
 * présent.
 */
void station_entrer(Station *s, Robot *r)
{
    file_retirer(&s->file, r);
    s->present = r;
}

/*
 * Le robot quitte la station, qui redevient libre.
 */
void station_sortir(Station *s, Robot *r)
{
    if (s->present == r) {
        s->present = NULL;
    }
}

/*
 * Choisit la station de préparation d'une nouvelle commande : celle qui a
 * le moins de commandes affectées non terminées (à égalité, le plus petit
 * numéro, c'est-à-dire la première dans la liste).
 * Renvoie la station choisie.
 */
Station *station_choisir_preparation(const Entrepot *e)
{
    Station *meilleure = NULL;
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_PREPARATION
            && (meilleure == NULL || s->nb_commandes < meilleure->nb_commandes)) {
            meilleure = s;
        }
    }
    return meilleure;
}

/*
 * Renvoie 1 si la station de charge s peut accueillir le robot r :
 *   exiger_libre = 1 : personne dedans (sauf r) et file vide ;
 *   exiger_libre = 0 : il reste de la place dans la file (ou r y est déjà).
 */
static int station_accepte(const Station *s, const Robot *r, int exiger_libre)
{
    if (exiger_libre) {
        return (s->present == NULL || s->present == r) && file_est_vide(&s->file);
    }
    return s->present == r || file_contient(&s->file, r)
        || file_taille(&s->file) < TAILLE_FILE_STATION;
}

/*
 * Choisit la station de charge la plus proche du robot (en longueur de
 * trajet) parmi celles qui l'acceptent (voir station_accepte).
 * Si exiger_libre vaut 0 et qu'aucune n'a de place, renvoie quand même la
 * plus proche (le robot réessaiera d'entrer dans la file en chemin).
 * Renvoie NULL si aucune station ne convient.
 */
Station *station_choisir_charge(const Entrepot *e, const Robot *r, int exiger_libre)
{
    Station *meilleure = NULL, *repli = NULL;
    int d_meilleure = 0, d_repli = 0, d;
    Noeud *n;

    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type != STATION_CHARGE) {
            continue;
        }
        d = trajet_longueur(e, r->position, s->position);
        if (d < 0) {
            continue;
        }
        if (station_accepte(s, r, exiger_libre) && (meilleure == NULL || d < d_meilleure)) {
            meilleure = s;
            d_meilleure = d;
        }
        if (repli == NULL || d < d_repli) {
            repli = s;
            d_repli = d;
        }
    }
    if (meilleure == NULL && !exiger_libre) {
        return repli;
    }
    return meilleure;
}
