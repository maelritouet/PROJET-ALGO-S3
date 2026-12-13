#include <stdio.h>
#include <stdlib.h>
#include "trajet.h"
#include "carte.h"
#include "config.h"

int trajet_colonne_autorisee(const Entrepot *e, Position arrivee)
{
    if (RACCOURCIS) {
        return TOUTES_LES_ALLEES;
    }
    if (arrivee.y >= 2 && arrivee.y <= e->hauteur - 3
        && e->carte[arrivee.y][arrivee.x] == VERS_BAS) {
        return arrivee.x;
    }
    return AUCUNE_ALLEE;
}

static int trajet_voisins(const Entrepot *e, Position p, Position arrivee, int colonne, Position voisins[])
{
    int nb = 0;
    Position acces;
    if (carte_est_station(e, p.x, p.y)) {
        carte_case_acces(e, p, &voisins[0]);
        return 1;
    }
    voisins[nb++] = carte_case_suivante(e, p);
    if (p.y == 1 && p.x != e->largeur - 2 && e->carte[2][p.x] == VERS_BAS
        && (colonne == TOUTES_LES_ALLEES || colonne == p.x)) {
        voisins[nb].x = p.x;
        voisins[nb].y = 2;
        nb++;
    }
    if (carte_est_station(e, arrivee.x, arrivee.y)
        && carte_case_acces(e, arrivee, &acces) && carte_meme_position(acces, p)) {
        voisins[nb++] = arrivee;
    }
    return nb;
}

static int trajet_bfs(const Entrepot *e, Position depart, Position arrivee, int *parent)
{
    int nb_cases = e->largeur * e->hauteur;
    int *a_visiter = allouer(nb_cases * sizeof(int));
    int debut = 0, fin = 0, i, nb, courant, indice;
    int colonne = trajet_colonne_autorisee(e, arrivee);
    int but = arrivee.y * e->largeur + arrivee.x;
    Position p, voisins[4];
    for (i = 0; i < nb_cases; i++) {
        parent[i] = -1;
    }
    indice = depart.y * e->largeur + depart.x;
    parent[indice] = indice;
    a_visiter[fin++] = indice;
    while (debut < fin) {
        courant = a_visiter[debut++];
        if (courant == but) {
            free(a_visiter);
            return 1;
        }
        p.x = courant % e->largeur;
        p.y = courant / e->largeur;
        nb = trajet_voisins(e, p, arrivee, colonne, voisins);
        for (i = 0; i < nb; i++) {
            indice = voisins[i].y * e->largeur + voisins[i].x;
            if (parent[indice] == -1) {
                parent[indice] = courant;
                a_visiter[fin++] = indice;
            }
        }
    }
    free(a_visiter);
    return 0;
}

void trajet_calculer(const Entrepot *e, Position depart, Position arrivee, Liste *trajet)
{
    int *parent = allouer(e->largeur * e->hauteur * sizeof(int));
    int indice, indice_depart = depart.y * e->largeur + depart.x;
    Position *p;
    liste_vider(trajet, 1);
    if (trajet_bfs(e, depart, arrivee, parent)) {
        indice = arrivee.y * e->largeur + arrivee.x;
        while (indice != indice_depart) {
            p = allouer(sizeof(Position));
            p->x = indice % e->largeur;
            p->y = indice / e->largeur;
            liste_ajouter_tete(trajet, p);
            indice = parent[indice];
        }
    }
    free(parent);
}

int trajet_longueur(const Entrepot *e, Position depart, Position arrivee)
{
    int *parent = allouer(e->largeur * e->hauteur * sizeof(int));
    int indice, indice_depart = depart.y * e->largeur + depart.x;
    int longueur = -1;
    if (trajet_bfs(e, depart, arrivee, parent)) {
        longueur = 0;
        indice = arrivee.y * e->largeur + arrivee.x;
        while (indice != indice_depart) {
            longueur++;
            indice = parent[indice];
        }
    }
    free(parent);
    return longueur;
}
