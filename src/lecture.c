#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lecture.h"
#include "carte.h"
#include "station.h"
#include "config.h"

#define TAILLE_LIGNE 1024
#define TAILLE_CHEMIN 512
#define MAX_CHAMPS 8

/* ------------------------------------------------------------------ */
/*                      Outils de lecture de texte                     */
/* ------------------------------------------------------------------ */

/*
 * Lit une ligne du fichier et retire le saut de ligne final ("\n" ou "\r\n").
 * Renvoie 1 si une ligne a été lue, 0 en fin de fichier,
 * -1 si la ligne est trop longue pour le tampon.
 */
static int lire_ligne(FILE *f, char *ligne, int taille)
{
    int longueur;

    if (fgets(ligne, taille, f) == NULL) {
        return 0;
    }
    longueur = strlen(ligne);
    if (longueur == taille - 1 && ligne[longueur - 1] != '\n' && !feof(f)) {
        return -1;
    }
    while (longueur > 0 && (ligne[longueur - 1] == '\n' || ligne[longueur - 1] == '\r')) {
        ligne[longueur - 1] = '\0';
        longueur--;
    }
    return 1;
}

/*
 * Renvoie 1 si la ligne ne contient que des espaces (ou rien).
 */
static int ligne_est_vide(const char *ligne)
{
    int i;

    for (i = 0; ligne[i] != '\0'; i++) {
        if (ligne[i] != ' ' && ligne[i] != '\t') {
            return 0;
        }
    }
    return 1;
}

/*
 * Découpe "ligne" en champs séparés par "sep" (la ligne est modifiée :
 * chaque séparateur est remplacé par '\0').
 * champs : reçoit au plus "max" pointeurs vers le début des champs.
 * Renvoie le nombre total de champs trouvés (même s'il dépasse max).
 */
static int decouper(char *ligne, char sep, char *champs[], int max)
{
    int nb = 0;
    char *debut = ligne;
    char *separateur;

    while (1) {
        if (nb < max) {
            champs[nb] = debut;
        }
        nb++;
        separateur = strchr(debut, sep);
        if (separateur == NULL) {
            return nb;
        }
        *separateur = '\0';
        debut = separateur + 1;
    }
}

/*
 * Convertit un texte en entier. Renvoie 1 si tout le texte est un entier
 * valide, 0 sinon.
 */
static int lire_entier(const char *texte, int *valeur)
{
    char *fin;
    long v;

    if (texte[0] == '\0') {
        return 0;
    }
    v = strtol(texte, &fin, 10);
    if (*fin != '\0') {
        return 0;
    }
    *valeur = (int)v;
    return 1;
}

/*
 * Convertit un texte en nombre réel (séparateur décimal '.').
 * Renvoie 1 si tout le texte est un nombre valide, 0 sinon.
 */
static int lire_reel(const char *texte, double *valeur)
{
    char *fin;

    if (texte[0] == '\0') {
        return 0;
    }
    *valeur = strtod(texte, &fin);
    return *fin == '\0';
}

/*
 * Copie un texte dans un tableau de "taille" caractères, en le tronquant
 * si nécessaire (le résultat est toujours terminé par '\0').
 */
static void copier_texte(char *destination, const char *source, int taille)
{
    strncpy(destination, source, taille - 1);
    destination[taille - 1] = '\0';
}

/*
 * Ouvre le fichier "nom" du dossier et construit son chemin complet dans
 * "chemin". Écrit un message si l'ouverture échoue.
 * Renvoie le fichier ouvert ou NULL.
 */
static FILE *ouvrir(const char *dossier, const char *nom, char *chemin)
{
    FILE *f;

    snprintf(chemin, TAILLE_CHEMIN, "%s/%s", dossier, nom);
    f = fopen(chemin, "r");
    if (f == NULL) {
        fprintf(stderr, "%s:0: impossible d'ouvrir le fichier\n", chemin);
    }
    return f;
}

/* ------------------------------------------------------------------ */
/*                        Initialisation                               */
/* ------------------------------------------------------------------ */

/*
 * Met l'entrepôt dans un état vide et cohérent (toutes les listes vides,
 * aucun tableau alloué). À appeler avant la lecture.
 */
