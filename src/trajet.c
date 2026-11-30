#include <stdio.h>
#include <stdlib.h>
#include "trajet.h"
#include "carte.h"
#include "config.h"

/*
 * Principe : chaque case de circulation est un sommet d'un graphe orienté.
 * Les voisins d'une case (les cases où l'on peut aller en un déplacement) :
 *   1. la case indiquée par sa flèche ;
 *   2. sur le couloir haut : la case du dessous si c'est une allée "v"
 *      (seulement l'allée autorisée, voir trajet_colonne_autorisee) ;
 *   3. la station d'arrivée, si la case courante est sa case d'accès ;
 *   4. depuis une station : sa case d'accès (pour en ressortir).
 * Le BFS visite les cases par distance croissante depuis le départ : la
 * première fois qu'il atteint l'arrivée, il a trouvé un plus court chemin.
 * On mémorise pour chaque case "d'où l'on vient" (tableau parent), puis on
 * remonte de l'arrivée jusqu'au départ pour construire la liste.
 */

/*
 * Indique dans quelle(s) allée(s) un robot du couloir haut a le droit de
 * descendre pour aller en "arrivee".
 *   - Avec RACCOURCIS : toutes les allées (on obtient le plus court chemin).
 *   - Règle de base : seulement l'allée qui contient la destination, ou
 *     aucune si la destination n'est pas dans une allée (station).
 * Renvoie TOUTES_LES_ALLEES, AUCUNE_ALLEE ou le numéro de colonne.
 */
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

/*
 * Remplit "voisins" avec les cases accessibles en un déplacement depuis p.
 * arrivee : destination du trajet (seule station où l'on a le droit d'entrer).
 * colonne : résultat de trajet_colonne_autorisee.
 * Renvoie le nombre de voisins (4 au maximum).
 */
static int trajet_voisins(const Entrepot *e, Position p, Position arrivee, int colonne, Position voisins[])
{
    int nb = 0;
    Position acces;

    /* Depuis une station, on ne peut que ressortir vers sa case d'accès. */
    if (carte_est_station(e, p.x, p.y)) {
        carte_case_acces(e, p, &voisins[0]);
        return 1;
    }

    /* 1. La case dans le sens de la flèche. */
    voisins[nb++] = carte_case_suivante(e, p);

    /* 2. Sur le couloir haut, on peut descendre dans une allée. */
    if (p.y == 1 && p.x != e->largeur - 2 && e->carte[2][p.x] == VERS_BAS
        && (colonne == TOUTES_LES_ALLEES || colonne == p.x)) {
        voisins[nb].x = p.x;
        voisins[nb].y = 2;
        nb++;
    }

    /* 3. Entrer dans la station d'arrivée si p est sa case d'accès. */
    if (carte_est_station(e, arrivee.x, arrivee.y)
        && carte_case_acces(e, arrivee, &acces) && carte_meme_position(acces, p)) {
        voisins[nb++] = arrivee;
    }
    return nb;
}

/*
 * Parcours en largeur depuis "depart" jusqu'à "arrivee".
 * parent : tableau de largeur*hauteur cases ; à la fin, parent[i] contient
 * l'indice de la case d'où l'on vient pour atteindre la case i (-1 si la
 * case n'a pas été atteinte). L'indice d'une case (x, y) vaut y*largeur + x.
 * Renvoie 1 si l'arrivée a été atteinte, 0 sinon.
 */
static int trajet_bfs(const Entrepot *e, Position depart, Position arrivee, int *parent)
{
    int nb_cases = e->largeur * e->hauteur;
    int *a_visiter = malloc(nb_cases * sizeof(int));   /* file du BFS */
    int debut = 0, fin = 0, i, nb, courant, indice;
    int colonne = trajet_colonne_autorisee(e, arrivee);
    int but = arrivee.y * e->largeur + arrivee.x;
    Position p, voisins[4];

    if (a_visiter == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (BFS)\n");
        exit(EXIT_FAILURE);
    }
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
            if (parent[indice] == -1) {          /* pas encore vue */
                parent[indice] = courant;
                a_visiter[fin++] = indice;
            }
        }
    }
    free(a_visiter);
    return 0;
}

/*
 * Alloue le tableau "parent" utilisé par le BFS.
 */
static int *trajet_allouer_parents(const Entrepot *e)
{
    int *parent = malloc(e->largeur * e->hauteur * sizeof(int));
    if (parent == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (BFS)\n");
        exit(EXIT_FAILURE);
    }
    return parent;
}

/*
 * Calcule le trajet de "depart" à "arrivee" et le range dans "trajet"
 * (l'ancien contenu est effacé). Le trajet reste vide si les deux cases
 * sont identiques ou si l'arrivée est inaccessible.
 */
void trajet_calculer(const Entrepot *e, Position depart, Position arrivee, Liste *trajet)
{
    int *parent = trajet_allouer_parents(e);
    int indice, indice_depart = depart.y * e->largeur + depart.x;
    Position *p;

    liste_vider(trajet, 1);
    if (trajet_bfs(e, depart, arrivee, parent)) {
        /* On remonte de l'arrivée vers le départ en ajoutant en tête :
           la liste se retrouve dans l'ordre du parcours. */
        indice = arrivee.y * e->largeur + arrivee.x;
        while (indice != indice_depart) {
            p = malloc(sizeof(Position));
            if (p == NULL) {
                fprintf(stderr, "Erreur : memoire insuffisante (trajet)\n");
                exit(EXIT_FAILURE);
            }
            p->x = indice % e->largeur;
            p->y = indice / e->largeur;
            liste_ajouter_tete(trajet, p);
            indice = parent[indice];
        }
    }
    free(parent);
}

/*
 * Renvoie le nombre de déplacements du trajet de "depart" à "arrivee",
 * ou -1 si l'arrivée est inaccessible.
 */
int trajet_longueur(const Entrepot *e, Position depart, Position arrivee)
{
    int *parent = trajet_allouer_parents(e);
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
