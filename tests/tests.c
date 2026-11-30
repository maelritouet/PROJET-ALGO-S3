/*
 * Programme de test (make test).
 * Chaque test affiche OK ou ECHEC ; le programme renvoie 1 si au moins
 * un test a échoué.
 */
#include <stdio.h>
#include <stdlib.h>
#include "../src/liste.h"
#include "../src/liste_triee.h"
#include "../src/liste_double.h"
#include "../src/pile.h"
#include "../src/file.h"
#include "../src/types.h"
#include "../src/lecture.h"
#include "../src/simulation.h"
#include "../src/trajet.h"
#include "../src/station.h"
#include "../src/commandes.h"
#include "../src/verificateur.h"

/*
 * Affiche le résultat d'une vérification et compte les échecs.
 * condition : 1 si le test est réussi, nom : description du test,
 * nb_echecs : compteur à incrémenter en cas d'échec.
 */
static void verifier(int condition, const char *nom, int *nb_echecs)
{
    if (condition) {
        printf("  OK    %s\n", nom);
    } else {
        printf("  ECHEC %s\n", nom);
        (*nb_echecs)++;
    }
}

/* ---------------- Liste simple ---------------- */

static void tester_liste(int *nb_echecs)
{
    Liste l;
    int a = 1, b = 2, c = 3;

    printf("Liste simple\n");
    liste_initialiser(&l);
    verifier(liste_est_vide(&l), "liste vide apres initialisation", nb_echecs);

    liste_ajouter_fin(&l, &a);
    liste_ajouter_fin(&l, &b);
    liste_ajouter_tete(&l, &c);          /* ordre : c, a, b */
    verifier(liste_taille(&l) == 3, "taille 3 apres 3 ajouts", nb_echecs);
    verifier(liste_element(&l, 0) == &c && liste_element(&l, 1) == &a
             && liste_element(&l, 2) == &b, "ordre tete/fin respecte", nb_echecs);
    verifier(liste_element(&l, 5) == NULL, "indice hors liste -> NULL", nb_echecs);
    verifier(liste_contient(&l, &a) && liste_contient(&l, &b),
             "recherche d'un element present", nb_echecs);

    verifier(liste_retirer(&l, &a) == 1, "suppression au milieu", nb_echecs);
    verifier(!liste_contient(&l, &a) && liste_taille(&l) == 2,
             "element supprime absent", nb_echecs);
    verifier(liste_retirer(&l, &a) == 0, "suppression d'un absent -> 0", nb_echecs);
    verifier(liste_retirer_tete(&l) == &c, "retrait en tete", nb_echecs);
    verifier(liste_premier(&l) == &b, "premier element", nb_echecs);

    liste_vider(&l, 0);
    verifier(liste_est_vide(&l) && liste_taille(&l) == 0, "liberation", nb_echecs);
    verifier(liste_retirer_tete(&l) == NULL, "retrait sur liste vide -> NULL", nb_echecs);
}

/* ---------------- Liste triée ---------------- */

static void tester_liste_triee(int *nb_echecs)
{
    ListeTriee l;
    int a = 1, b = 2, c = 3, d = 4;

    printf("Liste triee\n");
    liste_triee_initialiser(&l);
    verifier(liste_triee_est_vide(&l), "liste vide apres initialisation", nb_echecs);

    liste_triee_inserer(&l, 50, &a);
    liste_triee_inserer(&l, 10, &b);
    liste_triee_inserer(&l, 30, &c);
    liste_triee_inserer(&l, 30, &d);     /* même clé que c : doit aller après c */
    verifier(liste_triee_taille(&l) == 4, "taille 4", nb_echecs);
    verifier(liste_triee_premiere_cle(&l) == 10, "plus petite cle en tete", nb_echecs);
    verifier(liste_triee_derniere_cle(&l) == 50, "plus grande cle en fin", nb_echecs);

    verifier(liste_triee_retirer_tete(&l) == &b, "retrait tete = cle 10", nb_echecs);
    verifier(liste_triee_retirer_tete(&l) == &c, "cle egale : ordre d'arrivee (1)", nb_echecs);
    verifier(liste_triee_retirer_tete(&l) == &d, "cle egale : ordre d'arrivee (2)", nb_echecs);

    liste_triee_inserer(&l, 5, &b);
    verifier(liste_triee_retirer(&l, &a) == 1, "suppression d'un element", nb_echecs);
    verifier(liste_triee_retirer(&l, &a) == 0, "suppression d'un absent -> 0", nb_echecs);
    verifier(liste_triee_premier(&l) == &b, "premier apres suppression", nb_echecs);

    liste_triee_vider(&l, 0);
    verifier(liste_triee_est_vide(&l), "liberation", nb_echecs);
}