void entrepot_initialiser(Entrepot *e)
{
    e->largeur = 0;
    e->hauteur = 0;
    e->carte = NULL;
    liste_initialiser(&e->robots);
    liste_initialiser(&e->produits);
    liste_initialiser(&e->stations);
    liste_initialiser(&e->commandes);
    liste_triee_initialiser(&e->commandes_a_venir);
    liste_triee_initialiser(&e->express_en_attente);
    file_initialiser(&e->standard_en_attente);
    liste_initialiser(&e->commandes_terminees);
    liste_double_initialiser(&e->historique);
    e->tick = 0;
    e->stats.erreurs = 0;
    e->stats.ticks_inactifs = 0;
    e->stats.bloque = 0;
    e->stats.quitte = 0;
    e->nb_robots = 0;
    e->positions_avant = NULL;
    e->positions_apres = NULL;
    e->distance_charge = NULL;
    e->tour_de_refus = 0;
    e->journal = NULL;
    e->message[0] = '\0';
    e->ticks_a_enchainer = 0;
    e->delai_ms = VITESSE_MS;
    e->curseur_historique = NULL;
}

/* ------------------------------------------------------------------ */
/*                              carte.txt                              */
/* ------------------------------------------------------------------ */

/*
 * Lit la première ligne de carte.txt (largeur et hauteur) et alloue la carte.
 * Renvoie 1 si c'est correct, 0 sinon.
 */
static int lecture_dimensions(Entrepot *e, FILE *f, const char *chemin)
{
    char ligne[TAILLE_LIGNE];
    char *champs[MAX_CHAMPS];
    int largeur, hauteur;

    if (lire_ligne(f, ligne, TAILLE_LIGNE) != 1) {
        fprintf(stderr, "%s:1: dimensions manquantes\n", chemin);
        return 0;
    }
    if (decouper(ligne, ' ', champs, MAX_CHAMPS) != 2
        || !lire_entier(champs[0], &largeur) || !lire_entier(champs[1], &hauteur)) {
        fprintf(stderr, "%s:1: ligne mal formee : \"largeur hauteur\" attendu\n", chemin);
        return 0;
    }
    if (largeur < 5 || hauteur < 5 || largeur > 1000 || hauteur > 1000) {
        fprintf(stderr, "%s:1: dimensions invalides (%d x %d)\n", chemin, largeur, hauteur);
        return 0;
    }
    carte_allouer(e, largeur, hauteur);
    return 1;
}

/*
 * Lit la rangée y de la carte (ligne y + 2 du fichier).
 * Renvoie 1 si elle est correcte, 0 sinon.
 */
static int lecture_rangee(Entrepot *e, FILE *f, const char *chemin, int y)
{
    char ligne[TAILLE_LIGNE];
    int x, longueur, resultat;

    resultat = lire_ligne(f, ligne, TAILLE_LIGNE);
    if (resultat == 0) {
        fprintf(stderr, "%s:%d: dimensions fausses : %d rangees annoncees, seulement %d presentes\n",
                chemin, y + 2, e->hauteur, y);
        return 0;
    }
    longueur = (resultat == -1) ? TAILLE_LIGNE : (int)strlen(ligne);
    if (longueur != e->largeur) {
        fprintf(stderr, "%s:%d: dimensions fausses : rangee de %d cases au lieu de %d\n",
                chemin, y + 2, longueur, e->largeur);
        return 0;
    }
    for (x = 0; x < e->largeur; x++) {
        if (!carte_type_depuis_caractere(ligne[x], &e->carte[y][x])) {
            fprintf(stderr, "%s:%d: symbole inconnu '%c' en (%d,%d)\n", chemin, y + 2, ligne[x], x, y);
            return 0;
        }
    }
    return 1;
}

/*
 * Lit carte.txt, vérifie son organisation et crée les stations.
 * Renvoie 1 si la carte est valide, 0 sinon.
 */
