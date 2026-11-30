#include <stdio.h>
#include "affichage.h"
#include "station.h"
#include "stats.h"
#include "commandes.h"

/* Séquences ANSI utilisées. */
#define ANSI_EFFACER "\033[H\033[2J"   /* curseur en haut à gauche + effacer */
#define ANSI_RESET "\033[0m"
#define ANSI_GRAS "\033[1m"
#define ANSI_GRIS "\033[90m"
#define ANSI_JAUNE "\033[33m"
#define ANSI_FOND_STATION_P "\033[45;97m"
#define ANSI_FOND_STATION_C "\033[44;97m"

/*
 * Renvoie la couleur (fond) d'un robot selon son état.
 */
static const char *couleur_robot(ETAT_ROBOT etat)
{
    switch (etat) {
    case LIBRE: return "\033[1;30;47m";        /* blanc */
    case EN_MISSION: return "\033[1;30;42m";   /* vert */
    case EN_ATTENTE: return "\033[1;30;43m";   /* jaune */
    case EN_CHARGE: return "\033[1;30;46m";    /* cyan */
    case EN_PANNE: return "\033[1;97;41m";     /* rouge */
    }
    return ANSI_RESET;
}

/*
 * Renvoie l'indice (dans la photo) du robot situé en (x, y), ou -1.
 */
static int robot_sur_case(const InstantHistorique *instant, int x, int y)
{
    int i;

    for (i = 0; i < instant->nb_robots; i++) {
        if (instant->positions[i].x == x && instant->positions[i].y == y) {
            return i;
        }
    }
    return -1;
}

/*
 * Affiche une case de la carte sur 2 caractères : un robot (son numéro),
 * une station (son nom), un mur, une étagère ou une flèche.
 */
static void afficher_case(const Entrepot *e, const InstantHistorique *instant, int x, int y)
{
    int i = robot_sur_case(instant, x, y);
    TYPE_CASE t = e->carte[y][x];
    Position p;
    Station *s;

    if (i >= 0) {
        printf("%s%02d%s", couleur_robot(instant->etats[i]), (i + 1) % 100, ANSI_RESET);
        return;
    }
    p.x = x;
    p.y = y;
    switch (t) {
    case MUR: printf(ANSI_GRIS "##" ANSI_RESET); break;
    case ETAGERE: printf(ANSI_JAUNE "[]" ANSI_RESET); break;
    case VERS_HAUT: printf(ANSI_GRIS "^ " ANSI_RESET); break;
    case VERS_BAS: printf(ANSI_GRIS "v " ANSI_RESET); break;
    case VERS_GAUCHE: printf(ANSI_GRIS "< " ANSI_RESET); break;
    case VERS_DROITE: printf(ANSI_GRIS "> " ANSI_RESET); break;
    case STATION_PREPARATION:
    case STATION_CHARGE:
        s = station_trouver(e, p);
        printf("%s%-2.2s" ANSI_RESET, t == STATION_PREPARATION ? ANSI_FOND_STATION_P : ANSI_FOND_STATION_C,
               s != NULL ? s->id : "??");
        break;
    }
}

/*
 * Affiche toute la grille.
 */
static void afficher_grille(const Entrepot *e, const InstantHistorique *instant)
{
    int x, y;

    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            afficher_case(e, instant, x, y);
        }
        printf("\n");
    }
}

/*
 * Affiche chaque station avec le robot présent et sa file d'attente.
 */
static void afficher_stations(const Entrepot *e)
{
    Noeud *n;
    NoeudFile *f;

    printf(ANSI_GRAS "Stations" ANSI_RESET "\n");
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        Station *s = n->donnee;
        printf("  %-3s dedans: %-4s file:", s->id, s->present != NULL ? s->present->id : "-");
        for (f = s->file.tete; f != NULL; f = f->suivant) {
            Robot *r = f->donnee;
            printf(" %s", r->id);
        }
        if (s->type == STATION_PREPARATION) {
            printf("   (%d commande(s) affectee(s))", s->nb_commandes);
        }
        printf("\n");
    }
}

/*
 * Affiche une ligne de résumé par robot.
 */
