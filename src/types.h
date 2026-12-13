#ifndef TYPES_H
#define TYPES_H

#include <stdio.h>
#include "liste.h"
#include "liste_triee.h"
#include "liste_double.h"
#include "pile.h"
#include "file.h"

#define TAILLE_ID 16
#define TAILLE_NOM 64

/* Le C interdit deux valeurs d'énuméré de même nom : STANDARD et EN_ATTENTE sont préfixés. */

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

typedef enum {
    OBJECTIF_CIRCULER,
    OBJECTIF_PRISE,
    OBJECTIF_DEPOT,
    OBJECTIF_CHARGE
} OBJECTIF;

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    char reference[TAILLE_ID];
    char nom[TAILLE_NOM];
    double poids;
    CATEGORIE_PRODUIT categorie;
    Position etagere;
    Position prelevement;
    int stock;
    int stock_reserve;
} Produit;

typedef struct {
    Produit *produit;
    int quantite;
    int quantite_deposee;
    int quantite_planifiee;
} LigneCommande;

struct Station;
struct Robot;

typedef struct Commande {
    char id[TAILLE_ID];
    int tick_arrivee;
    PRIORITE priorite;
    int echeance;
    Liste lignes;
    struct Station *station;
    ETAT_COMMANDE etat;
    int tick_fin;
    struct Robot *robot;
} Commande;

typedef struct Station {
    char id[TAILLE_ID];
    TYPE_CASE type;
    Position position;
    Position acces;
    File file;
    struct Robot *present;
    int nb_commandes;
} Station;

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
    int batterie;                 /* dixièmes de % : 1000 = 100 % */
    double charge;
    Pile bac;
    ListeTriee arrets;
    Liste trajet;
    int distance_totale;
    Commande *commande;
    OBJECTIF objectif;
    Station *station_visee;
    int dernier_tick_mouvement;
    int doit_decider;
    int veut_bouger;
    Position cible;
} Robot;

typedef struct {
    int tick;
    int nb_robots;
    Position *positions;
    ETAT_ROBOT *etats;
} InstantHistorique;

typedef struct {
    int erreurs;
    int ticks_inactifs;
    int bloque;
    int quitte;
} Statistiques;

typedef struct {
    int largeur;
    int hauteur;
    TYPE_CASE **carte;
    Liste robots;
    Liste produits;
    Liste stations;
    Liste commandes;
    ListeTriee commandes_a_venir;
    ListeTriee express_en_attente;
    File standard_en_attente;
    Liste commandes_terminees;
    ListeDouble historique;
    int tick;
    Statistiques stats;
    int nb_robots;
    Position *positions_avant;
    Position *positions_apres;
    int **distance_charge;
    int tour_de_refus;
    FILE *journal;
    char message[160];
    int **attentes;
    int ticks_a_enchainer;
    int delai_ms;
    NoeudDouble *curseur_historique;
    int afficher_bouchons;
} Entrepot;

#endif