static int lecture_carte(Entrepot *e, const char *dossier)
{
    char chemin[TAILLE_CHEMIN];
    char ligne[TAILLE_LIGNE];
    FILE *f = ouvrir(dossier, "carte.txt", chemin);
    int y, ok = 1;

    if (f == NULL) {
        return 0;
    }
    ok = lecture_dimensions(e, f, chemin);
    for (y = 0; ok && y < e->hauteur; y++) {
        ok = lecture_rangee(e, f, chemin, y);
    }
    /* Après la dernière rangée, seules des lignes vides sont tolérées. */
    while (ok && lire_ligne(f, ligne, TAILLE_LIGNE) != 0) {
        if (!ligne_est_vide(ligne)) {
            fprintf(stderr, "%s:%d: dimensions fausses : plus de %d rangees\n",
                    chemin, y + 2, e->hauteur);
            ok = 0;
        }
        y++;
    }
    fclose(f);
    if (ok) {
        ok = carte_verifier(e, chemin);
    }
    if (ok) {
        station_creer_toutes(e);
    }
    return ok;
}

/* ------------------------------------------------------------------ */
/*                            produits.csv                             */
/* ------------------------------------------------------------------ */

/*
 * Renvoie le produit de référence "reference", ou NULL s'il n'existe pas.
 * (Recherche par référence dans la liste simple du catalogue.)
 */
Produit *lecture_chercher_produit(const Entrepot *e, const char *reference)
{
    Noeud *n;

    for (n = e->produits.tete; n != NULL; n = n->suivant) {
        Produit *p = n->donnee;
        if (strcmp(p->reference, reference) == 0) {
            return p;
        }
    }
    return NULL;
}

/*
 * Convertit un texte en catégorie de produit. Renvoie 1 si valide.
 */
static int lire_categorie(const char *texte, CATEGORIE_PRODUIT *categorie)
{
    if (strcmp(texte, "STANDARD") == 0) {
        *categorie = PRODUIT_STANDARD;
    } else if (strcmp(texte, "FRAGILE") == 0) {
        *categorie = PRODUIT_FRAGILE;
    } else if (strcmp(texte, "VOLUMINEUX") == 0) {
        *categorie = PRODUIT_VOLUMINEUX;
    } else {
        return 0;
    }
    return 1;
}

/*
 * Analyse une ligne de produits.csv déjà découpée en 7 champs et ajoute
 * le produit au catalogue.
 * Renvoie 1 si la ligne est correcte, 0 sinon (message écrit).
 */
static int lecture_un_produit(Entrepot *e, char *champs[], const char *chemin, int num)
{
    Produit *p = malloc(sizeof(Produit));
    if (p == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (produit)\n");
        exit(EXIT_FAILURE);
    }
    copier_texte(p->reference, champs[0], TAILLE_ID);
    copier_texte(p->nom, champs[1], TAILLE_NOM);
    p->stock_reserve = 0;

    if (champs[0][0] == '\0' || lecture_chercher_produit(e, p->reference) != NULL) {
        fprintf(stderr, "%s:%d: reference vide ou en double '%s'\n", chemin, num, champs[0]);
    } else if (!lire_reel(champs[2], &p->poids) || p->poids <= 0) {
        fprintf(stderr, "%s:%d: poids invalide '%s'\n", chemin, num, champs[2]);
    } else if (!lire_categorie(champs[3], &p->categorie)) {
        fprintf(stderr, "%s:%d: categorie inconnue '%s'\n", chemin, num, champs[3]);
    } else if (!lire_entier(champs[4], &p->etagere.x) || !lire_entier(champs[5], &p->etagere.y)) {
        fprintf(stderr, "%s:%d: position invalide\n", chemin, num);
    } else if (!carte_dans_limites(e, p->etagere.x, p->etagere.y)) {
        fprintf(stderr, "%s:%d: position (%d,%d) hors carte\n", chemin, num, p->etagere.x, p->etagere.y);
    } else if (e->carte[p->etagere.y][p->etagere.x] != ETAGERE) {
        fprintf(stderr, "%s:%d: produit hors etagere : la case (%d,%d) n'est pas une etagere 'S'\n",
                chemin, num, p->etagere.x, p->etagere.y);
    } else if (!lire_entier(champs[6], &p->stock) || p->stock < 0) {
        fprintf(stderr, "%s:%d: stock invalide '%s'\n", chemin, num, champs[6]);
    } else {
        carte_case_prelevement(e, p->etagere, &p->prelevement);
        liste_ajouter_fin(&e->produits, p);
        return 1;
    }
    free(p);
    return 0;
}