/* ---------------- Liste double ---------------- */

static void tester_liste_double(int *nb_echecs)
{
    ListeDouble l;
    int a = 1, b = 2, c = 3;
    NoeudDouble *n;

    printf("Liste doublement chainee\n");
    liste_double_initialiser(&l);
    verifier(liste_double_est_vide(&l), "liste vide apres initialisation", nb_echecs);

    liste_double_ajouter_fin(&l, &a);
    liste_double_ajouter_fin(&l, &b);
    liste_double_ajouter_tete(&l, &c);   /* ordre : c, a, b */
    verifier(liste_double_taille(&l) == 3, "taille 3", nb_echecs);

    /* Parcours en avant puis en arrière. */
    n = l.tete;
    verifier(n->donnee == &c && n->suivant->donnee == &a
             && n->suivant->suivant->donnee == &b, "parcours en avant", nb_echecs);
    n = l.queue;
    verifier(n->donnee == &b && n->precedent->donnee == &a
             && n->precedent->precedent->donnee == &c, "parcours en arriere", nb_echecs);

    verifier(liste_double_retirer_tete(&l) == &c, "retrait en tete", nb_echecs);
    verifier(l.tete->precedent == NULL, "nouvelle tete sans precedent", nb_echecs);
    verifier(liste_double_retirer_fin(&l) == &b, "retrait en fin", nb_echecs);
    verifier(l.tete == l.queue && l.tete->donnee == &a, "un seul element restant", nb_echecs);

    liste_double_vider(&l, 0);
    verifier(liste_double_est_vide(&l) && l.queue == NULL, "liberation", nb_echecs);
}

/* ---------------- Pile ---------------- */

static void tester_pile(int *nb_echecs)
{
    Pile p;
    int a = 1, b = 2, c = 3;

    printf("Pile\n");
    pile_initialiser(&p);
    verifier(pile_est_vide(&p), "pile vide apres initialisation", nb_echecs);

    pile_empiler(&p, &a);
    pile_empiler(&p, &b);
    pile_empiler(&p, &c);
    verifier(pile_taille(&p) == 3, "taille 3", nb_echecs);
    verifier(pile_sommet(&p) == &c, "sommet = dernier empile", nb_echecs);
    verifier(pile_depiler(&p) == &c && pile_depiler(&p) == &b,
             "depilement dans l'ordre inverse", nb_echecs);
    pile_vider(&p, 0);
    verifier(pile_est_vide(&p) && pile_depiler(&p) == NULL, "liberation", nb_echecs);
}

/* ---------------- File ---------------- */

static void tester_file(int *nb_echecs)
{
    File f;
    int a = 1, b = 2, c = 3;

    printf("File\n");
    file_initialiser(&f);
    verifier(file_est_vide(&f), "file vide apres initialisation", nb_echecs);

    file_enfiler(&f, &a);
    file_enfiler(&f, &b);
    file_enfiler(&f, &c);
    verifier(file_taille(&f) == 3, "taille 3", nb_echecs);
    verifier(file_premier(&f) == &a, "premier = premier arrive", nb_echecs);
    verifier(file_contient(&f, &b), "recherche", nb_echecs);

    verifier(file_retirer(&f, &c) == 1, "retrait du dernier", nb_echecs);
    file_enfiler(&f, &c);   /* vérifie que la queue a été remise à jour */
    verifier(file_defiler(&f) == &a && file_defiler(&f) == &b
             && file_defiler(&f) == &c, "ordre FIFO apres retrait", nb_echecs);
    verifier(file_defiler(&f) == NULL, "defiler une file vide -> NULL", nb_echecs);

    file_enfiler(&f, &a);
    file_vider(&f, 0);
    verifier(file_est_vide(&f) && f.queue == NULL, "liberation", nb_echecs);
}

