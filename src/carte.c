#include <stdio.h>
#include <stdlib.h>
#include "carte.h"

/*
 * Rappel de l'organisation imposée (L = largeur, H = hauteur) :
 *   - le tour (x = 0, x = L-1, y = 0, y = H-1) : murs et stations ;
 *   - ligne y = 1 : couloir haut ">" sauf la dernière case "v" ;
 *   - ligne y = H-2 : couloir bas "<" sauf la première case "^" ;
 *   - colonne x = 1 : colonne de retour "^" sauf la case du haut ">" ;
 *   - colonne x = L-2 : allée descendante "v" ;
 *   - à l'intérieur : colonnes entièrement "v" (allées) ou faites de S et #.
 * Dans le fichier, la rangée y est écrite à la ligne y + 2
 * (la ligne 1 contient les dimensions).
 */

/*
 * Alloue la carte (tableau de "hauteur" lignes de "largeur" cases),
 * toutes les cases valent MUR au départ.
 */
void carte_allouer(Entrepot *e, int largeur, int hauteur)
{
    int x, y;

    e->largeur = largeur;
    e->hauteur = hauteur;
    e->carte = malloc(hauteur * sizeof(TYPE_CASE *));
    if (e->carte == NULL) {
        fprintf(stderr, "Erreur : memoire insuffisante (carte)\n");
        exit(EXIT_FAILURE);
    }
    for (y = 0; y < hauteur; y++) {
        e->carte[y] = malloc(largeur * sizeof(TYPE_CASE));
        if (e->carte[y] == NULL) {
            fprintf(stderr, "Erreur : memoire insuffisante (carte)\n");
            exit(EXIT_FAILURE);
        }
        for (x = 0; x < largeur; x++) {
            e->carte[y][x] = MUR;
        }
    }
}

/*
 * Libère la carte (sans effet si elle n'a pas été allouée).
 */
void carte_liberer(Entrepot *e)
{
    int y;

    if (e->carte == NULL) {
        return;
    }
    for (y = 0; y < e->hauteur; y++) {
        free(e->carte[y]);
    }
    free(e->carte);
    e->carte = NULL;
}

/*
 * Convertit un caractère du fichier carte.txt en TYPE_CASE.
 * Renvoie 1 si le caractère est valide, 0 sinon.
 */
int carte_type_depuis_caractere(char c, TYPE_CASE *type)
{
    switch (c) {
    case '#': *type = MUR; return 1;
    case 'S': *type = ETAGERE; return 1;
    case '^': *type = VERS_HAUT; return 1;
    case 'v': *type = VERS_BAS; return 1;
    case '<': *type = VERS_GAUCHE; return 1;
    case '>': *type = VERS_DROITE; return 1;
    case 'P': *type = STATION_PREPARATION; return 1;
    case 'C': *type = STATION_CHARGE; return 1;
    default: return 0;
    }
}

/*
 * Renvoie le caractère qui représente un type de case (inverse de la
 * fonction précédente).
 */
char carte_caractere(TYPE_CASE type)
{
    switch (type) {
    case MUR: return '#';
    case ETAGERE: return 'S';
    case VERS_HAUT: return '^';
    case VERS_BAS: return 'v';
    case VERS_GAUCHE: return '<';
    case VERS_DROITE: return '>';
    case STATION_PREPARATION: return 'P';
    case STATION_CHARGE: return 'C';
    }
    return '?';
}

/*
 * Renvoie 1 si (x, y) est dans la carte, 0 sinon.
 */
int carte_dans_limites(const Entrepot *e, int x, int y)
{
    return x >= 0 && y >= 0 && x < e->largeur && y < e->hauteur;
}

/*
 * Renvoie 1 si (x, y) est une case de circulation (une flèche), 0 sinon.
 */