/* ------------------------------------------------------------------ */
/*                             robots.csv                              */
/* ------------------------------------------------------------------ */

/*
 * Renvoie le robot d'identifiant "id", ou NULL.
 */
static Robot *chercher_robot(const Entrepot *e, const char *id)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (strcmp(r->id, id) == 0) {
            return r;
        }
    }
    return NULL;
}

/*
 * Renvoie 1 si un robot déjà lu se trouve en (x, y).
 */
static int robot_deja_en(const Entrepot *e, int x, int y)
{
    Noeud *n;

    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        if (r->position.x == x && r->position.y == y) {
            return 1;
        }
    }
    return 0;
}

/*
 * Convertit un texte en type de robot. Renvoie 1 si valide.
 */
static int lire_type_robot(const char *texte, TYPE_ROBOT *type)
{
    if (strcmp(texte, "LEGER") == 0) {
        *type = ROBOT_LEGER;
    } else if (strcmp(texte, "STANDARD") == 0) {
        *type = ROBOT_STANDARD;
    } else if (strcmp(texte, "LOURD") == 0) {
        *type = ROBOT_LOURD;
    } else {
        return 0;
    }
    return 1;
}

/*
 * Alloue un robot et initialise tous ses champs (sauf id, type,
 * position et batterie, remplis par l'appelant).
 */
static Robot *robot_creer(void)
{
    Robot *r = malloc(sizeof(Robot));
    if (r == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (robot)\n");
        exit(EXIT_FAILURE);
    }
    r->etat = LIBRE;
    r->charge = 0.0;
    pile_initialiser(&r->bac);
    liste_triee_initialiser(&r->arrets);
    liste_initialiser(&r->trajet);
    r->distance_totale = 0;
    r->commande = NULL;
    r->objectif = OBJECTIF_CIRCULER;
    r->station_visee = NULL;
    r->dernier_tick_mouvement = -2;
    r->doit_decider = 0;
    r->veut_bouger = 0;
    r->cible.x = 0;
    r->cible.y = 0;
    return r;
}

/*
 * Analyse une ligne de robots.csv (5 champs) et ajoute le robot.
 * Renvoie 1 si la ligne est correcte, 0 sinon.
 */
static int lecture_un_robot(Entrepot *e, char *champs[], const char *chemin, int num)
{
    Robot *r = robot_creer();
    double batterie;

    copier_texte(r->id, champs[0], TAILLE_ID);
    if (champs[0][0] == '\0' || chercher_robot(e, r->id) != NULL) {
        fprintf(stderr, "%s:%d: identifiant vide ou en double '%s'\n", chemin, num, champs[0]);
    } else if (!lire_type_robot(champs[1], &r->type)) {
        fprintf(stderr, "%s:%d: type de robot inconnu '%s'\n", chemin, num, champs[1]);
    } else if (!lire_entier(champs[2], &r->position.x) || !lire_entier(champs[3], &r->position.y)) {
        fprintf(stderr, "%s:%d: position invalide\n", chemin, num);
    } else if (!carte_dans_limites(e, r->position.x, r->position.y)) {
        fprintf(stderr, "%s:%d: position (%d,%d) hors carte\n", chemin, num, r->position.x, r->position.y);
    } else if (!carte_est_circulation(e, r->position.x, r->position.y)) {
        fprintf(stderr, "%s:%d: robot sur une case interdite ('%c') en (%d,%d)\n", chemin, num,
                carte_caractere(e->carte[r->position.y][r->position.x]), r->position.x, r->position.y);
    } else if (robot_deja_en(e, r->position.x, r->position.y)) {
        fprintf(stderr, "%s:%d: deux robots sur la case (%d,%d)\n", chemin, num, r->position.x, r->position.y);
    } else if (!lire_reel(champs[4], &batterie) || batterie < 0 || batterie > 100) {
        fprintf(stderr, "%s:%d: batterie invalide '%s' (0 a 100)\n", chemin, num, champs[4]);
    } else {
        r->batterie = (int)(batterie * 10 + 0.5);    /* en dixièmes de % */
        liste_ajouter_fin(&e->robots, r);
        e->nb_robots++;
        return 1;
    }
    free(r);
    return 0;
}

