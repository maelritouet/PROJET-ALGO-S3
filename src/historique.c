#include <stdio.h>
#include <stdlib.h>
#include "historique.h"
#include "config.h"

/*
 * HISTORIQUE
 *
 * À la fin de chaque tick, on prend une "photo" des robots :
 * pour chaque robot, sa position et son état.
 *
 * Les photos sont rangées dans une liste doublement chaînée
 * (e->historique) : la plus ancienne en tête, la plus récente en queue.
 * Grâce aux pointeurs "precedent" et "suivant", on peut ensuite
 * reculer et avancer dans le temps (commandes b et a, voir interaction.c).
 *
 * On ne garde que les TAILLE_HISTORIQUE (300) dernières photos.
 */

/*
 * Libère une photo.
 * Attention : une photo contient 2 tableaux alloués avec malloc,
 * il faut donc 3 free (les 2 tableaux, puis la photo elle-même).
 */
static void liberer_photo(InstantHistorique *photo)
{
    free(photo->positions);
    free(photo->etats);
    free(photo);
}

/*
 * Crée une nouvelle photo de l'état actuel des robots.
 */
static InstantHistorique *prendre_photo(const Entrepot *e)
{
    InstantHistorique *photo;
    Noeud *n;
    Robot *r;
    int i;

    /* 1. On alloue la photo et ses deux tableaux (une case par robot). */
    photo = malloc(sizeof(InstantHistorique));
    if (photo == NULL) {
        fprintf(stderr, "Erreur : plus de memoire pour l'historique\n");
        exit(EXIT_FAILURE);
    }
    photo->tick = e->tick;
    photo->nb_robots = e->nb_robots;
    photo->positions = malloc(e->nb_robots * sizeof(Position));
    photo->etats = malloc(e->nb_robots * sizeof(ETAT_ROBOT));
    if (photo->positions == NULL || photo->etats == NULL) {
        fprintf(stderr, "Erreur : plus de memoire pour l'historique\n");
        exit(EXIT_FAILURE);
    }

    /* 2. On parcourt la liste des robots et on recopie position et état.
          Le i-ème robot de la liste va dans la case i des tableaux. */
    i = 0;
    n = e->robots.tete;
    while (n != NULL) {
        r = n->donnee;
        photo->positions[i] = r->position;
        photo->etats[i] = r->etat;
        i++;
        n = n->suivant;
    }
    return photo;
}

/*
 * Appelée par la simulation à la fin de chaque tick.
 * Ajoute la photo du tick à la fin de la liste.
 * S'il y a plus de TAILLE_HISTORIQUE photos, on supprime la plus ancienne.
 */
void historique_enregistrer(Entrepot *e)
{
    InstantHistorique *ancienne;

    liste_double_ajouter_fin(&e->historique, prendre_photo(e));

    if (liste_double_taille(&e->historique) > TAILLE_HISTORIQUE) {
        ancienne = liste_double_retirer_tete(&e->historique);
        liberer_photo(ancienne);
    }
}

/*
 * Appelée à la fin du programme : supprime toutes les photos.
 */
void historique_vider(Entrepot *e)
{
    InstantHistorique *photo;

    while (!liste_double_est_vide(&e->historique)) {
        photo = liste_double_retirer_tete(&e->historique);
        liberer_photo(photo);
    }
    e->curseur_historique = NULL;
}
