#ifndef FILE_H
#define FILE_H

typedef struct NoeudFile {
    void *donnee;
    struct NoeudFile *suivant;
} NoeudFile;

typedef struct {
    NoeudFile *tete;
    NoeudFile *queue;
    int taille;
} File;

void file_initialiser(File *f);
void file_enfiler(File *f, void *donnee);
void *file_defiler(File *f);
void *file_premier(const File *f);
int file_contient(const File *f, const void *donnee);
int file_retirer(File *f, void *donnee);
int file_taille(const File *f);
int file_est_vide(const File *f);
void file_vider(File *f, int liberer_donnees);

#endif
