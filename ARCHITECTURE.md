# Document d'architecture — Simulateur d'entrepôt logistique

Groupe : Mael, Este, Aurélie, Shahan, Thibault

Niveaux réalisés : **niveau 1 et niveau 2 complets**, et deux fonctionnalités du **niveau 3** : affectation au robot qui terminera le plus tôt, carte des bouchons.

---

## 1. Vue d'ensemble

Le programme lit un scénario (4 fichiers), le valide, puis simule l'entrepôt tick par tick. Il s'arrête quand toutes les commandes sont terminées ou refusées, en cas de blocage, ou au bout de `TICKS_MAX` ticks. Il affiche alors un rapport dont la dernière ligne est la ligne `SCORE`.

Toutes les données vivent dans une seule structure `Entrepot`, passée par pointeur à toutes les fonctions : **aucune variable globale**. Tous les paramètres sont des `#define` de `src/config.h` : **aucun argument au lancement**.

Un tick se déroule ainsi (`simulation_tick`, `src/simulation.c`) :

1. **Arrivée des commandes** : celles dont le tick d'arrivée est atteint sont acceptées (stock réservé) ou refusées.
2. **Affectation** : les commandes en attente sont confiées aux robots libres (express d'abord).
3. **Action de chaque robot**, dans l'ordre du fichier : une action sur place (prendre, déposer, recharger) **ou** une *intention* de déplacement vers une case.
4. **Résolution des conflits** entre intentions.
5. **Déplacements** autorisés (batterie, distance, entrée et sortie de station).
6. **Vérificateur**, **historique**, **détection de blocage**.

---

## 2. Modules et dépendances

| Module | Rôle |
|---|---|
| `config.h` | toutes les constantes (scénario, affichage, graine, ticks max, vitesse, raccourcis, tournées, affectation) |
| `types.h` | tous les énumérés et toutes les structures (contrat commun) |
| `liste`, `liste_triee`, `liste_double`, `pile`, `file` | nos structures de données génériques (`void *`) ; `liste` fournit aussi `allouer()`, un `malloc` qui arrête le programme si la mémoire manque |
| `carte` | tableau 2D dynamique, accès aux cases, case de prélèvement, case d'accès, vérification de l'organisation de la carte |
| `lecture` | lecture et validation des 4 fichiers, messages `fichier:ligne: cause` |
| `trajet` | plus court chemin (BFS) sur le graphe orienté des cases |
| `commandes` | arrivée, stock, priorités, affectation, découpage en tournées, dépôts |
| `station` | stations P et C, files d'attente, choix d'une station |
| `batterie` | consommation, recharge, règles de sécurité |
| `simulation` | boucle de tick, décisions des robots, conflits, déplacements, blocage |
| `verificateur` | contrôle indépendant de chaque tick |
| `stats` | bilan, score, rapport, journal, case du plus gros bouchon |
| `historique` | 300 derniers ticks |
| `affichage`, `interaction` | rendu ANSI, commandes au clavier |
| `main.c` | enchaîne lecture, boucle, rapport |

Dépendances entre modules (relevées à partir des `#include`). Tous utilisent `types.h`, `config.h` et les structures de données :

```
carte          : -
trajet         : carte
station        : carte, trajet
batterie       : carte, trajet
lecture        : carte, station, simulation, commandes   (recherche des doublons)
commandes      : station, trajet, stats, batterie
historique     : -
verificateur   : -            (indépendant : ne connaît que types.h)
stats          : -
simulation     : carte, trajet, station, batterie, commandes,
                 verificateur, historique, stats
affichage      : station, stats, commandes
interaction    : affichage, simulation, commandes
main           : lecture, simulation, interaction, stats
```

```
             structures de données (liste, liste_triee, liste_double, pile, file)
                                        │
                            carte ──► trajet ──► station
                              │          │          │
                           lecture    batterie   commandes
                              │          │          │
                              └──────► simulation ◄─┘ ◄── historique, verificateur, stats
                                         │
                                  interaction ◄── affichage
                                         │
                                       main
```

Le **vérificateur** ne dépend d'aucun autre module que `types.h`. Il reçoit la carte (`TYPE_CASE **`) et les positions des robots avant et après le tick, et refait lui-même ses calculs sur les flèches. Il ne peut donc pas « hériter » d'un bug de `simulation`.

---

## 3. Structures de données et rôle de chaque liste

Toutes nos structures stockent des `void *`. Le même code sert pour des robots, des produits, des commandes ou des cases.

| Structure | Module | Utilisée pour |
|---|---|---|
| Liste simple | `liste` | robots (ordre du fichier), catalogue des produits (recherche par référence), stations, toutes les commandes, lignes d'une commande, commandes terminées, **trajet d'un robot** (une `Position *` par case, retirée en tête à chaque pas) |
| Liste triée | `liste_triee` | **commandes à venir** (clé = tick d'arrivée), **commandes express en attente** (clé = échéance), **arrêts d'une tournée** (clé = rang de passage sur le circuit). À clé égale, l'ordre d'arrivée est conservé (déterminisme). |
| Liste double | `liste_double` | **historique** des 300 derniers ticks, parcouru en arrière (`b`) et en avant (`a`) |
| Pile | `pile` | **bac du robot** : une entrée par unité prise ; le dépôt se fait du dessus vers le dessous |
| File | `file` | **file d'attente de chaque station** (3 robots au plus), **commandes standard en attente** |
| Tableau 2D dynamique | `carte` | la carte `TYPE_CASE carte[hauteur][largeur]`, allouée aux dimensions lues ; aussi la table `distance_charge` (voir §7) et le compteur des bouchons `attentes` (voir §11) |

Aucun tableau de taille fixe pour les robots, les produits ou les commandes. Les seuls tableaux de taille fixe sont de petits tampons de texte (identifiants, lignes lues).

Libération : `simulation_liberer` libère tout, y compris après une lecture interrompue par une erreur. Valgrind ne signale aucune fuite, que le scénario soit valide ou non.

---

## 4. Lecture et validation

`lecture_scenario` lit dans l'ordre `carte.txt`, `produits.csv`, `robots.csv` et `commandes.csv` : chaque fichier a besoin des précédents. À la première erreur, un message `fichier:ligne: cause` est écrit sur `stderr` et le programme se termine avec le code 1.

Contrôles effectués :

- **Carte** : dimensions, nombre et longueur des rangées, symboles. Organisation imposée :
  - bord fait de murs et de stations ;
  - couloir haut, couloir bas, colonne de retour et dernière allée avec les bonnes flèches ;
  - chaque colonne intérieure est soit une allée `v` complète, soit faite de `S` et de `#` ;
  - chaque étagère touche exactement une case `v` ;
  - chaque station touche la colonne de retour ou le couloir bas ;
  - au moins une station P et une station C.
- **CSV** : nombre de champs, nombres valides, catégories et types connus, identifiants uniques, positions dans la carte, produit sur une étagère, robot sur une case de circulation libre, batterie entre 0 et 100, références de commande connues, quantités positives.

Les 6 scénarios de `erreurs/` sont refusés, chacun avec le bon fichier et la bonne ligne :

```
e1 carte.txt:3: fleche incoherente en (4,1) : '>' attendu, '<' trouve
e2 commandes.csv:3: reference inconnue 'P0099'
e3 robots.csv:3: ligne mal formee : 5 champs attendus, 4 trouves
e4 produits.csv:4: produit hors etagere : la case (15,6) n'est pas une etagere 'S'
e5 robots.csv:4: robot sur une case interdite ('#') en (14,8)
e6 carte.txt:11: dimensions fausses : 10 rangees annoncees, seulement 9 presentes
```

Énumérés : le C interdit deux valeurs d'énumérés de même nom. Or le sujet utilise `STANDARD` trois fois et `EN_ATTENTE` deux fois. Nous gardons les noms de types du sujet (`TYPE_CASE`, `TYPE_ROBOT`…) et préfixons les valeurs en conflit : `ROBOT_STANDARD`, `PRODUIT_STANDARD`, `PRIORITE_STANDARD`, `COMMANDE_EN_ATTENTE`…

---

## 5. Construction des trajets

**Modèle.** Chaque case de circulation est un sommet d'un graphe orienté. Les voisins d'une case sont :

1. la case indiquée par sa flèche ;
2. sur le couloir haut, la case du dessous si c'est une allée `v` ;
3. la station de destination, si la case courante est sa case d'accès ;
4. depuis une station, sa case d'accès (pour en ressortir).

**Algorithme.** Un parcours en largeur (BFS, `trajet_bfs`) visite les cases par distance croissante. On mémorise pour chaque case celle d'où l'on vient (tableau `parent`), puis on remonte depuis l'arrivée en ajoutant chaque case **en tête** de la liste : le trajet se retrouve dans l'ordre du parcours. Le robot retire la tête de son trajet à chaque pas.

**Règle de base (niveau 1, `RACCOURCIS 0`).** Le voisin n°2 n'est autorisé que pour l'allée qui contient la prochaine destination (`trajet_colonne_autorisee`). Si la destination est à gauche, le BFS trouve donc naturellement le tour complet de l'entrepôt.

**Raccourcis (niveau 2, `RACCOURCIS 1`).** Toutes les allées sont autorisées. Le BFS donne alors le plus court chemin : le robot descend par l'allée qui le mène le plus vite à destination. Par exemple, pour revenir vers une station de la colonne de retour, il descend par la première allée au lieu de faire le grand tour.

**Exemple du sujet.** Le trajet de R02, de (8,1) jusqu'au vase (12,4) puis jusqu'à P2, compte bien **13 déplacements** (vérifié par `make test`).

---

## 6. Circulation, conflits et vérificateur

- Un robot n'entre que dans une case **libre au début du tick**. Les intentions sont calculées sur les positions figées, puis appliquées ensemble : il n'y a jamais d'échange de cases ni de cycle.
- Plusieurs robots visent la même case (`resoudre_conflits`) : passe d'abord celui qui arrive **par un couloir** (couloir haut, couloir bas, colonne de retour), puis celui qui **sort d'une allée**, puis celui qui **sort d'une station**. À égalité, le plus petit identifiant passe.
- Robot lourd : il n'avance que si son dernier déplacement date d'au moins 2 ticks.
- Le vérificateur compte comme erreurs :
  - deux robots sur une même case ;
  - un robot sur un mur ou une étagère ;
  - un déplacement de plus d'une case ;
  - un déplacement contre les flèches ;
  - une entrée dans une case occupée au début du tick.

  Résultat : **0 erreur sur tous les scénarios et toutes les variantes testées.**

---

## 7. Priorités, files d'attente et batterie

**Commandes.**
- Les commandes à venir sont dans une liste triée par tick d'arrivée.
- À l'arrivée, si le stock disponible (`stock - stock_reserve`) ne suffit pas, la commande est **refusée**. Sinon les quantités sont **réservées** : une autre commande ne peut pas compter sur les mêmes unités. Le stock réel diminue à chaque prise.
- Une commande qu'aucun robot de la flotte ne peut transporter (produit plus lourd que 150 kg, ou volumineux sans robot lourd) est aussi refusée.
- Les commandes acceptées vont dans la liste triée des **express** (par échéance) ou dans la **file des standard**.
- Les express sont toujours examinées avant les standard. Une commande qu'aucun robot *libre* ne peut prendre (par exemple un produit volumineux alors que les robots lourds sont occupés) reste en attente **sans bloquer les suivantes**.

**Station P d'une commande.** C'est celle qui a le **moins de commandes affectées non terminées** (à égalité, le plus petit numéro). C'est notre lecture de « la file d'attente la plus courte » : elle répartit la charge entre les stations dès le lancement.

**Files d'attente des stations (3 robots au plus).** Un robot ne peut pas s'arrêter devant une station, car il bloquerait la circulation. Nous appliquons donc les règles suivantes :

- le robot prend place dans la file **une case avant la case d'accès** : l'ordre de la file est l'ordre d'arrivée physique ;
- s'il est **premier de la file** mais que la station est occupée, c'est son tour : il **attend sur cette case**. Le robot présent sort par la case d'accès, qui reste libre, donc il n'y a pas d'interblocage ;
- s'il arrive sur la case d'accès alors que ce n'est **pas son tour**, il quitte la file, continue dans le sens de la flèche et **refait un tour** (règle du sujet).

Ainsi, la file ne contient que des robots présents devant la station. Nos premières versions inscrivaient le robot dans la file dès sa décision, même s'il était loin : la station restait alors vide pendant que le premier de la file faisait un tour ailleurs, et cela provoquait des pannes.

**Batterie** (stockée en dixièmes de %, entier : pas d'erreur d'arrondi).

- Une table `distance_charge[y][x]`, calculée une fois au démarrage, donne pour chaque case la distance jusqu'à la station C la plus proche.
- **Tour de refus** : nombre de cases qu'un robot refusé devant une station C fait pour y revenir (le plus long sur toutes les C). **La marge de sécurité vaut un tour de refus.**
- **Avant une tournée** : la batterie doit couvrir la tournée, plus le retour jusqu'à la station C la plus proche, plus **deux** marges. Sinon le robot va d'abord se recharger (+5 % par tick, jusqu'à 100 %). Si même 100 % ne suffit pas, la tournée est raccourcie (on retire des arrêts, en gardant au moins un).
- **À chaque pas** : si, après ce pas, la batterie ne permettait plus d'atteindre une station C avec **une** marge, le robot part se recharger. On regarde la case **suivante** : sans raccourcis, dépasser la dernière station C de la colonne de retour fait passer la distance de recharge de quelques cases à un tour complet en un seul pas.
- La marge d'urgence (1) est plus petite que la marge d'avant tournée (2). Une tournée acceptée ne déclenche donc pas d'urgence en chemin (sinon : recharge, départ, recharge… sans jamais avancer).
- À 0 % hors d'une station C : panne définitive. Résultat : **0 panne** sur tous les scénarios et toutes les variantes testées.

**Robot sans commande.** Il se gare dans une station C libre s'il y en a une, sinon il suit les flèches sans s'arrêter. Sous 50 % de batterie, il va se recharger. Un robot garé et plein **laisse sa place** dès qu'un autre robot attend devant une station C.

---

## 8. Affectation et tournées

**Affectation (niveau 2).** Une commande est confiée au robot **libre et compatible** dont le trajet BFS jusqu'au premier arrêt (la case de prélèvement la plus proche parmi les lignes) est le plus court. Compatible signifie : chaque produit pèse au plus sa charge maximale, et un produit volumineux exige un robot lourd. Le robot garde la commande jusqu'à ce que toutes ses unités soient déposées, en une ou plusieurs tournées.

**Tournées (niveau 2, `TOURNEES 1`)** — `commandes_planifier_tournee` :

1. On ajoute les lignes **non fragiles** tant que le poids le permet. Une ligne trop lourde est **découpée** : on prend ce qui tient, le reste ira dans une prochaine tournée (plusieurs allers-retours).
2. On ajoute **au plus une unité d'un produit fragile**, à condition qu'elle soit le **dernier arrêt** : ainsi rien n'est posé dessus dans la pile. Sinon elle part dans une autre tournée. Deux unités du même produit fragile ne peuvent pas voyager ensemble, car la seconde serait posée sur la première.
3. Les arrêts sont rangés dans une **liste triée par rang de passage** sur le circuit. Un tour de circuit ne descend qu'une allée ; on regroupe donc les arrêts par allée, dans l'ordre où le robot atteindra le haut de chaque allée (distance BFS jusqu'à `(x, 1)`), puis de haut en bas : `rang = (distance + 1) × hauteur + y`. Si le robot est déjà dans l'allée au-dessus de l'arrêt, `rang = y`.

**Missions simples (niveau 1, `TOURNEES 0`)** : une seule ligne par trajet.

---

## 9. Autres fonctions du niveau 2

- **Historique** : une photo (position et état de chaque robot) est ajoutée en fin de liste double à chaque tick. Au-delà de 300, la plus ancienne (en tête) est supprimée. En pause, `b` et `a` parcourent la liste.
- **Blocage** : si, pendant 20 ticks, aucun robot n'agit (ni déplacement, ni prise, ni dépôt, ni recharge) alors que des missions sont en cours, le programme affiche les robots concernés et s'arrête proprement. Nous comptons aussi les prises, dépôts et recharges comme de l'activité : un robot qui charge 20 ticks n'est pas un blocage.
- **Mode sans affichage** : `AFFICHAGE 0`.
- **Générateur** (`generateur/generateur.c`, paramétré par des `#define`) : il produit une carte valide de la taille voulue (une colonne sur trois est une allée ; une étagère qui toucherait deux allées devient un mur), des produits sur des étagères, des robots sur des cases libres, et des commandes à ticks croissants. `make scenario` génère `scenarios/05_reference` : 41 × 15, 15 robots, 120 produits, 500 commandes.
- **Performance** : `04_grand` (60 × 30, 20 robots, 1000 commandes) tourne en **0,4 s** en mode sans affichage. Les BFS ne sont faits qu'au moment des décisions, pas à chaque tick ; la distance de recharge est précalculée.
- **Déterminisme** : `srand(GRAINE)` est appelé une fois. La simulation n'utilise pas le hasard, les robots sont toujours parcourus dans l'ordre du fichier et les listes triées conservent l'ordre d'arrivée à clé égale. Deux exécutions donnent des sorties et des journaux identiques octet par octet.

---

## 10. Résultats

Mode sans affichage, `GRAINE 42`, `AFFECTATION_RAPIDE 1` sauf mention contraire.

**Effet des raccourcis** (`TOURNEES 1`) :

| Scénario | Sans raccourcis (`RACCOURCIS 0`) | Avec raccourcis (`RACCOURCIS 1`) |
|---|---|---|
| 01_exemple | score 23 — 3 terminées dont 1 en retard — 112 ticks | **score 30** — 3 à l'heure — 112 ticks |
| 02_petit | score 236 — 60 terminées (52 en retard) — 2726 ticks | score 236 — 60 terminées (52 en retard) — 2886 ticks |
| 03_moyen | score 2404 — 491 terminées (358 en retard) — 31 810 ticks | **score 2453** — 491 terminées (351 en retard) — 30 380 ticks |
| 04_grand | score 3507 — **945** terminées (849 en retard) — arrêt à 50 000 ticks | **score 3618** — **968** terminées (866 en retard) — 36 357 ticks |
| 05_reference | score 1568 — 455 terminées (426 en retard) — 47 105 ticks | **score 1596** — 455 terminées (422 en retard) — 39 657 ticks |

Les raccourcis réduisent fortement la durée totale (moins de tours complets), surtout sur les grandes cartes. Sans raccourcis, un tour de refus devant une station C est un tour complet de la carte. Les robots lourds de `04_grand` doivent alors se recharger après chaque arrêt et n'ont pas fini en 50 000 ticks.

**Effet des tournées** (`RACCOURCIS 1`) :

| Scénario | Sans tournées (`TOURNEES 0`) | Avec tournées (`TOURNEES 1`) |
|---|---|---|
| 02_petit | 215 | **236** |
| 03_moyen | 2292 | **2453** |
| 04_grand | 3604 | **3618** |
| 05_reference | 1568 | **1596** |

Les tournées aident surtout sur les petites cartes. Sur `04_grand`, regrouper des arrêts situés dans des allées différentes coûte un tour de circuit par allée, ce qui réduit le gain.

**Effet de l'affectation au robot le plus rapide** (niveau 3, `RACCOURCIS 1`, `TOURNEES 1`) :

| Scénario | Robot le plus proche (`AFFECTATION_RAPIDE 0`) | Robot qui finit le plus tôt (`AFFECTATION_RAPIDE 1`) |
|---|---|---|
| 01_exemple | 30 | 30 |
| 02_petit | 236 | 236 |
| 03_moyen | 2439 | **2453** (+0,6 %) |
| 04_grand | 3583 | **3618** (+1,0 %) |
| 05_reference | 1568 | **1596** (+1,8 %) |

Le gain est faible mais régulier, et 04_grand termine 2 400 ticks plus tôt. Nous avons aussi essayé de laisser une commande attendre un robot rapide occupé plutôt que de la confier à un robot lourd libre : +12 % sur `02_petit` mais −1 % sur `03_moyen` et `04_grand`, pour un total presque identique. Nous avons gardé la version la plus simple.

Sur toutes ces exécutions : **0 erreur du vérificateur, 0 panne**.

---

## 11. Niveau 3

**Affectation au robot qui terminera le plus tôt** (`commandes.c`, `temps_estime`). Pour chaque robot libre et compatible, on estime le temps total de la commande :

```
temps = (trajet jusqu'au premier arrêt + tournées × boucle) × ticks_par_case
        + 2 × unités + recharge manquante
```

- `boucle` = trajet du premier arrêt jusqu'à la station P de la commande ;
- `tournées` = 1 + poids total / charge maximale du robot ;
- `ticks_par_case` = 2 pour un robot lourd, 1 sinon ;
- 2 ticks par unité : 1 pour la prendre, 1 pour la déposer ;
- recharge manquante = (100 % − batterie) / 5 % par tick.

On choisit le plus petit temps. L'estimation est volontairement grossière (elle ignore les files d'attente et les bouchons) : elle sert à départager les robots, pas à prédire l'heure exacte. `AFFECTATION_RAPIDE 0` revient à la règle du niveau 2.

**Carte des bouchons** (`simulation.c`, `affichage.c`, `stats.c`). Un tableau `attentes[y][x]`, alloué avec la carte, compte les ticks où un robot voulait avancer mais a dû attendre sur cette case (case occupée ou priorité perdue). En mode affichage, la touche `e` colore les flèches selon trois niveaux, par rapport à la case la plus embouteillée (jaune clair : jusqu'au tiers du maximum, jaune foncé : jusqu'aux deux tiers, rouge : au-delà). Le rapport final indique la case du plus gros bouchon : sur `04_grand`, la case (2,28), au bas de la colonne de retour, devant les stations, avec 4 389 ticks d'attente.

---

## 12. Choix et limites

- **Une commande, un robot** : un même robot fait toutes les tournées d'une commande. Une commande qui contient un produit volumineux attend donc un robot lourd, même pour ses produits légers. C'est le principal goulot de `03_moyen`, qui n'a qu'un seul robot lourd.
- **Produit fragile = une unité par tournée** : c'est la lecture stricte de « rien au-dessus ». Une lecture plus souple (plusieurs unités du même produit fragile, prises en dernier) améliore le score de 3 à 35 % selon le scénario (essai : `02_petit` passe de 236 à 320), mais nous ne l'avons pas retenue.
- **Beaucoup de commandes en retard** : les scénarios fournis demandent plus que ce que la flotte peut livrer avec ces règles. Chaque changement d'allée coûte un tour de circuit, les robots lourds n'avancent qu'un tick sur deux, et les robots légers (10 kg) ne peuvent pas prendre beaucoup de commandes. L'affectation du niveau 3 ne gagne que 1 à 2 %.
- **Attente devant une station** : le robot premier de la file attend une case avant la station si elle est occupée, et bloque brièvement la circulation derrière lui (au plus le temps d'une recharge, 20 ticks).
- **Robot en panne** : il garde sa commande, qui ne sera jamais terminée. Les marges de batterie rendent ce cas absent des scénarios testés.
- **Interaction** : sans bibliothèque non standard, on ne peut pas interrompre le mode continu au clavier. Il s'arrête de lui-même après `TICKS_CONTINU` ticks.