/* ---------------- Lecture des fichiers ---------------- */

static void tester_lecture(int *nb_echecs)
{
    const char *valides[4] = {"scenarios/01_exemple", "scenarios/02_petit",
                              "scenarios/03_moyen", "scenarios/04_grand"};
    const char *invalides[6] = {"scenarios/erreurs/e1_fleche_incoherente",
                                "scenarios/erreurs/e2_reference_inconnue",
                                "scenarios/erreurs/e3_ligne_mal_formee",
                                "scenarios/erreurs/e4_produit_hors_etagere",
                                "scenarios/erreurs/e5_robot_sur_mur",
                                "scenarios/erreurs/e6_dimensions_fausses"};
    Entrepot e;
    int i, ok;

    printf("Lecture des fichiers (les messages d'erreur attendus s'affichent)\n");
    for (i = 0; i < 4; i++) {
        ok = lecture_scenario(&e, valides[i]);
        verifier(ok, valides[i], nb_echecs);
        simulation_liberer(&e);
    }
    for (i = 0; i < 6; i++) {
        ok = lecture_scenario(&e, invalides[i]);
        verifier(!ok, invalides[i], nb_echecs);
        simulation_liberer(&e);
    }

    ok = lecture_scenario(&e, "scenarios/01_exemple");
    verifier(ok && e.largeur == 20 && e.hauteur == 9, "dimensions 20 x 9", nb_echecs);
    verifier(liste_taille(&e.robots) == 3 && liste_taille(&e.produits) == 3
             && liste_taille(&e.commandes) == 3, "3 robots, 3 produits, 3 commandes", nb_echecs);
    verifier(liste_taille(&e.stations) == 4, "4 stations (P1, P2, C1, C2)", nb_echecs);
    verifier(lecture_chercher_produit(&e, "P0002") != NULL
             && lecture_chercher_produit(&e, "P0002")->prelevement.x == 12,
             "case de prelevement du vase = allee x=12", nb_echecs);
    simulation_liberer(&e);
}

/* ---------------- Trajets et tournées ---------------- */

static void tester_trajet(int *nb_echecs)
{
    Entrepot e;
    Position depart = {8, 1}, vase = {12, 4}, p2 = {10, 8};
    Liste trajet;
    int total;

    printf("Trajets\n");
    lecture_scenario(&e, "scenarios/01_exemple");
    /* Exemple du sujet : R02 en (8,1) prend le vase en (12,4) puis va en P2. */
    total = trajet_longueur(&e, depart, vase) + trajet_longueur(&e, vase, p2);
    verifier(total == 13, "trajet de R02 de l'enonce : 13 deplacements", nb_echecs);

    liste_initialiser(&trajet);
    trajet_calculer(&e, depart, vase, &trajet);
    verifier(liste_taille(&trajet) == 7, "trajet (8,1) -> (12,4) : 7 cases", nb_echecs);
    verifier(((Position *)liste_premier(&trajet))->x == 9, "premiere case (9,1)", nb_echecs);
    liste_vider(&trajet, 1);

    verifier(trajet_longueur(&e, vase, depart) > 13, "etagere a gauche : il faut faire le tour", nb_echecs);
    simulation_liberer(&e);
}

/*
 * Planifie la tournée de la commande C0001 (P0001x4 en allée x=3, puis
 * P0002x1 = vase fragile en allée x=12) pour le robot "id".
 * Renvoie le robot (sa liste d'arrêts est remplie).
 */
static Robot *planifier_c0001(Entrepot *e, const char *id)
{
    Robot *r = simulation_chercher_robot(e, id);
    Commande *c = commandes_chercher(e, "C0001");

    c->station = station_choisir_preparation(e);
    r->commande = c;
    commandes_planifier_tournee(e, r);
    return r;
}

