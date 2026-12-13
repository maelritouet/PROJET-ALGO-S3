#include <stdio.h>
#include "affichage.h"
#include "station.h"
#include "stats.h"
#include "commandes.h"

#define EFFACER_ECRAN "\033[H\033[2J"
#define NORMAL        "\033[0m"
#define GRAS          "\033[1m"
#define GRIS          "\033[90m"
#define JAUNE         "\033[33m"
#define FOND_VIOLET   "\033[45;97m"
#define FOND_BLEU     "\033[44;97m"
#define BRIQUE        "\033[37;100m"

#define BOUCHON_FAIBLE "\033[30;103m"
#define BOUCHON_MOYEN  "\033[30;43m"
#define BOUCHON_FORT   "\033[97;41m"

#define COULEUR_LIBRE      "\033[1;30;47m"
#define COULEUR_MISSION    "\033[1;30;42m"
#define COULEUR_ATTENTE    "\033[1;30;43m"
#define COULEUR_CHARGE     "\033[1;30;46m"
#define COULEUR_PANNE      "\033[1;97;41m"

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

static int robot_sur_case(const InstantHistorique *photo, int x, int y)
{
    for (int i = 0; i < photo->nb_robots; i++) {
        if (photo->positions[i].x == x && photo->positions[i].y == y) {
            return i;
        }
    }
    return -1;
}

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

static void afficher_case(const Entrepot *e, const InstantHistorique *photo, int x, int y, int max_attentes)
{
    int i;
    Position p;
    Station *s;
    i = robot_sur_case(photo, x, y);
    if (i != -1) {
        printf("%s%02d%s", couleur_robot(photo->etats[i]), i + 1, NORMAL);
        return;
    }
    switch (e->carte[y][x]) {
    case MUR:         afficher_brique(x, y);           break;
    case ETAGERE:     printf("%s[]%s", JAUNE, NORMAL); break;
    case VERS_HAUT:   printf("%s^ %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case VERS_BAS:    printf("%sv %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case VERS_GAUCHE: printf("%s< %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case VERS_DROITE: printf("%s> %s", couleur_fleche(e, x, y, max_attentes), NORMAL); break;
    case STATION_PREPARATION:
    case STATION_CHARGE:
        p.x = x;
        p.y = y;
        s = station_trouver(e, p);
        if (e->carte[y][x] == STATION_PREPARATION) {
            printf("%s", FOND_VIOLET);
        } else {
            printf("%s", FOND_BLEU);
        }
        if (s != NULL) {
            printf("%-2.2s", s->id);
        } else {
            printf("??");
        }
        printf("%s", NORMAL);
        break;
    }
}

static void afficher_grille(const Entrepot *e, const InstantHistorique *photo)
{
    int max_attentes = stats_case_plus_embouteillee(e, NULL);
    for (int y = 0; y < e->hauteur; y++) {
        for (int x = 0; x < e->largeur; x++) {
            afficher_case(e, photo, x, y, max_attentes);
        }
        printf("\n");
    }
}

static void afficher_legende(void)
{
    printf("Legende robots : ");
    printf("%slibre%s ", COULEUR_LIBRE, NORMAL);
    printf("%smission%s ", COULEUR_MISSION, NORMAL);
    printf("%sfile d'attente%s ", COULEUR_ATTENTE, NORMAL);
    printf("%scharge%s ", COULEUR_CHARGE, NORMAL);
    printf("%spanne%s\n", COULEUR_PANNE, NORMAL);
}

static void afficher_stations(const Entrepot *e)
{
    NoeudFile *f;
    Station *s;
    Robot *r;
    printf("%sStations%s\n", GRAS, NORMAL);
    for (Noeud *n = e->stations.tete; n != NULL; n = n->suivant) {
        s = n->donnee;
        printf("  %-3s dedans: ", s->id);
        if (s->present != NULL) {
            printf("%-4s", s->present->id);
        } else {
            printf("-   ");
        }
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

static void afficher_robots(const Entrepot *e)
{
    Robot *r;
    int numero = 1;
    printf("%sRobots%s\n", GRAS, NORMAL);
    for (Noeud *n = e->robots.tete; n != NULL; n = n->suivant) {
        r = n->donnee;
        printf("  %s%02d%s ", couleur_robot(r->etat), numero, NORMAL);
        printf("%-4s %-8s %-10s ", r->id, stats_nom_type_robot(r->type), stats_nom_etat_robot(r->etat));
        printf("(%2d,%2d) ", r->position.x, r->position.y);
        printf("bat %5.1f%% charge %5.1f kg  ", r->batterie / 10.0, r->charge);
        if (r->commande != NULL) {
            printf("commande %s\n", r->commande->id);
        } else {
            printf("commande -\n");
        }
        numero++;
    }
}

void affichage_ecran(const Entrepot *e, const InstantHistorique *photo, int en_historique)
{
    Bilan b;
    int en_attente;
    printf(EFFACER_ECRAN);
    if (en_historique) {
        printf("%s*** HISTORIQUE : tick %d (actuel : %d) ***%s\n", GRAS, photo->tick, e->tick, NORMAL);
    } else {
        stats_calculer(e, &b);
        en_attente = liste_triee_taille(&e->express_en_attente) + file_taille(&e->standard_en_attente);
        printf("%sTick %d%s", GRAS, e->tick, NORMAL);
        printf("   terminees %d (retard %d)   refusees %d", b.terminees, b.en_retard, b.refusees);
        printf("   en attente %d   erreurs %d   score %d\n", en_attente, e->stats.erreurs, b.score);
    }
    afficher_grille(e, photo);
    afficher_legende();
    if (e->afficher_bouchons) {
        printf("Bouchons (attentes cumulees par case) : %sfaible%s %smoyen%s %sfort%s\n",
               BOUCHON_FAIBLE, NORMAL, BOUCHON_MOYEN, NORMAL, BOUCHON_FORT, NORMAL);
    }
    if (!en_historique) {
        afficher_stations(e);
        afficher_robots(e);
        printf("Dernier evenement : %s\n", e->message);
    }
}

void affichage_robot(const Robot *r)
{
    NoeudPile *p;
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
    printf("  bac (du dessus vers le dessous) :");
    for (p = r->bac.sommet; p != NULL; p = p->dessous) {
        produit = p->donnee;
        printf(" %s", produit->reference);
    }
    printf("\n  arrets restants :");
    for (NoeudTrie *a = r->arrets.tete; a != NULL; a = a->suivant) {
        arret = a->donnee;
        printf(" %s x%d en (%d,%d)", arret->produit->reference, arret->quantite,
               arret->produit->prelevement.x, arret->produit->prelevement.y);
    }
    printf("\n");
}

void affichage_commande(const Commande *c)
{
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
    for (Noeud *n = c->lignes.tete; n != NULL; n = n->suivant) {
        l = n->donnee;
        printf("  %s (%s) : demande %d, deposee %d\n", l->produit->reference, l->produit->nom,
               l->quantite, l->quantite_deposee);
    }
}
