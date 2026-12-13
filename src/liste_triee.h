#ifndef LISTE_TRIEE_H
#define LISTE_TRIEE_H

typedef struct NoeudTrie {
    int cle;
    void *donnee;
    struct NoeudTrie *suivant;
} NoeudTrie;

typedef struct {
    NoeudTrie *tete;
    int taille;
} ListeTriee;

void liste_triee_initialiser(ListeTriee *l);
void liste_triee_inserer(ListeTriee *l, int cle, void *donnee);
void *liste_triee_premier(const ListeTriee *l);
int liste_triee_premiere_cle(const ListeTriee *l);
int liste_triee_derniere_cle(const ListeTriee *l);
void *liste_triee_retirer_tete(ListeTriee *l);
int liste_triee_retirer(ListeTriee *l, void *donnee);
int liste_triee_taille(const ListeTriee *l);
int liste_triee_est_vide(const ListeTriee *l);
void liste_triee_vider(ListeTriee *l, int liberer_donnees);

#endif