static void tester_tournee(int *nb_echecs)
{
    Entrepot e;
    Robot *r;
    Arret *premier, *dernier;

    printf("Tournees\n");
    /* R01 en (1,4) : il passera par l'allée 3 puis l'allée 12 -> le vase est
       bien le dernier arrêt, tout tient dans une tournée. */
    lecture_scenario(&e, "scenarios/01_exemple");
    r = planifier_c0001(&e, "R01");
    premier = liste_triee_premier(&r->arrets);
    verifier(liste_triee_taille(&r->arrets) == 2, "R01 : les 2 lignes dans une seule tournee", nb_echecs);
    dernier = r->arrets.tete->suivant != NULL ? r->arrets.tete->suivant->donnee : NULL;
    verifier(premier->produit->categorie == PRODUIT_STANDARD && premier->quantite == 4,
             "R01 : d'abord les 4 boites de vis", nb_echecs);
    verifier(dernier != NULL && dernier->produit->categorie == PRODUIT_FRAGILE,
             "R01 : le produit fragile est le dernier arret", nb_echecs);
    r->commande = NULL;
    simulation_liberer(&e);

    /* R02 en (8,1) : l'allée 12 (vase) arrive AVANT l'allée 3 sur le circuit,
       le vase ne serait pas le dernier : il est reporté à une autre tournée. */
    lecture_scenario(&e, "scenarios/01_exemple");
    r = planifier_c0001(&e, "R02");
    verifier(liste_triee_taille(&r->arrets) == 1, "R02 : fragile pas en dernier -> reporte", nb_echecs);
    verifier(commandes_reste_a_planifier(r->commande), "R02 : il reste le vase a planifier", nb_echecs);
    r->commande = NULL;
    simulation_liberer(&e);
}

/* ---------------- Vérificateur ---------------- */

static void tester_verificateur(int *nb_echecs)
{
    Entrepot e;
    Position avant[2] = {{8, 1}, {3, 3}};
    Position apres[2];

    printf("Verificateur\n");
    lecture_scenario(&e, "scenarios/01_exemple");

    apres[0] = (Position){9, 1};    /* dans le sens de la flèche */
    apres[1] = (Position){3, 4};    /* descente dans l'allée */
    verifier(verificateur_controler(e.carte, e.largeur, e.hauteur, avant, apres, 2, NULL, 0) == 0,
             "deplacements corrects -> 0 erreur", nb_echecs);

    apres[0] = (Position){7, 1};    /* contre la flèche */
    apres[1] = (Position){3, 3};
    verifier(verificateur_controler(e.carte, e.largeur, e.hauteur, avant, apres, 2, NULL, 0) == 1,
             "deplacement contre la fleche -> 1 erreur", nb_echecs);

    apres[0] = (Position){10, 1};   /* deux cases d'un coup */
    verifier(verificateur_controler(e.carte, e.largeur, e.hauteur, avant, apres, 2, NULL, 0) == 1,
             "deplacement de deux cases -> 1 erreur", nb_echecs);

    apres[0] = (Position){3, 3};    /* sur la case de l'autre robot */
    verifier(verificateur_controler(e.carte, e.largeur, e.hauteur, avant, apres, 2, NULL, 0) >= 1,
             "deux robots sur la meme case -> erreur", nb_echecs);

    avant[0] = (Position){12, 1};
    apres[0] = (Position){12, 2};   /* descente depuis le couloir haut */
    apres[1] = (Position){3, 3};
    verifier(verificateur_controler(e.carte, e.largeur, e.hauteur, avant, apres, 2, NULL, 0) == 0,
             "descente du couloir haut dans une allee -> 0 erreur", nb_echecs);

    avant[0] = (Position){10, 7};
    apres[0] = (Position){10, 8};   /* entrée dans P2 depuis sa case d'accès */
    verifier(verificateur_controler(e.carte, e.largeur, e.hauteur, avant, apres, 2, NULL, 0) == 0,
             "entree en station -> 0 erreur", nb_echecs);
    simulation_liberer(&e);
}

int main(void)
{
    int nb_echecs = 0;

    tester_liste(&nb_echecs);
    tester_liste_triee(&nb_echecs);
    tester_liste_double(&nb_echecs);
    tester_pile(&nb_echecs);
    tester_file(&nb_echecs);
    tester_lecture(&nb_echecs);
    tester_trajet(&nb_echecs);
    tester_tournee(&nb_echecs);
    tester_verificateur(&nb_echecs);

    if (nb_echecs == 0) {
        printf("\nTous les tests sont passes.\n");
        return 0;
    }
    printf("\n%d test(s) en echec.\n", nb_echecs);
    return 1;
}
