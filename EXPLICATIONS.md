# Explications du code — préparation à la soutenance

Pour chaque module : son **rôle**, ses **fonctions principales**, les **pièges** à connaître, et 2 ou 3 **petites modifications** que le jury pourrait demander, avec l'endroit exact où les faire.

Conseils pour la modification en direct :
- commencer par `grep -n "nom" src/*.c` pour retrouver la fonction ;
- recompiler souvent (`make`), car `-Werror` transforme chaque avertissement en erreur. Le piège classique : une variable déclarée mais pas utilisée ;
- tester vite en mode sans affichage (`AFFICHAGE 0`) sur `01_exemple` ou `02_petit`, puis lancer `make test`.

---

## Vue d'ensemble en 6 phrases

1. `main.c` lit le scénario (`lecture_scenario`), puis appelle `simulation_tick` en boucle jusqu'à `simulation_terminee`, puis affiche le rapport (`stats_afficher_rapport`).
2. Tout est rangé dans un `Entrepot` (voir `types.h`), passé par pointeur partout : aucune variable globale.
3. À chaque tick, les nouvelles commandes arrivent, sont confiées aux robots libres, puis chaque robot agit sur place (prendre, déposer, recharger) ou dit où il veut aller (*intention*).
4. Les conflits sont résolus (une case libre au début du tick, un seul robot par case), puis les robots bougent.
5. Le vérificateur contrôle le tick sans connaître la logique de la simulation, l'historique garde une photo, et l'on regarde s'il y a un blocage.
6. Les trajets sont calculés par un parcours en largeur (BFS) sur les cases : c'est le cœur « algorithmique » du projet.

---

## `config.h` et `types.h`

**Rôle.** `config.h` regroupe **toutes** les constantes (`#define`). `types.h` contient tous les énumérés et toutes les structures : c'est le contrat commun à tous les modules.

**À savoir.**
- Les énumérés du sujet ont des valeurs en double (`STANDARD` trois fois, `EN_ATTENTE` deux fois), ce que le C interdit. Les valeurs en conflit sont donc préfixées : `ROBOT_STANDARD`, `PRODUIT_STANDARD`, `PRIORITE_STANDARD`, `COMMANDE_EN_ATTENTE`.
- La batterie est un **entier en dixièmes de %** (`1000` = 100 %). La consommation `0,1 %` vaut donc `1` (`CONSO_LEGER`).
- `OBJECTIF` (ajout) : ce que le robot cherche à faire (`CIRCULER`, `PRISE`, `DEPOT`, `CHARGE`).
- `carte[y][x]` : d'abord la ligne `y`, ensuite la colonne `x`. Piège très classique.

**Modifications possibles.**
- *Changer la vitesse de recharge à 10 % par tick* : `RECHARGE_PAR_TICK` dans `config.h`.
- *Files d'attente de 5 robots* : `TAILLE_FILE_STATION` dans `config.h`.
- *Ajouter un champ à un robot* (par exemple, un compteur de commandes livrées) : l'ajouter dans `struct Robot` (`types.h`), l'initialiser dans `robot_creer` (`lecture.c`), l'incrémenter où il faut.

---

## Structures de données : `liste`, `liste_triee`, `liste_double`, `pile`, `file`

**Rôle.** Des structures génériques : chaque noeud contient un `void *donnee`. On y range des `Robot *`, des `Produit *`, des `Position *`…

