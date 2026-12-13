#include <stdio.h>
#include "affichage.h"
#include "station.h"
#include "stats.h"
#include "commandes.h"

/*
 * AFFICHAGE
 *
 * On dessine l'entrepôt dans le terminal avec des "séquences ANSI" :
 * ce sont des textes spéciaux qui commencent par \033[ (le caractère Échap).
 * Le terminal ne les affiche pas, il les comprend comme des ordres :
 *   \033[H\033[2J : remettre le curseur en haut et effacer l'écran
 *   \033[0m       : revenir à la couleur normale
 *   \033[1;30;42m : gras (1), texte noir (30), fond vert (42)
 */

#define EFFACER_ECRAN "\033[H\033[2J"
#define NORMAL        "\033[0m"
#define GRAS          "\033[1m"
#define GRIS          "\033[90m"
#define JAUNE         "\033[33m"
#define FOND_VIOLET   "\033[45;97m"     /* stations de préparation P */
#define FOND_BLEU     "\033[44;97m"     /* stations de charge C */
#define BRIQUE        "\033[37;100m"    /* murs : texte gris clair sur fond gris */

/* Carte des bouchons (niveau 3) : du moins au plus embouteillé. */
#define BOUCHON_FAIBLE "\033[30;103m"    /* jaune clair */
#define BOUCHON_MOYEN  "\033[30;43m"     /* jaune foncé */
#define BOUCHON_FORT   "\033[97;41m"     /* rouge */

/* Une couleur de fond par état de robot. */
#define COULEUR_LIBRE      "\033[1;30;47m"    /* blanc */
#define COULEUR_MISSION    "\033[1;30;42m"    /* vert */
#define COULEUR_ATTENTE    "\033[1;30;43m"    /* jaune */
#define COULEUR_CHARGE     "\033[1;30;46m"    /* cyan */
#define COULEUR_PANNE      "\033[1;97;41m"    /* rouge */

/*
 * Renvoie la couleur à utiliser pour un robot dans cet état.
 */
static const char *couleur_robot(ETAT_ROBOT etat)
{
    switch (etat) {
    case LIBRE:      return COULEUR_LIBRE;
    case EN_MISSION: return COULEUR_MISSION;
    case EN_ATTENTE: return COULEUR_ATTENTE;
    case EN_CHARGE:  return COULEUR_CHARGE;
    case EN_PANNE:   return COULEUR_PANNE;
    }
    return NORMAL;
}

/*
 * Cherche s'il y a un robot sur la case (x, y) dans la photo.
 * Renvoie son indice dans la photo (0, 1, 2...) ou -1 s'il n'y en a pas.
 */
static int robot_sur_case(const InstantHistorique *photo, int x, int y)
{
    int i;

    for (i = 0; i < photo->nb_robots; i++) {
        if (photo->positions[i].x == x && photo->positions[i].y == y) {
            return i;
        }
    }
    return -1;
}

/*
 * Affiche une case de mur sous forme de brique (2 caractères).
 * Une brique fait 4 caractères de large, donc 2 cases.
 * Le "|" est le joint vertical entre deux briques, le "_" le joint horizontal.
 * D'une ligne à l'autre, on décale les joints (comme un vrai mur) :
 *   ligne paire   : ___|___|___|
 *   ligne impaire : _|___|___|__
 */
static void afficher_brique(int x, int y)
{
    printf("%s", BRIQUE);
    if ((x + y) % 2 == 0) {
        printf("__");
    } else {
        printf("_|");
    }
    printf("%s", NORMAL);
}

/*
 * Couleur d'une flèche. Normalement grise. Avec la carte des bouchons
 * (touche e), elle dépend du nombre d'attentes sur la case, comparé à la
 * case la plus embouteillée (max_attentes) : on découpe en 3 niveaux.
 */
static const char *couleur_fleche(const Entrepot *e, int x, int y, int max_attentes)
{
    int attentes = e->attentes[y][x];

    if (!e->afficher_bouchons || attentes == 0) {
        return GRIS;
    }
    if (attentes * 3 <= max_attentes) {
        return BOUCHON_FAIBLE;
    }
    if (attentes * 3 <= 2 * max_attentes) {
        return BOUCHON_MOYEN;
    }
    return BOUCHON_FORT;
}

/*
 * Affiche UNE case de la carte. Chaque case prend 2 caractères.
 *   - s'il y a un robot : son numéro (01, 02...) sur sa couleur d'état ;
 *   - sinon ce qu'il y a sur la carte : mur, étagère, flèche ou station.
 */
