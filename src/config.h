#ifndef CONFIG_H
#define CONFIG_H

/*
 * Tous les paramètres du programme. Aucun argument au lancement :
 * on modifie ce fichier puis on recompile (make).
 */

/* ---------- Paramètres demandés par le sujet ---------- */

/* Dossier du scénario à charger (relatif au dossier où l'on lance ./entrepot). */
#define DOSSIER_SCENARIO "scenarios/01_exemple"

/* 1 = affichage dans le terminal + commandes interactives,
   0 = mode sans affichage (rapport + ligne SCORE). */
#define AFFICHAGE 1

/* Graine passée une seule fois à srand() dans main(). */
#define GRAINE 42

/* Nombre maximal de ticks simulés. */
#define TICKS_MAX 50000

/* Délai entre deux ticks en mode continu (millisecondes). */
#define VITESSE_MS 100

/* ---------- Choix de simulation ---------- */

/* 1 = raccourcis (niveau 2) : plus court chemin par n'importe quelle allée.
   0 = règle de base (niveau 1) : on ne descend que dans l'allée de la destination. */
#define RACCOURCIS 1

/* 1 = tournées (niveau 2) : plusieurs lignes d'une commande par trajet.
   0 = missions simples (niveau 1) : une seule ligne par trajet. */
#define TOURNEES 1

/* 1 = niveau 3 : une commande est confiée au robot qui la terminera le plus tôt
       (estimation du temps total : trajets, vitesse, prises, dépôts, recharge).
   0 = niveau 2 : au robot dont le trajet jusqu'au premier arrêt est le plus court. */
#define AFFECTATION_RAPIDE 1

/* Nombre de ticks enchaînés par la commande interactive "c". */
#define TICKS_CONTINU 50

/* Nombre de ticks conservés dans l'historique. */
#define TAILLE_HISTORIQUE 300

/* Nombre de ticks sans aucune action avant de déclarer un blocage. */
#define TICKS_BLOCAGE 20

/* Nombre maximal de robots dans la file d'attente d'une station. */
#define TAILLE_FILE_STATION 3

/* Un robot libre dont la batterie passe sous ce seuil (%) va se recharger. */
#define SEUIL_RECHARGE_LIBRE 50

/* Batterie ajoutée par tick dans une station de charge (%). */
#define RECHARGE_PAR_TICK 5

/* Fichier où sont journalisés les événements (refus, pannes, erreurs...). */
#define FICHIER_JOURNAL "journal.txt"

/* ---------- Caractéristiques des robots (sujet) ---------- */

#define CHARGE_MAX_LEGER 10.0
#define CHARGE_MAX_STANDARD 40.0
#define CHARGE_MAX_LOURD 150.0

/* Consommation en DIXIÈMES de % par case (0,1 % = 1). */
#define CONSO_LEGER 1
#define CONSO_STANDARD 2
#define CONSO_LOURD 3

#endif