int carte_est_circulation(const Entrepot *e, int x, int y)
{
    TYPE_CASE t;

    if (!carte_dans_limites(e, x, y)) {
        return 0;
    }
    t = e->carte[y][x];
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

/*
 * Renvoie 1 si (x, y) est une station (P ou C), 0 sinon.
 */
int carte_est_station(const Entrepot *e, int x, int y)
{
    if (!carte_dans_limites(e, x, y)) {
        return 0;
    }
    return e->carte[y][x] == STATION_PREPARATION || e->carte[y][x] == STATION_CHARGE;
}

/*
 * Renvoie 1 si (x, y) est sur un couloir : couloir haut, couloir bas ou
 * colonne de retour. Sert aux priorités lors des conflits.
 */
int carte_est_couloir(const Entrepot *e, int x, int y)
{
    if (!carte_est_circulation(e, x, y)) {
        return 0;
    }
    return y == 1 || y == e->hauteur - 2 || x == 1;
}

/*
 * Renvoie 1 si (x, y) peut servir de case d'accès à une station :
 * case de la colonne de retour (x = 1, sous le couloir haut) ou du
 * couloir bas.
 */
int carte_est_case_acces(const Entrepot *e, int x, int y)
{
    if (!carte_est_circulation(e, x, y)) {
        return 0;
    }
    return (x == 1 && y >= 2) || y == e->hauteur - 2;
}

/*
 * Renvoie 1 si les deux positions sont identiques.
 */
int carte_meme_position(Position a, Position b)
{
    return a.x == b.x && a.y == b.y;
}

/*
 * Renvoie la case vers laquelle pointe la flèche de la case p.
 * p doit être une case de circulation.
 */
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

/*
 * Cherche la case de prélèvement d'une étagère : la case "v" à sa gauche
 * ou à sa droite.
 * Renvoie le nombre de cases "v" voisines trouvées (1 pour une carte
 * valide) ; *prelevement reçoit la dernière trouvée.
 */
int carte_case_prelevement(const Entrepot *e, Position etagere, Position *prelevement)
{
    int nb = 0;
    int dx;

    for (dx = -1; dx <= 1; dx += 2) {
        int x = etagere.x + dx;
        if (carte_dans_limites(e, x, etagere.y) && e->carte[etagere.y][x] == VERS_BAS) {
            prelevement->x = x;
            prelevement->y = etagere.y;
            nb++;
        }
    }
    return nb;
}

/*
 * Cherche la case d'accès d'une station : une case voisine située sur la
 * colonne de retour ou le couloir bas.
 * Renvoie 1 si elle existe (*acces est rempli), 0 sinon.
 */
int carte_case_acces(const Entrepot *e, Position station, Position *acces)
{
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, -1, 1};
    int i;

    for (i = 0; i < 4; i++) {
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

/*
 * Indique le type imposé pour une case des couloirs ou des colonnes fixes.
 * Renvoie 1 et remplit *attendu si la case a un type imposé, 0 sinon
 * (bord de la carte ou intérieur libre).
 */
static int carte_type_impose(const Entrepot *e, int x, int y, TYPE_CASE *attendu)
{
    int L = e->largeur, H = e->hauteur;

    if (x <= 0 || y <= 0 || x >= L - 1 || y >= H - 1) {
        return 0;                                   /* bord */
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

/*
 * Vérifie le bord et les couloirs / colonnes fixes.
 * Renvoie 1 si tout est correct, 0 (avec un message) sinon.
 */
static int carte_verifier_fixes(const Entrepot *e, const char *fichier)
{
    int x, y;
    TYPE_CASE attendu, t;

    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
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

/*
 * Vérifie les colonnes intérieures (x de 2 à L-3) : soit une allée "v"
 * complète, soit uniquement des étagères et des murs.
 * Renvoie 1 si tout est correct, 0 (avec un message) sinon.
 */
static int carte_verifier_colonnes(const Entrepot *e, const char *fichier)
{
    int x, y;

    for (x = 2; x <= e->largeur - 3; x++) {
        int est_allee = (e->carte[2][x] == VERS_BAS);
        for (y = 2; y <= e->hauteur - 3; y++) {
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

/*
 * Vérifie les étagères (exactement une case "v" voisine) et les stations
 * (une case d'accès), et qu'il existe au moins une station P et une C.
 * Renvoie 1 si tout est correct, 0 (avec un message) sinon.
 */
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

/*
 * Vérifie que la carte respecte l'organisation imposée par le sujet.
 * fichier : nom du fichier, pour les messages d'erreur.
 * Renvoie 1 si la carte est valide, 0 sinon (un message est écrit sur stderr).
 */
int carte_verifier(const Entrepot *e, const char *fichier)
{
    return carte_verifier_fixes(e, fichier)
        && carte_verifier_colonnes(e, fichier)
        && carte_verifier_etageres_stations(e, fichier);
}
