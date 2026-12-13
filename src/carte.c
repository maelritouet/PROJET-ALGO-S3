#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "carte.h"

void carte_allouer(Entrepot *e, int largeur, int hauteur)
{
    e->largeur = largeur;
    e->hauteur = hauteur;
    e->carte = allouer(hauteur * sizeof(TYPE_CASE *));
    e->attentes = allouer(hauteur * sizeof(int *));
    for (int y = 0; y < hauteur; y++) {
        e->carte[y] = allouer(largeur * sizeof(TYPE_CASE));
        e->attentes[y] = allouer(largeur * sizeof(int));
        for (int x = 0; x < largeur; x++) {
            e->carte[y][x] = MUR;
            e->attentes[y][x] = 0;
        }
    }
}

void carte_liberer(Entrepot *e)
{
    if (e->carte == NULL) {
        return;
    }
    for (int y = 0; y < e->hauteur; y++) {
        free(e->carte[y]);
        free(e->attentes[y]);
    }
    free(e->carte);
    free(e->attentes);
    e->carte = NULL;
    e->attentes = NULL;
}

static const char SYMBOLES[] = "#S^v<>PC";

int carte_type_depuis_caractere(char c, TYPE_CASE *type)
{
    const char *trouve = strchr(SYMBOLES, c);
    if (c == '\0' || trouve == NULL) {
        return 0;
    }
    *type = (TYPE_CASE)(trouve - SYMBOLES);
    return 1;
}

char carte_caractere(TYPE_CASE type)
{
    return SYMBOLES[type];
}

int carte_dans_limites(const Entrepot *e, int x, int y)
{
    return x >= 0 && y >= 0 && x < e->largeur && y < e->hauteur;
}

int carte_est_circulation(const Entrepot *e, int x, int y)
{
    TYPE_CASE t;
    if (!carte_dans_limites(e, x, y)) {
        return 0;
    }
    t = e->carte[y][x];
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

int carte_est_station(const Entrepot *e, int x, int y)
{
    if (!carte_dans_limites(e, x, y)) {
        return 0;
    }
    return e->carte[y][x] == STATION_PREPARATION || e->carte[y][x] == STATION_CHARGE;
}

int carte_est_couloir(const Entrepot *e, int x, int y)
{
    if (!carte_est_circulation(e, x, y)) {
        return 0;
    }
    return y == 1 || y == e->hauteur - 2 || x == 1;
}

int carte_est_case_acces(const Entrepot *e, int x, int y)
{
    if (!carte_est_circulation(e, x, y)) {
        return 0;
    }
    return (x == 1 && y >= 2) || y == e->hauteur - 2;
}

int carte_meme_position(Position a, Position b)
{
    return a.x == b.x && a.y == b.y;
}

Position carte_case_suivante(const Entrepot *e, Position p)
{
    Position s = p;
    switch (e->carte[p.y][p.x]) {
    case VERS_HAUT: s.y--; break;
    case VERS_BAS: s.y++; break;
    case VERS_GAUCHE: s.x--; break;
    case VERS_DROITE: s.x++; break;
    default: break;
    }
    return s;
}

int carte_case_prelevement(const Entrepot *e, Position etagere, Position *prelevement)
{
    int nb = 0;
    for (int dx = -1; dx <= 1; dx += 2) {
        int x = etagere.x + dx;
        if (carte_dans_limites(e, x, etagere.y) && e->carte[etagere.y][x] == VERS_BAS) {
            prelevement->x = x;
            prelevement->y = etagere.y;
            nb++;
        }
    }
    return nb;
}

int carte_case_acces(const Entrepot *e, Position station, Position *acces)
{
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, -1, 1};
    for (int i = 0; i < 4; i++) {
        int x = station.x + dx[i];
        int y = station.y + dy[i];
        if (carte_est_case_acces(e, x, y)) {
            acces->x = x;
            acces->y = y;
            return 1;
        }
    }
    return 0;
}