/* ------------------------------------------------------------------ */
/*                            commandes.csv                            */
/* ------------------------------------------------------------------ */

/*
 * Libère une commande et ses lignes.
 */
static void commande_liberer(Commande *c)
{
    liste_vider(&c->lignes, 1);
    free(c);
}

/*
 * Renvoie 1 si une commande d'identifiant "id" a déjà été lue.
 */
static int commande_existe(const Entrepot *e, const char *id)
{
    Noeud *n;

    for (n = e->commandes.tete; n != NULL; n = n->suivant) {
        Commande *c = n->donnee;
        if (strcmp(c->id, id) == 0) {
            return 1;
        }
    }
    return 0;
}

/*
 * Analyse le champ "lignes" (ex. "P0001x4|P0002x1") et remplit la liste
 * des lignes de la commande. Le texte est modifié.
 * Renvoie 1 si tout est correct, 0 sinon (message écrit).
 */
static int lecture_lignes(Entrepot *e, Commande *c, char *texte, const char *chemin, int num)
{
    char *morceau = texte;
    char *barre, *croix;
    int quantite;
    Produit *p;
    LigneCommande *l;

    while (morceau != NULL) {
        barre = strchr(morceau, '|');
        if (barre != NULL) {
            *barre = '\0';
        }
        croix = strrchr(morceau, 'x');
        if (croix == NULL || croix == morceau) {
            fprintf(stderr, "%s:%d: ligne de commande mal formee '%s' (REFERENCExQUANTITE)\n", chemin, num, morceau);
            return 0;
        }
        *croix = '\0';
        if (!lire_entier(croix + 1, &quantite) || quantite <= 0) {
            fprintf(stderr, "%s:%d: quantite invalide '%s' pour %s\n", chemin, num, croix + 1, morceau);
            return 0;
        }
        p = lecture_chercher_produit(e, morceau);
        if (p == NULL) {
            fprintf(stderr, "%s:%d: reference inconnue '%s'\n", chemin, num, morceau);
            return 0;
        }
        l = malloc(sizeof(LigneCommande));
        if (l == NULL) {
            fprintf(stderr, "Erreur : memoire insuffisante (ligne)\n");
            exit(EXIT_FAILURE);
        }
        l->produit = p;
        l->quantite = quantite;
        l->quantite_deposee = 0;
        l->quantite_planifiee = 0;
        liste_ajouter_fin(&c->lignes, l);
        morceau = (barre == NULL) ? NULL : barre + 1;
    }
    return 1;
}

/*
 * Alloue une commande vide.
 */
static Commande *commande_creer(void)
{
    Commande *c = malloc(sizeof(Commande));
    if (c == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (commande)\n");
        exit(EXIT_FAILURE);
    }
    liste_initialiser(&c->lignes);
    c->station = NULL;
    c->etat = COMMANDE_A_VENIR;
    c->tick_fin = -1;
    c->robot = NULL;
    return c;
}

/*
 * Analyse une ligne de commandes.csv (5 champs) et ajoute la commande
 * à la liste de toutes les commandes et à la liste triée "à venir".
 * Renvoie 1 si la ligne est correcte, 0 sinon.
 */
