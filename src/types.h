#ifndef TYPES_H
#define TYPES_H

#include <stdio.h>
#include "liste.h"
#include "liste_triee.h"
#include "liste_double.h"
#include "pile.h"
#include "file.h"

/*
 * Contrat commun : tous les énumérés et toutes les structures.
 *
 * Remarque sur les énumérés : en C, deux énumérés ne peuvent pas avoir
 * une valeur de même nom. Le sujet utilise STANDARD dans TYPE_ROBOT,
 * CATEGORIE_PRODUIT et PRIORITE, et EN_ATTENTE dans ETAT_ROBOT et
 * ETAT_COMMANDE. On garde donc les noms de types du sujet, et on préfixe
 * les valeurs de ces énumérés (ROBOT_, PRODUIT_, PRIORITE_, COMMANDE_).
 */

#define TAILLE_ID 16
#define TAILLE_NOM 64

/* ---------- Énumérés imposés par le sujet ---------- */

typedef enum {
    MUR,
    ETAGERE,
    VERS_HAUT,
    VERS_BAS,
    VERS_GAUCHE,
    VERS_DROITE,
    STATION_PREPARATION,
    STATION_CHARGE
} TYPE_CASE;

typedef enum {
    ROBOT_LEGER,
    ROBOT_STANDARD,
    ROBOT_LOURD
} TYPE_ROBOT;

typedef enum {
    LIBRE,
    EN_MISSION,
    EN_ATTENTE,
    EN_CHARGE,
    EN_PANNE
} ETAT_ROBOT;

typedef enum {
    PRODUIT_STANDARD,
    PRODUIT_FRAGILE,
    PRODUIT_VOLUMINEUX
} CATEGORIE_PRODUIT;

typedef enum {
    PRIORITE_STANDARD,
    PRIORITE_EXPRESS
} PRIORITE;

typedef enum {
    COMMANDE_A_VENIR,
    COMMANDE_EN_ATTENTE,
    COMMANDE_EN_PREPARATION,
    COMMANDE_TERMINEE,
    COMMANDE_EN_RETARD,
    COMMANDE_REFUSEE
} ETAT_COMMANDE;

/* Ce que le robot est en train de chercher à faire (ajout de notre part). */
typedef enum {
    OBJECTIF_CIRCULER,   /* pas de but : il suit les flèches */
    OBJECTIF_PRISE,      /* aller au prochain arrêt et prendre les produits */
    OBJECTIF_DEPOT,      /* aller à la station P de sa commande et déposer */
    OBJECTIF_CHARGE      /* aller dans une station C et se recharger */
} OBJECTIF;

/* ---------- Structures ---------- */

typedef struct {
    int x;   /* colonne, 0 à gauche */
    int y;   /* ligne, 0 en haut */
} Position;

typedef struct {
    char reference[TAILLE_ID];
    char nom[TAILLE_NOM];
    double poids;                 /* poids unitaire en kg */
    CATEGORIE_PRODUIT categorie;
    Position etagere;             /* position de l'étagère (S) */
    Position prelevement;         /* case "v" voisine où le robot s'arrête */
    int stock;                    /* stock réel, diminue à chaque prise */
    int stock_reserve;            /* unités promises à des commandes acceptées */
} Produit;

typedef struct {
    Produit *produit;
    int quantite;                 /* quantité demandée */
    int quantite_deposee;         /* déjà déposée à la station */
    int quantite_planifiee;       /* déjà mise dans une tournée */
} LigneCommande;

struct Station;
struct Robot;

typedef struct Commande {
    char id[TAILLE_ID];
    int tick_arrivee;
    PRIORITE priorite;
    int echeance;
    Liste lignes;                 /* de LigneCommande * */
    struct Station *station;      /* station P affectée */
    ETAT_COMMANDE etat;
    int tick_fin;                 /* tick du dernier dépôt, -1 sinon */
    struct Robot *robot;          /* robot qui la prépare */
} Commande;

