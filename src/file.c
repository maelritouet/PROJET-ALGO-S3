#include <stdio.h>
#include <stdlib.h>
#include "file.h"
#include "liste.h"

void file_initialiser(File *f)
{
    f->tete = NULL;
    f->queue = NULL;
    f->taille = 0;
}

void file_enfiler(File *f, void *donnee)
{
    NoeudFile *n = allouer(sizeof(NoeudFile));
    n->donnee = donnee;
    n->suivant = NULL;
    if (f->queue == NULL) {
        f->tete = n;
    } else {
        f->queue->suivant = n;
    }
    f->queue = n;
    f->taille++;
}

/* Retire l'élément en tête de file et le renvoie (NULL si vide). */
void *file_defiler(File *f)
{
    NoeudFile *ancien = f->tete;
    void *donnee;

    if (ancien == NULL) {
        return NULL;
    }
    donnee = ancien->donnee;
    f->tete = ancien->suivant;
    if (f->tete == NULL) {
        f->queue = NULL;
    }
    free(ancien);
    f->taille--;
    return donnee;
}

/* Renvoie l'élément en tête sans le retirer (NULL si vide). */
void *file_premier(const File *f)
{
    if (f->tete == NULL) {
        return NULL;
    }
    return f->tete->donnee;
}

int file_contient(const File *f, const void *donnee)
{
    NoeudFile *courant = f->tete;

    while (courant != NULL) {
        if (courant->donnee == donnee) {
            return 1;
        }
        courant = courant->suivant;
    }
    return 0;
}

/* Retire "donnee" de la file où qu'il soit (cas d'un robot qui abandonne
 * une file d'attente, par exemple s'il tombe en panne).
 * Renvoie 1 si l'élément a été retiré, 0 s'il n'était pas dans la file. */
int file_retirer(File *f, void *donnee)
{
    NoeudFile *precedent = NULL;
    NoeudFile *courant = f->tete;

    while (courant != NULL && courant->donnee != donnee) {
        precedent = courant;
        courant = courant->suivant;
    }
    if (courant == NULL) {
        return 0;
    }
    if (precedent == NULL) {
        f->tete = courant->suivant;
    } else {
        precedent->suivant = courant->suivant;
    }
    if (f->queue == courant) {
        f->queue = precedent;
    }
    free(courant);
    f->taille--;
    return 1;
}

int file_taille(const File *f)
{
    return f->taille;
}

int file_est_vide(const File *f)
{
    return f->tete == NULL;
}

/* Vide la file. Si liberer_donnees vaut 1, fait aussi free() sur chaque élément. */
void file_vider(File *f, int liberer_donnees)
{
    void *donnee;

    while (f->tete != NULL) {
        donnee = file_defiler(f);
        if (liberer_donnees) {
            free(donnee);
        }
    }
}
