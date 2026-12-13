#include <stdio.h>
#include <stdlib.h>
#include "station.h"
#include "carte.h"
#include "trajet.h"
#include "config.h"

static void station_creer(Entrepot *e, Position p, TYPE_CASE type, int numero)
{
    Station *s = allouer(sizeof(Station));
    snprintf(s->id, TAILLE_ID, "%c%d", type == STATION_PREPARATION ? 'P' : 'C', numero);
    s->type = type;
    s->position = p;
    carte_case_acces(e, p, &s->acces);
    file_initialiser(&s->file);
    s->present = NULL;
    s->nb_commandes = 0;
    liste_ajouter_fin(&e->stations, s);
}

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

void station_liberer_toutes(Entrepot *e)
{
    Station *s;
    while (!liste_est_vide(&e->stations)) {
        s = liste_retirer_tete(&e->stations);
        file_vider(&s->file, 0);
        free(s);
    }
}

Station *station_trouver(const Entrepot *e, Position p)
{
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (carte_meme_position(s->position, p)) {
            return s;
        }
    }
    return NULL;
}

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

void station_quitter_file(Station *s, Robot *r)
{
    file_retirer(&s->file, r);
}

int station_est_son_tour(const Station *s, const Robot *r)
{
    if (s->present != NULL) {
        return 0;
    }
    return file_est_vide(&s->file) || file_premier(&s->file) == r;
}

Station *station_charge_libre_a_acces(const Entrepot *e, Position p)
{
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE && s->present == NULL && file_est_vide(&s->file)
            && carte_meme_position(s->acces, p)) {
            return s;
        }
    }
    return NULL;
}

int station_charge_demandee(const Entrepot *e)
{
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_CHARGE && !file_est_vide(&s->file)) {
            return 1;
        }
    }
    return 0;
}

void station_entrer(Station *s, Robot *r)
{
    file_retirer(&s->file, r);
    s->present = r;
}

void station_sortir(Station *s, Robot *r)
{
    if (s->present == r) {
        s->present = NULL;
    }
}

Station *station_choisir_preparation(const Entrepot *e)
{
    Station *meilleure = NULL;
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        if (s->type == STATION_PREPARATION
            && (meilleure == NULL || s->nb_commandes < meilleure->nb_commandes)) {
            meilleure = s;
        }
    }
    return meilleure;
}

static int station_accepte(const Station *s, const Robot *r, int exiger_libre)
{
    if (exiger_libre) {
        return (s->present == NULL || s->present == r) && file_est_vide(&s->file);
    }
    return s->present == r || file_contient(&s->file, r)
        || file_taille(&s->file) < TAILLE_FILE_STATION;
}

Station *station_choisir_charge(const Entrepot *e, const Robot *r, int exiger_libre)
{
    Station *meilleure = NULL, *repli = NULL;
    int d_meilleure = 0, d_repli = 0, d;
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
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
