#include <stdio.h>
#include <stdlib.h>
#include "verificateur.h"

static int est_fleche(TYPE_CASE t)
{
    return t == VERS_HAUT || t == VERS_BAS || t == VERS_GAUCHE || t == VERS_DROITE;
}

static int est_station(TYPE_CASE t)
{
    return t == STATION_PREPARATION || t == STATION_CHARGE;
}

static int sont_voisines(Position a, Position b)
{
    return abs(a.x - b.x) + abs(a.y - b.y) == 1;
}

static int est_case_acces(Position p, int hauteur)
{
    return (p.x == 1 && p.y >= 2) || p.y == hauteur - 2;
}

static int deplacement_autorise(TYPE_CASE **carte, int hauteur, Position a, Position b)
{
    TYPE_CASE ta = carte[a.y][a.x];
    TYPE_CASE tb = carte[b.y][b.x];
    Position suivante = a;
    if (est_station(ta)) {
        return est_fleche(tb) && est_case_acces(b, hauteur);
    }
    if (est_station(tb)) {
        return est_fleche(ta) && est_case_acces(a, hauteur);
    }
    if (!est_fleche(ta) || !est_fleche(tb)) {
        return 0;
    }
    if (ta == VERS_HAUT) suivante.y--;
    if (ta == VERS_BAS) suivante.y++;
    if (ta == VERS_GAUCHE) suivante.x--;
    if (ta == VERS_DROITE) suivante.x++;
    if (suivante.x == b.x && suivante.y == b.y) {
        return 1;
    }
    return a.y == 1 && b.y == 2 && b.x == a.x && tb == VERS_BAS;
}

static void signaler(FILE *journal, int tick, int robot, const char *cause)
{
    if (journal != NULL) {
        fprintf(journal, "tick %d : VERIFICATEUR robot n%d : %s\n", tick, robot + 1, cause);
    }
}

static int controler_un_robot(TYPE_CASE **carte, int largeur, int hauteur, const Position *avant,
                              const Position *apres, int nb, int i, FILE *journal, int tick)
{
    Position a = avant[i], b = apres[i];
    if (b.x < 0 || b.y < 0 || b.x >= largeur || b.y >= hauteur
        || carte[b.y][b.x] == MUR || carte[b.y][b.x] == ETAGERE) {
        signaler(journal, tick, i, "robot hors circulation (mur, etagere ou hors carte)");
        return 1;
    }
    if (a.x == b.x && a.y == b.y) {
        return 0;
    }
    if (!sont_voisines(a, b)) {
        signaler(journal, tick, i, "deplacement de plus d'une case");
        return 1;
    }
    if (!deplacement_autorise(carte, hauteur, a, b)) {
        signaler(journal, tick, i, "deplacement interdit par les fleches");
        return 1;
    }
    for (int j = 0; j < nb; j++) {
        if (j != i && avant[j].x == b.x && avant[j].y == b.y) {
            signaler(journal, tick, i, "entree dans une case occupee au debut du tick");
            return 1;
        }
    }
    return 0;
}

int verificateur_controler(TYPE_CASE **carte, int largeur, int hauteur,
                           const Position *avant, const Position *apres,
                           int nb_robots, FILE *journal, int tick)
{
    int erreurs = 0;
    for (int i = 0; i < nb_robots; i++) {
        erreurs += controler_un_robot(carte, largeur, hauteur, avant, apres, nb_robots, i, journal, tick);
    }
    for (int i = 0; i < nb_robots; i++) {
        for (int j = i + 1; j < nb_robots; j++) {
            if (apres[i].x == apres[j].x && apres[i].y == apres[j].y) {
                signaler(journal, tick, i, "deux robots sur la meme case");
                erreurs++;
            }
        }
    }
    return erreurs;
}
