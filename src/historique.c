#include <stdio.h>
#include <stdlib.h>
#include "historique.h"
#include "config.h"

/*
 * Libère un instant de l'historique et ses deux tableaux.
 */
static void historique_liberer_instant(InstantHistorique *instant)
{
    free(instant->positions);
    free(instant->etats);
    free(instant);
}

/*
 * Crée la photo de l'état actuel des robots (position et état).
 */
static InstantHistorique *historique_photographier(const Entrepot *e)
{
    InstantHistorique *instant = malloc(sizeof(InstantHistorique));
    int i = 0;
    Noeud *n;

    if (instant == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (historique)\n");
        exit(EXIT_FAILURE);
    }
    instant->tick = e->tick;
    instant->nb_robots = e->nb_robots;
    instant->positions = malloc(e->nb_robots * sizeof(Position));
    instant->etats = malloc(e->nb_robots * sizeof(ETAT_ROBOT));
    if (instant->positions == NULL || instant->etats == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (historique)\n");
        exit(EXIT_FAILURE);
    }
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        instant->positions[i] = r->position;
        instant->etats[i] = r->etat;
        i++;
    }
    return instant;
}

/*
 * Ajoute la photo du tick courant à la fin de l'historique. Au-delà de
 * TAILLE_HISTORIQUE éléments, le plus ancien (en tête) est supprimé.
 */
void historique_enregistrer(Entrepot *e)
{
    liste_double_ajouter_fin(&e->historique, historique_photographier(e));
    if (liste_double_taille(&e->historique) > TAILLE_HISTORIQUE) {
        historique_liberer_instant(liste_double_retirer_tete(&e->historique));
    }
}

/*
 * Supprime tout l'historique.
 */
void historique_vider(Entrepot *e)
{
    while (!liste_double_est_vide(&e->historique)) {
        historique_liberer_instant(liste_double_retirer_tete(&e->historique));
    }
    e->curseur_historique = NULL;
}