typedef struct Station {
    char id[TAILLE_ID];           /* P1, P2... ou C1, C2... */
    TYPE_CASE type;               /* STATION_PREPARATION ou STATION_CHARGE */
    Position position;
    Position acces;               /* case de circulation voisine */
    File file;                    /* robots qui attendent (3 au plus) */
    struct Robot *present;        /* robot dans la station, ou NULL */
    int nb_commandes;             /* commandes affectées non terminées (P) */
} Station;

/* Un arrêt de tournée : prendre "quantite" unités de "produit". */
typedef struct {
    Produit *produit;
    int quantite;
    LigneCommande *ligne;
} Arret;

typedef struct Robot {
    char id[TAILLE_ID];
    TYPE_ROBOT type;
    ETAT_ROBOT etat;
    Position position;
    int batterie;                 /* en dixièmes de % : 1000 = 100 % */
    double charge;                /* charge actuelle en kg */
    Pile bac;                     /* de Produit * (une entrée par unité) */
    ListeTriee arrets;            /* de Arret *, triés par ordre de passage */
    Liste trajet;                 /* de Position *, cases restantes */
    int distance_totale;          /* nombre de cases parcourues */

    /* Ajouts pour la simulation */
    Commande *commande;           /* commande en cours, ou NULL */
    OBJECTIF objectif;
    Station *station_visee;       /* station où il va (P ou C), ou NULL */
    int dernier_tick_mouvement;   /* pour les robots lourds */
    int doit_decider;             /* 1 : vient de recevoir une commande */
    int veut_bouger;              /* intention calculée pour ce tick */
    Position cible;               /* case visée pour ce tick */
} Robot;

/* Photo d'un tick, conservée dans l'historique. */
typedef struct {
    int tick;
    int nb_robots;
    Position *positions;          /* tableau alloué : nb_robots cases */
    ETAT_ROBOT *etats;            /* tableau alloué : nb_robots cases */
} InstantHistorique;

typedef struct {
    int erreurs;                  /* erreurs relevées par le vérificateur */
    int ticks_inactifs;           /* ticks consécutifs sans aucune action */
    int bloque;                   /* 1 si un blocage a été détecté */
    int quitte;                   /* 1 si l'utilisateur a quitté */
} Statistiques;

typedef struct {
    /* Carte : tableau 2D alloué aux dimensions lues. carte[y][x]. */
    int largeur;
    int hauteur;
    TYPE_CASE **carte;

    Liste robots;                 /* de Robot *, dans l'ordre du fichier */
    Liste produits;               /* de Produit * (catalogue) */
    Liste stations;               /* de Station *, ordre de lecture */
    Liste commandes;              /* de Commande * : toutes, pour la libération */

    ListeTriee commandes_a_venir; /* clé = tick d'arrivée */
    ListeTriee express_en_attente;/* clé = échéance */
    File standard_en_attente;
    Liste commandes_terminees;    /* terminées (à l'heure ou en retard) */

    ListeDouble historique;       /* de InstantHistorique * */

    int tick;
    Statistiques stats;

    /* Ajouts techniques */
    int nb_robots;
    Position *positions_avant;    /* pour le vérificateur (nb_robots cases) */
    Position *positions_apres;
    int **distance_charge;        /* [y][x] : cases jusqu'à la C la plus proche */
    int tour_de_refus;            /* cases pour revenir devant une C après un refus */
    FILE *journal;
    char message[160];            /* dernier événement, affiché sous la carte */
    int **attentes;               /* [y][x] : ticks où un robot a dû attendre sur cette case (niveau 3) */

    /* État de l'interaction (mode affichage) */
    int ticks_a_enchainer;
    int delai_ms;
    NoeudDouble *curseur_historique;
    int afficher_bouchons;        /* 1 = la carte montre les bouchons (touche e) */
} Entrepot;

#endif