static void afficher_case(const Entrepot *e, const InstantHistorique *photo, int x, int y, int max_attentes)
{
    int i;
    Position p;
    Station *s;

    /* 1. Un robot est-il sur cette case ? */
    i = robot_sur_case(photo, x, y);
    if (i != -1) {
        /* Les robots sont numérotés à partir de 1 (indice 0 -> "01"). */
        printf("%s%02d%s", couleur_robot(photo->etats[i]), i + 1, NORMAL);
        return;
    }

    /* 2. Sinon, on regarde le type de la case. */
    switch (e->carte[y][x]) {
    case MUR:         afficher_brique(x, y);           break;
    case ETAGERE:     printf("%s[]%s", JAUNE, NORMAL); break;
    case VERS_HAUT:   printf("%s^ %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case VERS_BAS:    printf("%sv %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case VERS_GAUCHE: printf("%s< %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case VERS_DROITE: printf("%s> %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case STATION_PREPARATION:
    case STATION_CHARGE:
        /* On demande au module station quelle station est ici
           pour afficher son nom (P1, C2...). */
        p.x = x;
        p.y = y;
        s = station_trouver(e, p);
        if (e->carte[y][x] == STATION_PREPARATION) {
            printf("%s", FOND_VIOLET);
        } else {
            printf("%s", FOND_BLEU);
        }
        if (s != NULL) {
            printf("%-2.2s", s->id);   /* exactement 2 caractères */
        } else {
            printf("??");
        }
        printf("%s", NORMAL);
        break;
    }
}

/*
 * Affiche toute la carte : ligne par ligne (y), case par case (x).
 */
static void afficher_grille(const Entrepot *e, const InstantHistorique *photo)
{
    int x, y;
    int max_attentes = stats_case_plus_embouteillee(e, NULL);

    for (y = 0; y < e->hauteur; y++) {
        for (x = 0; x < e->largeur; x++) {
            afficher_case(e, photo, x, y, max_attentes);
        }
        printf("\n");
    }
}

/*
 * Affiche la légende des couleurs des robots.
 */
static void afficher_legende(void)
{
    printf("Legende robots : ");
    printf("%slibre%s ", COULEUR_LIBRE, NORMAL);
    printf("%smission%s ", COULEUR_MISSION, NORMAL);
    printf("%sfile d'attente%s ", COULEUR_ATTENTE, NORMAL);
    printf("%scharge%s ", COULEUR_CHARGE, NORMAL);
    printf("%spanne%s\n", COULEUR_PANNE, NORMAL);
}

/*
 * Affiche chaque station : le robot qui est dedans et sa file d'attente.
 */
static void afficher_stations(const Entrepot *e)
{
    Noeud *n;
    NoeudFile *f;
    Station *s;
    Robot *r;

    printf("%sStations%s\n", GRAS, NORMAL);
    for (n = e->stations.tete; n != NULL; n = n->suivant) {
        s = n->donnee;

        printf("  %-3s dedans: ", s->id);
        if (s->present != NULL) {
            printf("%-4s", s->present->id);
        } else {
            printf("-   ");
        }

        /* On parcourt la file d'attente de la station. */
        printf(" file:");
        for (f = s->file.tete; f != NULL; f = f->suivant) {
            r = f->donnee;
            printf(" %s", r->id);
        }

        if (s->type == STATION_PREPARATION) {
            printf("   (%d commande(s) affectee(s))", s->nb_commandes);
        }
        printf("\n");
    }
}

/*
 * Affiche une ligne par robot (état, position, batterie, charge, commande).
 */
static void afficher_robots(const Entrepot *e)
{
    Noeud *n;
    Robot *r;
    int numero = 1;

    printf("%sRobots%s\n", GRAS, NORMAL);
    for (n = e->robots.tete; n != NULL; n = n->suivant) {
        r = n->donnee;

        /* Même numéro et même couleur que sur la carte. */
        printf("  %s%02d%s ", couleur_robot(r->etat), numero, NORMAL);
        printf("%-4s %-8s %-10s ", r->id, stats_nom_type_robot(r->type), stats_nom_etat_robot(r->etat));
        printf("(%2d,%2d) ", r->position.x, r->position.y);
        /* La batterie est stockée en dixièmes de % : 1000 = 100 %. */
        printf("bat %5.1f%% charge %5.1f kg  ", r->batterie / 10.0, r->charge);
        if (r->commande != NULL) {
            printf("commande %s\n", r->commande->id);
        } else {
            printf("commande -\n");
        }
        numero++;
    }
}

/*
 * Affiche l'écran complet.
 *   photo         : la photo des robots à dessiner ;
 *   en_historique : 0 = on affiche le présent,
 *                   1 = on revoit un tick passé (on n'affiche que la carte).
 */
void affichage_ecran(const Entrepot *e, const InstantHistorique *photo, int en_historique)
{
    Bilan b;
    int en_attente;

    printf(EFFACER_ECRAN);

    /* 1. Ligne du haut */
    if (en_historique) {
        printf("%s*** HISTORIQUE : tick %d (actuel : %d) ***%s\n", GRAS, photo->tick, e->tick, NORMAL);
    } else {
        stats_calculer(e, &b);       /* calculé par le module stats */
        en_attente = liste_triee_taille(&e->express_en_attente) + file_taille(&e->standard_en_attente);
        printf("%sTick %d%s", GRAS, e->tick, NORMAL);
        printf("   terminees %d (retard %d)   refusees %d", b.terminees, b.en_retard, b.refusees);
        printf("   en attente %d   erreurs %d   score %d\n", en_attente, e->stats.erreurs, b.score);
    }

    /* 2. La carte et la légende */
    afficher_grille(e, photo);
    afficher_legende();
    if (e->afficher_bouchons) {
        printf("Bouchons (attentes cumulees par case) : %sfaible%s %smoyen%s %sfort%s\n",
               BOUCHON_FAIBLE, NORMAL, BOUCHON_MOYEN, NORMAL, BOUCHON_FORT, NORMAL);
    }

    /* 3. Les détails (seulement pour le présent) */
    if (!en_historique) {
        afficher_stations(e);
        afficher_robots(e);
        printf("Dernier evenement : %s\n", e->message);
    }
}

/*
 * Détail d'un robot (commande interactive "r <id>").
 */
void affichage_robot(const Robot *r)
{
    NoeudPile *p;
    NoeudTrie *a;
    Produit *produit;
    Arret *arret;

    printf("Robot %s : type %s, etat %s, position (%d,%d)\n", r->id, stats_nom_type_robot(r->type),
           stats_nom_etat_robot(r->etat), r->position.x, r->position.y);
    printf("  batterie %.1f %%, charge %.1f kg, distance parcourue %d cases\n",
           r->batterie / 10.0, r->charge, r->distance_totale);

    if (r->commande != NULL) {
        printf("  commande %s", r->commande->id);
    } else {
        printf("  commande -");
    }
    if (r->station_visee != NULL) {
        printf(", station visee %s", r->station_visee->id);
    } else {
        printf(", station visee -");
    }
    printf(", cases restantes du trajet : %d\n", liste_taille(&r->trajet));

    /* Le bac est une PILE : on part du sommet et on descend. */
    printf("  bac (du dessus vers le dessous) :");
    for (p = r->bac.sommet; p != NULL; p = p->dessous) {
        produit = p->donnee;
        printf(" %s", produit->reference);
    }

    /* Les arrêts sont dans une LISTE TRIÉE (ordre de passage). */
    printf("\n  arrets restants :");
    for (a = r->arrets.tete; a != NULL; a = a->suivant) {
        arret = a->donnee;
        printf(" %s x%d en (%d,%d)", arret->produit->reference, arret->quantite,
               arret->produit->prelevement.x, arret->produit->prelevement.y);
    }
    printf("\n");
}

/*
 * Détail d'une commande (commande interactive "o <id>").
 */
void affichage_commande(const Commande *c)
{
    Noeud *n;
    LigneCommande *l;

    printf("Commande %s : ", c->id);
    if (c->priorite == PRIORITE_EXPRESS) {
        printf("EXPRESS");
    } else {
        printf("STANDARD");
    }
    printf(", arrivee tick %d, echeance %d, etat %s\n", c->tick_arrivee, c->echeance,
           commandes_nom_etat(c->etat));

    if (c->station != NULL) {
        printf("  station %s", c->station->id);
    } else {
        printf("  station -");
    }
    if (c->robot != NULL) {
        printf(", robot %s", c->robot->id);
    } else {
        printf(", robot -");
    }
    printf(", tick de fin %d\n", c->tick_fin);

    /* Une ligne par produit commandé. */
    for (n = c->lignes.tete; n != NULL; n = n->suivant) {
        l = n->donnee;
        printf("  %s (%s) : demande %d, deposee %d\n", l->produit->reference, l->produit->nom,
               l->quantite, l->quantite_deposee);
    }
}
