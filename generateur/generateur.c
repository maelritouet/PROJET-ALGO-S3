/*
 * Générateur de scénarios (programme séparé).
 * Il écrit dans DOS/SIER les quatre fichiers d'un scénario valide :
 * carte.txt, produits.csv, robots.csv et commandes.csv.
 *
 * Paramètres : modifier les #define ci-dessous puis recompiler (make).
 * Le dossier doit exister : "make scenario" le crée puis lance le générateur.
 */
#include <stdio.h>
#include <stdlib.h>

#define LARGEUR 41
#define HAUTEUR 15
#define NB_ROBOTS 15
#define NB_PRODUITS 120
#define NB_COMMANDES 500
#define NB_STATIONS_P 3
#define NB_STATIONS_C 3
#define GRAINE 2026
#define DOSSIER "scenarios/05_reference"

/* Écart moyen (en ticks) entre deux arrivées de commandes. */
#define ECART_COMMANDES 25

/*
 * Renvoie un entier au hasard entre min et max (inclus).
 */
static int hasard(int min, int max)
{
    return min + rand() % (max - min + 1);
}

/*
 * Ouvre DOSSIER/nom en écriture. Arrête le programme en cas d'échec.
 */
static FILE *ouvrir(const char *nom)
{
    char chemin[256];
    FILE *f;

    snprintf(chemin, sizeof(chemin), "%s/%s", DOSSIER, nom);
    f = fopen(chemin, "w");
    if (f == NULL) {
        fprintf(stderr, "Impossible d'ecrire %s (le dossier existe-t-il ?)\n", chemin);
        exit(EXIT_FAILURE);
    }
    return f;
}

/* ------------------------------------------------------------------ */
/*                               Carte                                 */
/* ------------------------------------------------------------------ */

/*
 * Alloue la carte (tableau 2D de caractères) remplie de murs.
 */
static char **carte_creer(void)
{
    char **carte = malloc(HAUTEUR * sizeof(char *));
    int x, y;

    if (carte == NULL) {
        fprintf(stderr, "Memoire insuffisante\n");
        exit(EXIT_FAILURE);
    }
    for (y = 0; y < HAUTEUR; y++) {
        carte[y] = malloc(LARGEUR * sizeof(char));
        if (carte[y] == NULL) {
            fprintf(stderr, "Memoire insuffisante\n");
            exit(EXIT_FAILURE);
        }
        for (x = 0; x < LARGEUR; x++) {
            carte[y][x] = '#';
        }
    }
    return carte;
}

/*
 * Dessine les couloirs, la colonne de retour, la dernière allée, puis
 * l'intérieur : une colonne sur trois est une allée "v", les autres sont
 * des étagères.
 */
static void carte_dessiner_circulation(char **carte)
{
    int x, y;

    for (x = 1; x <= LARGEUR - 2; x++) {
        carte[1][x] = '>';
        carte[HAUTEUR - 2][x] = '<';
    }
    carte[1][LARGEUR - 2] = 'v';
    carte[HAUTEUR - 2][1] = '^';
    for (y = 2; y <= HAUTEUR - 3; y++) {
        carte[y][1] = '^';
        carte[y][LARGEUR - 2] = 'v';
        for (x = 2; x <= LARGEUR - 3; x++) {
            carte[y][x] = (x % 3 == 0) ? 'v' : 'S';
        }
    }
}

/*
 * Transforme en mur toute étagère qui ne touche pas exactement une
 * case "v" (règle imposée par le sujet).
 */
static void carte_corriger_etageres(char **carte)
{
    int x, y, nb;

    for (y = 2; y <= HAUTEUR - 3; y++) {
        for (x = 2; x <= LARGEUR - 3; x++) {
            if (carte[y][x] != 'S') {
                continue;
            }
            nb = (carte[y][x - 1] == 'v') + (carte[y][x + 1] == 'v');
            if (nb != 1) {
                carte[y][x] = '#';
            }
        }
    }
}

/*
 * Place les stations P sur le bord du bas (elles touchent le couloir bas)
 * et les stations C sur le bord gauche (elles touchent la colonne de retour),
 * réparties régulièrement.
 */
static void carte_placer_stations(char **carte)
{
    int i;

    for (i = 0; i < NB_STATIONS_P; i++) {
        int x = 2 + i * (LARGEUR - 5) / (NB_STATIONS_P > 1 ? NB_STATIONS_P - 1 : 1);
        carte[HAUTEUR - 1][x] = 'P';
    }
    for (i = 0; i < NB_STATIONS_C; i++) {
        int y = 2 + i * (HAUTEUR - 4) / (NB_STATIONS_C > 1 ? NB_STATIONS_C - 1 : 1);
        carte[y][0] = 'C';
    }
}

/*
 * Écrit carte.txt.
 */
static void carte_ecrire(char **carte)
{
    FILE *f = ouvrir("carte.txt");
    int x, y;

    fprintf(f, "%d %d\n", LARGEUR, HAUTEUR);
    for (y = 0; y < HAUTEUR; y++) {
        for (x = 0; x < LARGEUR; x++) {
            fputc(carte[y][x], f);
        }
        fputc('\n', f);
    }
    fclose(f);
}