**Fonctions principales.**
- `liste` : `liste_ajouter_tete`, `liste_ajouter_fin` (parcourt jusqu'au dernier noeud), `liste_retirer_tete` (renvoie la donnée), `liste_retirer` (par pointeur), `liste_contient`, `liste_element(i)`, `liste_vider(l, liberer_donnees)`.
- `liste_triee` : `liste_triee_inserer(l, cle, donnee)` avance tant que la clé suivante est **`<=`** : à clé égale, le nouveau va **après** les anciens (ordre d'arrivée conservé, donc déterminisme). Aussi `liste_triee_premiere_cle` et `liste_triee_derniere_cle`.
- `liste_double` : `tete` et `queue`, chaque noeud a `precedent` et `suivant`. L'ajout en fin est en O(1) grâce à `queue`.
- `pile` : `pile_empiler`, `pile_depiler`, `pile_sommet` ; le champ `dessous` pointe vers l'élément en dessous.
- `file` : `file_enfiler` (en queue), `file_defiler` (en tête), plus `file_retirer` (un robot qui quitte la file en plein milieu).

**Pièges.**
- `liste_vider(l, 1)` fait `free` sur chaque donnée : uniquement si la donnée vient d'un simple `malloc` et que la liste en est **propriétaire**. Exemple : `e->commandes_terminees` ne fait que pointer vers des commandes possédées par `e->commandes`, donc on la vide avec `0`.
- Dans `file_retirer`, si l'on retire le dernier élément, il faut remettre `queue` à jour (le test `ordre FIFO apres retrait` le vérifie).
- Tous les modules allouent avec `allouer(taille)` (dans `liste.c`) : c'est un `malloc` qui affiche un message et quitte si la mémoire manque. On n'a donc pas à tester `NULL` après chaque allocation.

**Modifications possibles.**
- *Ajouter `liste_inserer_position(l, i, donnee)`* : parcourir `i - 1` noeuds comme dans `liste_element`, puis brancher le nouveau noeud (penser au cas `i == 0`).
- *Liste triée décroissante* : dans `liste_triee_inserer`, inverser les comparaisons (`cle > l->tete->cle` et `courant->suivant->cle >= cle`).
- *Ajouter un test* dans `tests/tests.c` : copier un bloc `verifier(...)`.

---

## `carte`

**Rôle.** Le tableau 2D dynamique (`carte_allouer` : une allocation pour le tableau de lignes, puis une par ligne ; même chose pour `e->attentes`, le compteur de la carte des bouchons), les fonctions d'accès et la vérification de l'organisation imposée par le sujet.

**Fonctions principales.**
- `carte_type_depuis_caractere` / `carte_caractere` : conversion caractère ↔ `TYPE_CASE` avec la chaîne `SYMBOLES = "#S^v<>PC"`, écrite dans l'ordre de l'énuméré (`SYMBOLES[MUR] == '#'`, etc.). `strchr` cherche le caractère dans la chaîne ; sa position est la valeur de l'énuméré.
- `carte_case_suivante(e, p)` : la case vers laquelle pointe la flèche de `p`.
- `carte_case_prelevement(e, etagere, &p)` : la case `v` à gauche ou à droite d'une étagère. Elle renvoie le **nombre** trouvé (1 si la carte est valide).
- `carte_case_acces(e, station, &p)` : la case voisine située sur la colonne de retour (`x == 1`) ou le couloir bas (`y == hauteur - 2`).
- `carte_est_couloir` : couloir haut, couloir bas ou colonne de retour (sert aux priorités des conflits).
- `carte_verifier` : appelle `carte_verifier_fixes` (bord et couloirs), `carte_verifier_colonnes` (allées complètes ou colonnes d'étagères) et `carte_verifier_etageres_stations`.

**Pièges.** La rangée `y` est écrite à la ligne `y + 2` du fichier (la ligne 1 contient les dimensions) : c'est le numéro utilisé dans les messages d'erreur. `carte_type_impose` dit quel symbole est obligatoire pour chaque case des couloirs.

**Modifications possibles.**
- *Nouveau symbole* (par exemple `X` = zone interdite) : ajouter la valeur à la fin de `TYPE_CASE` (`types.h`), ajouter `X` à la fin de `SYMBOLES`, puis un `case` dans `afficher_case` (`affichage.c`).
- *Accepter des stations sur le bord droit* : modifier `carte_est_case_acces` (et `est_case_acces` dans `verificateur.c`).

---

## `lecture`

**Rôle.** Lire les 4 fichiers et refuser tout scénario invalide avec `fichier:ligne: cause` sur `stderr`.

**Fonctions principales.**
- `lecture_scenario` : appelle `entrepot_initialiser` puis lit carte, produits, robots et commandes, dans cet ordre (chaque fichier a besoin des précédents).
- `lire_ligne` : `fgets` puis retrait de `\n` et `\r`.
- `decouper(ligne, ';', champs, max)` : remplace chaque `;` par `\0` et renvoie le **nombre total** de champs, même au-delà de `max`. C'est ce qui permet le message « 5 champs attendus, 4 trouvés ».
- `lire_entier` et `lire_reel` (`strtol` et `strtod`) refusent un texte qui n'est pas entièrement un nombre (`*fin != '\0'`).
- `lecture_csv` : boucle commune aux 3 CSV (saute l'en-tête et les lignes vides) ; `lecture_un_produit`, `lecture_un_robot` et `lecture_une_commande` font les contrôles. Chacune est une suite de `else if` : le premier contrôle qui échoue écrit le message.
- `lecture_lignes` : découpe `P0001x4|P0002x1` avec `strchr('|')` et `strrchr('x')`.

**Pièges.** En cas d'erreur, l'objet en cours de création est libéré (`free(p)`, `commande_liberer(c)`). Ce qui est déjà dans les listes sera libéré par `simulation_liberer`, appelée par `main` même en cas d'erreur.

**Modifications possibles.**
- *Refuser une commande dont l'échéance est avant son arrivée* : dans `lecture_une_commande`, ajouter un `else if (c->echeance < c->tick_arrivee) { fprintf(stderr, "%s:%d: echeance avant l'arrivee\n", chemin, num); }` avant le dernier `else if`.
- *Refuser un produit de plus de 150 kg* : un `else if` de plus dans `lecture_un_produit`.
- *Ajouter un champ au CSV des robots* : passer `nb_attendus` à 6 dans `lecture_csv` (cas `type == 1`) et lire `champs[5]` dans `lecture_un_robot`.

---

## `trajet`

**Rôle.** Calculer le plus court chemin entre deux cases en respectant les sens de circulation.

**Fonctions principales.**
- `trajet_voisins(e, p, arrivee, colonne, voisins)` : les cases atteignables en un pas depuis `p`. Ce sont (1) la case de la flèche, (2) sur le couloir haut, la case du dessous si c'est une allée autorisée, (3) la station d'arrivée si `p` est sa case d'accès, et (4) depuis une station, sa case d'accès.
- `trajet_colonne_autorisee` : avec `RACCOURCIS`, toutes les allées ; sinon (règle de base), seulement l'allée de la destination.
- `trajet_bfs` : file d'indices (`indice = y * largeur + x`) dans un tableau `a_visiter`, et tableau `parent`. La première fois qu'on atteint l'arrivée, on a le plus court chemin.
- `trajet_calculer` : remonte les `parent` depuis l'arrivée en ajoutant **en tête** de la liste, ce qui met le trajet dans le bon ordre. `trajet_longueur` compte les pas sans construire la liste.

**Pièges.** Le trajet ne contient pas la case de départ mais contient l'arrivée. Le robot n'entre dans une station que si c'est la destination du BFS (voisin n°3).

**Modifications possibles.**
- *Interdire une allée* (travaux en colonne 9) : dans `trajet_voisins`, ajouter `&& p.x != 9` à la condition du voisin n°2.
- *Autoriser seulement les allées à droite du robot* : comparer `p.x` à la colonne de départ (à passer en paramètre).
- *Afficher la longueur d'un trajet* dans le détail d'un robot : `liste_taille(&r->trajet)` (déjà fait dans `affichage_robot`).

---

## `commandes`

**Rôle.** Arrivée des commandes, stock, priorités, choix du robot, découpage en tournées, dépôts.

**Fonctions principales.**
- `commandes_gerer_arrivees` : tant que la première commande « à venir » a `tick_arrivee <= tick`, on la retire de la liste triée. Si `stock - stock_reserve` est insuffisant (`stock_suffisant`), elle est **refusée** ; sinon on **réserve** le stock (`reserver_stock`) et on la met dans `express_en_attente` (liste triée par échéance) ou `standard_en_attente` (file).
- `commandes_affecter` : les express d'abord. Pour la file standard, chaque commande est défilée une fois : si aucun robot ne peut la prendre, elle est ré-enfilée (l'ordre est conservé après un tour complet). Une commande impossible pour l'instant ne bloque donc pas les autres.
- `choisir_robot` : parmi les robots libres et compatibles (`commandes_robot_compatible` : poids unitaire ≤ charge max ; volumineux ⇒ lourd), celui qui a le plus petit « coût ». Avec `AFFECTATION_RAPIDE 1` (niveau 3), le coût est `temps_estime` : `(trajet jusqu'au premier arrêt + tournées × boucle arrêt→station) × (2 si lourd, sinon 1) + 2 × unités + recharge manquante`. Avec `AFFECTATION_RAPIDE 0` (niveau 2), c'est la distance jusqu'au premier arrêt (`distance_premier_arret`).
- `commandes_planifier_tournee` = `planifier_non_fragiles` (on remplit en poids, une ligne trop lourde est découpée) + `planifier_un_fragile` (une unité, seulement si elle est le dernier arrêt).
- `rang_de_passage` : clé de tri des arrêts. On regroupe par allée (distance jusqu'au haut de l'allée × hauteur), puis on trie de haut en bas (`+ y`).
- `commandes_deposer` / `terminer` : une unité déposée ; quand tout est déposé, la commande est `TERMINEE` ou `EN_RETARD` (`tick > echeance`).

**Pièges.** `quantite_planifiee` (déjà dans une tournée) n'est pas `quantite_deposee` (déjà à la station). Le stock réel ne diminue qu'à la prise (`robot_prendre` dans `simulation.c`).

**Modifications possibles.**
- *Une express de plus de 3 lignes passe en standard* : dans `commandes_gerer_arrivees`, tester `liste_taille(&c->lignes) > 3` avant le `if (c->priorite == ...)`.
- *Choisir le robot qui a le plus de batterie* : dans `choisir_robot`, prendre `cout = -r->batterie`.
- *Pénaliser davantage les robots lourds* : dans `temps_estime`, remplacer `2` par `3` dans `ticks_par_case`.
- *Autoriser 2 unités fragiles par tournée* : dans `planifier_un_fragile`, remplacer le `1` de `ajouter_arret(r, l, 1, rang)` par le nombre voulu (borné par le reste de la ligne).

---

## `station`

**Rôle.** Stations P et C : création, files d'attente, entrée et sortie, choix d'une station.

**Fonctions principales.**
- `station_creer_toutes` : parcourt la carte dans l'ordre de lecture et nomme les stations `P1, P2…` et `C1, C2…`.
- `station_rejoindre_file` (si moins de `TAILLE_FILE_STATION`), `station_quitter_file`, `station_entrer` (sort de la file et devient `present`), `station_sortir`.
- `station_est_son_tour` : station vide **et** (file vide **ou** robot en tête).
- `station_choisir_preparation` : la P qui a le moins de commandes en cours (`nb_commandes`).
- `station_choisir_charge(e, r, exiger_libre)` : la C la plus proche. Avec `exiger_libre = 1`, seulement une C vide avec file vide ; sinon, une C qui a de la place.
- `station_charge_libre_a_acces` (C libre dont la case d'accès est ici) et `station_charge_demandee` (quelqu'un attend une C).

**Modifications possibles.**
- *Choisir la station P la plus proche du robot* : dans `lancer` (`commandes.c`), remplacer l'appel à `station_choisir_preparation` par une boucle qui compare `trajet_longueur(e, r->position, s->position)`.
- *Afficher le nombre de robots servis par station* : ajouter un compteur dans `Station`, l'incrémenter dans `station_entrer`, l'afficher dans `afficher_stations`.

---

## `batterie`

**Rôle.** Consommation, recharge, et les règles qui évitent les pannes.

**Fonctions principales.**
- `batterie_preparer` : calcule une fois la table `distance_charge[y][x]` (distance à la station C la plus proche) et `tour_de_refus` (cases qu'un robot refusé devant une C fait pour y revenir).
- `batterie_marge` = `tour_de_refus × consommation`.
- `batterie_besoin_tournee` : (tournée + retour jusqu'à une C) × consommation + **2 marges**. Le robot ne part que s'il a assez (sinon il va charger) ; si même 100 % ne suffit pas, `robot_decider` raccourcit la tournée.
- `batterie_en_danger(e, r, case_suivante)` : après ce pas, peut-on encore atteindre une C avec **1 marge** ? Sinon, recharge d'urgence (appelée dans `robot_agir`).
- `batterie_consommer`, `batterie_recharger` (+5 %, au plus 100 %).

**Pièges.** On contrôle la case **suivante**, pas la case actuelle : sans raccourcis, dépasser la dernière C de la colonne de retour fait passer la distance de recharge de quelques cases à un tour complet. La marge d'urgence (1) est plus petite que celle d'avant tournée (2) ; sinon un robot pourrait faire recharge, départ, recharge… à l'infini.

**Modifications possibles.**
- *Consommation doublée quand le robot est chargé* : dans `batterie_consommer`, ajouter `if (r->charge > 0) r->batterie -= batterie_consommation(r->type);`.
- *Marge plus prudente* : multiplier par 2 dans `batterie_marge`.
- *Compter les recharges* : un compteur dans `Robot`, incrémenté dans `batterie_recharger`.

---

## `simulation`

**Rôle.** Le déroulement d'un tick et toutes les décisions des robots.

**Fonctions principales (dans l'ordre d'un tick).**
- `simulation_tick` : arrivées, affectation, `robot_agir` pour chaque robot, `resoudre_conflits`, `deplacer_robots`, `mettre_a_jour_etat`, vérificateur, `e->tick++`, historique, `detecter_blocage`.
- `robot_decider` : appelé quand le robot reçoit une commande, finit de déposer ou finit de charger. Dans l'ordre : arrêts restants → `PRISE` ; bac non vide → `DEPOT` ; reste à planifier → nouvelle tournée (et recharge d'abord si besoin) ; sinon la commande est finie → `robot_decider_libre` (se recharger, se garer ou circuler).
- `robot_agir` : action sur place (`robot_agir_en_station`, `robot_prendre`) ou calcul de l'intention (`robot_calculer_intention`), puis contrôle de batterie sur la case visée.
- `robot_aller_vers_station` : la règle des files (prendre place une case avant ; premier et station occupée → attendre ; sur la case d'accès sans que ce soit son tour → quitter la file et refaire un tour).
- `robot_vouloir_aller` : enregistre l'intention ; un robot lourd n'avance que si `tick - dernier_tick_mouvement >= 2`.
- `resoudre_conflits` : (1) case occupée au début du tick → pas de mouvement ; (2) même case visée → `passe_avant` (couloir 0 < allée 1 < station 2, puis plus petit `id`). Chaque robot qui doit attendre passe par `robot_attendre`, qui ajoute 1 à `e->attentes[y][x]` : c'est la carte des bouchons (niveau 3).
- `deplacer_robot` : sortie et entrée de station, retrait de la tête du trajet, batterie, distance, panne éventuelle.

**Pièges.** On ne change aucune position avant d'avoir résolu **tous** les conflits : c'est ce qui garantit « libre au début du tick ». Les robots sont toujours parcourus dans l'ordre du fichier (déterminisme).

**Modifications possibles.**
- *Robot lourd : un tick sur 3* : dans `robot_vouloir_aller`, remplacer `< 2` par `< 3` (idéalement avec une constante dans `config.h`).
- *Inverser la priorité couloir / allée* : échanger les valeurs `0` et `1` renvoyées par `priorite_origine`.
- *Blocage au bout de 50 ticks* : `TICKS_BLOCAGE` dans `config.h`.

---

## `verificateur`

**Rôle.** Contrôle indépendant de chaque tick. Il ne reçoit que la carte et deux tableaux de positions (avant et après) : il ne connaît pas la logique de `simulation`.

**Fonctions principales.** `verificateur_controler` appelle `controler_un_robot` pour chaque robot (hors carte ou sur un mur, plus d'une case, sens interdit via `deplacement_autorise`, entrée dans une case occupée au début du tick), puis compte les paires de robots sur la même case.

**Pièges.** Le module refait volontairement ses propres petits calculs (flèche, voisinage, case d'accès) au lieu d'appeler `carte.c` : c'est ce qui le rend indépendant.

**Modifications possibles.**
- *Nouvelle erreur : un robot lourd qui bouge deux ticks de suite*. Il faut alors passer au vérificateur les types des robots et les positions du tick d'avant (un tableau de plus en paramètre).
- *Afficher les erreurs à l'écran* en plus du journal : un `fprintf(stderr, ...)` dans `signaler`.

---

## `stats`

**Rôle.** Bilan de fin, score, rapport, journal des événements.

**Fonctions principales.**
- `stats_calculer` remplit un `Bilan` : terminées (y compris en retard), en retard, refusées, temps moyen (fin − arrivée), distance totale, pannes, score.
- Score : `10 × à l'heure + 3 × en retard − 50 × erreurs − 20 × pannes` (constantes en haut de `stats.c`).
- `stats_afficher_rapport` : la **dernière** ligne est toujours la ligne `SCORE;...`.
- `stats_evenement` : mémorise le dernier message (affiché sous la carte) et l'écrit dans `journal.txt`.

**Modifications possibles.**
- *Nouvelle statistique : nombre d'express en retard* : ajouter `int express_en_retard;` dans `Bilan` (`stats.h`), l'initialiser à 0 dans `stats_calculer`, le compter dans `stats_compter_commandes` (`if (c->etat == COMMANDE_EN_RETARD && c->priorite == PRIORITE_EXPRESS)`), puis l'afficher dans `stats_afficher_rapport`, **avant** la ligne SCORE.
- *Distance moyenne par robot* : `b.distance_totale / e->nb_robots` dans le rapport.
- *Changer le barème* : les `#define POINTS_...` en haut de `stats.c`.

`stats_case_plus_embouteillee(e, &position)` parcourt `e->attentes` et renvoie le maximum (niveau 3) : utilisée par le rapport (ligne « Plus gros bouchon ») et par l'affichage (pour les 3 niveaux de couleur).

---

## `historique`

**Rôle.** Garder les `TAILLE_HISTORIQUE` (300) derniers ticks dans une liste doublement chaînée.

**Fonctions principales.** `prendre_photo` alloue un `InstantHistorique` (deux tableaux de `nb_robots` cases : positions et états). `historique_enregistrer` ajoute en fin et supprime la tête au-delà de 300. `historique_vider` libère tout.

**Pièges.** Chaque photo contient deux tableaux alloués : on ne peut pas utiliser `liste_double_vider(l, 1)`, car un simple `free` laisserait fuir les tableaux. D'où `liberer_photo`.

**Modifications possibles.**
- *Garder 1000 ticks* : `TAILLE_HISTORIQUE`.
- *Mémoriser aussi la batterie* : ajouter un tableau `int *batteries` dans `InstantHistorique`, l'allouer et le remplir dans `prendre_photo`, le libérer dans `liberer_photo`.

---

## `affichage` et `interaction`

**Rôle.** `affichage` dessine l'écran avec des séquences ANSI (`\033[H\033[2J` efface l'écran ; `\033[1;30;42m` = texte noir sur fond vert). `interaction` lit les commandes avec `fgets`.

**Fonctions principales.**
- `affichage_ecran(e, instant, en_historique)` : la grille dessinée à partir d'une **photo de l'historique**, ce qui permet de revoir le passé avec le même code. Chaque case fait 2 caractères ; un robot est affiché par son numéro, sur un fond qui dépend de son état (`couleur_robot`).
- `affichage_robot` / `affichage_commande` : détails pour `r <id>` et `o <id>`.
- `interaction_avant_tick` : en mode continu, affiche, attend (`attendre_ms` avec `clock()`) et passe ; sinon affiche l'invite et traite les saisies (un `switch` sur la première lettre lue par `sscanf(ligne, " %c %31s", ...)`) jusqu'à Entrée, `c` ou `q`.
- `reculer` / `avancer` : déplacent `e->curseur_historique` dans la liste double (`precedent` / `suivant`). Piège : `suivant` peut valoir `NULL` quand l'historique ne contient qu'une photo (tick 0) ; `avancer` revient alors au présent.
- Murs : `afficher_brique` dessine des briques grises (le rouge est réservé aux robots en panne).
- Carte des bouchons (niveau 3) : la touche `e` inverse `e->afficher_bouchons`. `couleur_fleche` colore alors chaque flèche selon `e->attentes[y][x]` comparé au maximum : jusqu'au tiers = jaune clair, jusqu'aux deux tiers = jaune foncé, au-delà = rouge.

**Modifications possibles.**
- *Nouvelle commande `s` qui affiche le stock d'un produit* : ajouter un `case 's':` dans le `switch` de `interaction_avant_tick`. Utiliser `lecture_chercher_produit(e, argument)` et afficher `p->stock` et `p->stock_reserve` (ajouter `#include "lecture.h"`).
- *Afficher la batterie en rouge sous 20 %* : dans `afficher_robots`, choisir la couleur selon `r->batterie < 200`.
- *Changer le nombre de ticks du mode continu* : `TICKS_CONTINU`.

---

## `main.c`

**Rôle.** `srand(GRAINE)` une seule fois, lecture (code de retour 1 si le scénario est invalide), boucle `while (!simulation_terminee(&e))`, rapport, libération. En mode `AFFICHAGE 0`, `interaction_avant_tick` n'est jamais appelée.

---

## `generateur/generateur.c`

**Rôle.** Programme séparé qui écrit un scénario valide (paramètres en `#define` en haut du fichier).

**Fonctionnement.**
- Carte : murs partout, puis couloirs et colonne de retour, puis une colonne intérieure sur trois en allée `v`. `carte_corriger_etageres` transforme en mur toute étagère qui ne touche pas exactement une allée. Les stations P sont placées en bas (accès par le couloir bas) et les C à gauche (accès par la colonne de retour).
- Produits sur des étagères tirées au hasard ; robots sur des cases de circulation distinctes (marquées `'R'` pendant le tirage) ; commandes à ticks croissants avec des produits distincts.

**Modifications possibles.**
- *Plus de stations de charge* : `NB_STATIONS_C`.
- *Plus d'express* : remplacer `<= 20` dans `commandes_ecrire`.
- *Lancer* : `make scenario`.

---

## `tests/tests.c`

Une fonction `verifier(condition, nom, &nb_echecs)` par contrôle. Les tests couvrent les 5 structures, la lecture des 4 scénarios valides et des 6 invalides, le trajet de R02 (13 déplacements), les tournées (fragile en dernier, ou reporté) et le vérificateur. Pour ajouter un test, écrire une fonction `tester_xxx` et l'appeler dans `main`.
