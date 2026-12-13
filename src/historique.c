#include <stdio.h>
#include <stdlib.h>
#include "historique.h"
#include "config.h"

static void liberer_photo(InstantHistorique *photo)
{
    free(photo->positions);
    free(photo->etats);
    free(photo);
}

static InstantHistorique *prendre_photo(const Entrepot *e)
{
    InstantHistorique *photo;
    Noeud *n;
    Robot *r;
    int i;
    photo = allouer(sizeof(InstantHistorique));
    photo->tick = e->tick;
    photo->nb_robots = e->nb_robots;
    photo->positions = allouer(e->nb_robots * sizeof(Position));
    photo->etats = allouer(e->nb_robots * sizeof(ETAT_ROBOT));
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

void historique_enregistrer(Entrepot *e)
{
    InstantHistorique *ancienne;
    liste_double_ajouter_fin(&e->historique, prendre_photo(e));
    if (liste_double_taille(&e->historique) > TAILLE_HISTORIQUE) {
        ancienne = liste_double_retirer_tete(&e->historique);
        liberer_photo(ancienne);
    }
}

void historique_vider(Entrepot *e)
{
    InstantHistorique *photo;
    while (!liste_double_est_vide(&e->historique)) {
        photo = liste_double_retirer_tete(&e->historique);
        liberer_photo(photo);
    }
    e->curseur_historique = NULL;
}