/* ------------------------------------------------------------------ */
/*                              Produits                               */
/* ------------------------------------------------------------------ */

/*
 * Choisit une étagère au hasard et renvoie sa position dans *x, *y.
 */
static void choisir_etagere(char **carte, int *x, int *y)
{
    do {
        *x = hasard(2, LARGEUR - 3);
        *y = hasard(2, HAUTEUR - 3);
    } while (carte[*y][*x] != 'S');
}

/*
 * Écrit produits.csv : catégorie, poids et stock tirés au hasard.
 */
static void produits_ecrire(char **carte)
{
    const char *objets[8] = {"Boite de vis", "Vase", "Chaise", "Lampe", "Carton", "Tapis", "Souris", "Etagere"};
    const char *qualites[4] = {"eco", "luxe", "inox", "bois"};
    FILE *f = ouvrir("produits.csv");
    int i, x, y, tirage;
    double poids;
    const char *categorie;

    fprintf(f, "reference;nom;poids_kg;categorie;x;y;stock\n");
    for (i = 1; i <= NB_PRODUITS; i++) {
        tirage = hasard(1, 100);
        if (tirage <= 60) {
            categorie = "STANDARD";
            poids = hasard(1, 150) / 10.0;        /* 0.1 à 15 kg */
        } else if (tirage <= 80) {
            categorie = "FRAGILE";
            poids = hasard(2, 80) / 10.0;         /* 0.2 à 8 kg */
        } else {
            categorie = "VOLUMINEUX";
            poids = hasard(200, 1400) / 10.0;     /* 20 à 140 kg */
        }
        choisir_etagere(carte, &x, &y);
        fprintf(f, "P%04d;%s %s;%.1f;%s;%d;%d;%d\n", i, objets[hasard(0, 7)], qualites[hasard(0, 3)],
                poids, categorie, x, y, hasard(20, 120));
    }
    fclose(f);
}

/* ------------------------------------------------------------------ */
/*                               Robots                                */
/* ------------------------------------------------------------------ */

/*
 * Écrit robots.csv : chaque robot sur une case de circulation libre.
 * La case est marquée 'R' dans la carte pendant le tirage, puis la flèche
 * est remise (la carte est déjà écrite).
 */
static void robots_ecrire(char **carte)
{
    const char *types[3] = {"LEGER", "STANDARD", "LOURD"};
    FILE *f = ouvrir("robots.csv");
    int i, x, y, type;
    char c;

    fprintf(f, "id;type;x;y;batterie\n");
    for (i = 1; i <= NB_ROBOTS; i++) {
        do {
            x = hasard(1, LARGEUR - 2);
            y = hasard(1, HAUTEUR - 2);
            c = carte[y][x];
        } while (c != '>' && c != '<' && c != '^' && c != 'v');
        carte[y][x] = 'R';                         /* case prise */
        type = (i <= 3) ? 2 : hasard(0, 2);        /* au moins 3 robots lourds */
        fprintf(f, "R%02d;%s;%d;%d;%d\n", i, types[type], x, y, hasard(60, 100));
    }
    fclose(f);
}

/* ------------------------------------------------------------------ */
/*                              Commandes                              */
/* ------------------------------------------------------------------ */

/*
 * Écrit commandes.csv : ticks d'arrivée croissants, 1 à 4 lignes de
 * produits différents, 20 % d'express.
 */
static void commandes_ecrire(void)
{
    FILE *f = ouvrir("commandes.csv");
    int i, j, k, tick = 0, nb_lignes, deja;
    int refs[4];

    fprintf(f, "id;tick_arrivee;priorite;echeance;lignes\n");
    for (i = 1; i <= NB_COMMANDES; i++) {
        tick += hasard(0, 2 * ECART_COMMANDES);
        nb_lignes = hasard(1, 4);
        fprintf(f, "C%04d;%d;%s;%d;", i, tick, hasard(1, 100) <= 20 ? "EXPRESS" : "STANDARD",
                tick + hasard(200, 600));
        for (j = 0; j < nb_lignes; j++) {
            do {                                   /* produit pas encore dans la commande */
                refs[j] = hasard(1, NB_PRODUITS);
                deja = 0;
                for (k = 0; k < j; k++) {
                    if (refs[k] == refs[j]) {
                        deja = 1;
                    }
                }
            } while (deja);
            fprintf(f, "%sP%04dx%d", j > 0 ? "|" : "", refs[j], hasard(1, 5));
        }
        fprintf(f, "\n");
    }
    fclose(f);
}

int main(void)
{
    char **carte;
    int y;

    srand(GRAINE);
    carte = carte_creer();
    carte_dessiner_circulation(carte);
    carte_corriger_etageres(carte);
    carte_placer_stations(carte);
    carte_ecrire(carte);
    produits_ecrire(carte);
    robots_ecrire(carte);
    commandes_ecrire();

    for (y = 0; y < HAUTEUR; y++) {
        free(carte[y]);
    }
    free(carte);
    printf("Scenario genere dans %s\n", DOSSIER);
    return 0;
}