static int carte_type_impose(const Entrepot *e, int x, int y, TYPE_CASE *attendu)
{
    int L = e->largeur, H = e->hauteur;
    if (x <= 0 || y <= 0 || x >= L - 1 || y >= H - 1) {
        return 0;
    }
    if (y == 1) {
        *attendu = (x == L - 2) ? VERS_BAS : VERS_DROITE;
        return 1;
    }
    if (y == H - 2) {
        *attendu = (x == 1) ? VERS_HAUT : VERS_GAUCHE;
        return 1;
    }
    if (x == 1) {
        *attendu = VERS_HAUT;
        return 1;
    }
    if (x == L - 2) {
        *attendu = VERS_BAS;
        return 1;
    }
    return 0;
}

static int carte_verifier_fixes(const Entrepot *e, const char *fichier)
{
    TYPE_CASE attendu, t;
    for (int y = 0; y < e->hauteur; y++) {
        for (int x = 0; x < e->largeur; x++) {
            t = e->carte[y][x];
            int bord = (x == 0 || y == 0 || x == e->largeur - 1 || y == e->hauteur - 1);
            if (bord && t != MUR && t != STATION_PREPARATION && t != STATION_CHARGE) {
                fprintf(stderr, "%s:%d: le bord de la carte en (%d,%d) doit etre un mur ou une station\n",
                        fichier, y + 2, x, y);
                return 0;
            }
            if (carte_type_impose(e, x, y, &attendu) && t != attendu) {
                fprintf(stderr, "%s:%d: fleche incoherente en (%d,%d) : '%c' attendu, '%c' trouve\n",
                        fichier, y + 2, x, y, carte_caractere(attendu), carte_caractere(t));
                return 0;
            }
        }
    }
    return 1;
}

static int carte_verifier_colonnes(const Entrepot *e, const char *fichier)
{
    for (int x = 2; x <= e->largeur - 3; x++) {
        int est_allee = (e->carte[2][x] == VERS_BAS);
        for (int y = 2; y <= e->hauteur - 3; y++) {
            TYPE_CASE t = e->carte[y][x];
            if (est_allee && t != VERS_BAS) {
                fprintf(stderr, "%s:%d: fleche incoherente en (%d,%d) : l'allee x=%d doit etre entierement 'v'\n",
                        fichier, y + 2, x, y, x);
                return 0;
            }
            if (!est_allee && t != ETAGERE && t != MUR) {
                fprintf(stderr, "%s:%d: case '%c' incoherente en (%d,%d) : la colonne x=%d ne contient que S et #\n",
                        fichier, y + 2, carte_caractere(t), x, y, x);
                return 0;
            }
        }
    }
    return 1;
}

static int carte_verifier_etageres_stations(const Entrepot *e, const char *fichier)
{
    int x, y, nb_p = 0, nb_c = 0;
    Position p, voisine;
    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            p.x = x;
            p.y = y;
            if (e->carte[y][x] == ETAGERE && carte_case_prelevement(e, p, &voisine) != 1) {
                fprintf(stderr, "%s:%d: l'etagere (%d,%d) doit toucher exactement une case 'v'\n",
                        fichier, y + 2, x, y);
                return 0;
            }
            if (carte_est_station(e, x, y)) {
                if (!carte_case_acces(e, p, &voisine)) {
                    fprintf(stderr, "%s:%d: la station (%d,%d) ne touche ni la colonne de retour ni le couloir bas\n",
                            fichier, y + 2, x, y);
                    return 0;
                }
                if (e->carte[y][x] == STATION_PREPARATION) {
                    nb_p++;
                } else {
                    nb_c++;
                }
            }
        }
    }
    if (nb_p == 0 || nb_c == 0) {
        fprintf(stderr, "%s:1: il faut au moins une station P et une station C\n", fichier);
        return 0;
    }
    return 1;
}

int carte_verifier(const Entrepot *e, const char *fichier)
{
    return carte_verifier_fixes(e, fichier)
        && carte_verifier_colonnes(e, fichier)
        && carte_verifier_etageres_stations(e, fichier);
}