static int lecture_une_commande(Entrepot *e, char *champs[], const char *chemin, int num)
{
    Commande *c = commande_creer();

    copier_texte(c->id, champs[0], TAILLE_ID);
    if (champs[0][0] == '\0' || commande_existe(e, c->id)) {
        fprintf(stderr, "%s:%d: identifiant vide ou en double '%s'\n", chemin, num, champs[0]);
    } else if (!lire_entier(champs[1], &c->tick_arrivee) || c->tick_arrivee < 0) {
        fprintf(stderr, "%s:%d: tick d'arrivee invalide '%s'\n", chemin, num, champs[1]);
    } else if (strcmp(champs[2], "STANDARD") != 0 && strcmp(champs[2], "EXPRESS") != 0) {
        fprintf(stderr, "%s:%d: priorite inconnue '%s'\n", chemin, num, champs[2]);
    } else if (!lire_entier(champs[3], &c->echeance) || c->echeance < 0) {
        fprintf(stderr, "%s:%d: echeance invalide '%s'\n", chemin, num, champs[3]);
    } else if (champs[4][0] == '\0') {
        fprintf(stderr, "%s:%d: commande sans ligne\n", chemin, num);
    } else if (lecture_lignes(e, c, champs[4], chemin, num)) {
        c->priorite = (strcmp(champs[2], "EXPRESS") == 0) ? PRIORITE_EXPRESS : PRIORITE_STANDARD;
        liste_ajouter_fin(&e->commandes, c);
        liste_triee_inserer(&e->commandes_a_venir, c->tick_arrivee, c);
        return 1;
    }
    commande_liberer(c);
    return 0;
}

/* ------------------------------------------------------------------ */
/*                    Lecture générique d'un CSV                       */
/* ------------------------------------------------------------------ */

/*
 * Lit un fichier CSV ligne par ligne (en sautant l'en-tête et les lignes
 * vides) et appelle la fonction de lecture adaptée à chaque ligne.
 * type : 0 = produits (7 champs), 1 = robots (5 champs), 2 = commandes (5 champs).
 * Renvoie 1 si tout le fichier est correct, 0 sinon.
 */
static int lecture_csv(Entrepot *e, const char *dossier, const char *nom, int type)
{
    char chemin[TAILLE_CHEMIN];
    char ligne[TAILLE_LIGNE];
    char *champs[MAX_CHAMPS];
    int nb_attendus = (type == 0) ? 7 : 5;
    int num = 1, ok = 1, nb, resultat;
    FILE *f = ouvrir(dossier, nom, chemin);

    if (f == NULL) {
        return 0;
    }
    if (lire_ligne(f, ligne, TAILLE_LIGNE) != 1) {          /* en-tête */
        fprintf(stderr, "%s:1: fichier vide (ligne d'en-tete manquante)\n", chemin);
        fclose(f);
        return 0;
    }
    while (ok && (resultat = lire_ligne(f, ligne, TAILLE_LIGNE)) != 0) {
        num++;
        if (resultat == -1) {
            fprintf(stderr, "%s:%d: ligne trop longue\n", chemin, num);
            ok = 0;
        } else if (!ligne_est_vide(ligne)) {
            nb = decouper(ligne, ';', champs, MAX_CHAMPS);
            if (nb != nb_attendus) {
                fprintf(stderr, "%s:%d: ligne mal formee : %d champs attendus, %d trouves\n",
                        chemin, num, nb_attendus, nb);
                ok = 0;
            } else if (type == 0) {
                ok = lecture_un_produit(e, champs, chemin, num);
            } else if (type == 1) {
                ok = lecture_un_robot(e, champs, chemin, num);
            } else {
                ok = lecture_une_commande(e, champs, chemin, num);
            }
        }
    }
    fclose(f);
    return ok;
}

/* ------------------------------------------------------------------ */
/*                       Lecture du scénario                           */
/* ------------------------------------------------------------------ */

/*
 * Initialise l'entrepôt puis lit les quatre fichiers du dossier
 * (carte, produits, robots, commandes, dans cet ordre car chacun a besoin
 * des précédents).
 * Renvoie 1 si le scénario est valide, 0 sinon. Dans tous les cas,
 * simulation_liberer() doit être appelée ensuite pour tout libérer.
 */
int lecture_scenario(Entrepot *e, const char *dossier)
{
    entrepot_initialiser(e);
    if (!lecture_carte(e, dossier)) {
        return 0;
    }
    if (!lecture_csv(e, dossier, "produits.csv", 0)) {
        return 0;
    }
    if (!lecture_csv(e, dossier, "robots.csv", 1)) {
        return 0;
    }
    if (e->nb_robots == 0) {
        fprintf(stderr, "%s/robots.csv:2: aucun robot\n", dossier);
        return 0;
    }
    return lecture_csv(e, dossier, "commandes.csv", 2);
}