static void afficher_robots(const Entrepot *e)
{
    int i = 1;
    Noeud *n;

    printf(ANSI_GRAS "Robots" ANSI_RESET "\n");
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        Robot *r = n->donnee;
        printf("  %s%02d%s %-4s %-8s %-10s (%2d,%2d) bat %5.1f%% charge %5.1f kg  commande %s\n",
               couleur_robot(r->etat), i % 100, ANSI_RESET, r->id, stats_nom_type_robot(r->type),
               stats_nom_etat_robot(r->etat), r->position.x, r->position.y, r->batterie / 10.0,
               r->charge, r->commande != NULL ? r->commande->id : "-");
        i++;
    }
}

/*
 * Affiche l'écran complet.
 * instant : photo des robots à dessiner (la plus récente en temps normal) ;
 * en_historique : 1 si l'on revoit un tick passé (pas de détails en direct).
 */
void affichage_ecran(const Entrepot *e, const InstantHistorique *instant, int en_historique)
{
    Bilan b;

    stats_calculer(e, &b);
    printf(ANSI_EFFACER);
    if (en_historique) {
        printf(ANSI_GRAS "*** HISTORIQUE : tick %d (actuel : %d) ***" ANSI_RESET "\n", instant->tick, e->tick);
    } else {
        printf(ANSI_GRAS "Tick %d" ANSI_RESET "   terminees %d (retard %d)   refusees %d   "
               "en attente %d   erreurs %d   score %d\n", e->tick, b.terminees, b.en_retard, b.refusees,
               liste_triee_taille(&e->express_en_attente) + file_taille(&e->standard_en_attente),
               e->stats.erreurs, b.score);
    }
    afficher_grille(e, instant);
    printf("Legende robots : " "\033[1;30;47m" "libre" ANSI_RESET " " "\033[1;30;42m" "mission" ANSI_RESET
           " " "\033[1;30;43m" "file d'attente" ANSI_RESET " " "\033[1;30;46m" "charge" ANSI_RESET
           " " "\033[1;97;41m" "panne" ANSI_RESET "\n");
    if (!en_historique) {
        afficher_stations(e);
        afficher_robots(e);
        printf("Dernier evenement : %s\n", e->message);
    }
}

/*
 * Affiche le détail d'un robot (commande interactive "r").
 */
void affichage_robot(const Robot *r)
{
    NoeudPile *p;
    NoeudTrie *a;

    printf("Robot %s : type %s, etat %s, position (%d,%d)\n", r->id, stats_nom_type_robot(r->type),
           stats_nom_etat_robot(r->etat), r->position.x, r->position.y);
    printf("  batterie %.1f %%, charge %.1f kg, distance parcourue %d cases\n",
           r->batterie / 10.0, r->charge, r->distance_totale);
    printf("  commande %s, station visee %s, cases restantes du trajet : %d\n",
           r->commande != NULL ? r->commande->id : "-",
           r->station_visee != NULL ? r->station_visee->id : "-", liste_taille(&r->trajet));
    printf("  bac (du dessus vers le dessous) :");
    for (p = r->bac.sommet; p != NULL; p = p->dessous) {
        Produit *pr = p->donnee;
        printf(" %s", pr->reference);
    }
    printf("\n  arrets restants :");
    for (a = r->arrets.tete; a != NULL; a = a->suivant) {
        Arret *ar = a->donnee;
        printf(" %s x%d en (%d,%d)", ar->produit->reference, ar->quantite,
               ar->produit->prelevement.x, ar->produit->prelevement.y);
    }
    printf("\n");
}

/*
 * Affiche le détail d'une commande (commande interactive "o").
 */
void affichage_commande(const Commande *c)
{
    Noeud *n;

    printf("Commande %s : %s, arrivee tick %d, echeance %d, etat %s\n", c->id,
           c->priorite == PRIORITE_EXPRESS ? "EXPRESS" : "STANDARD", c->tick_arrivee, c->echeance,
           commandes_nom_etat(c->etat));
    printf("  station %s, robot %s, tick de fin %d\n", c->station != NULL ? c->station->id : "-",
           c->robot != NULL ? c->robot->id : "-", c->tick_fin);
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        LigneCommande *l = n->donnee;
        printf("  %s (%s) : demande %d, deposee %d\n", l->produit->reference, l->produit->nom,
               l->quantite, l->quantite_deposee);
    }
}
