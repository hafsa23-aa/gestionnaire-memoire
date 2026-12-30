#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "travail.h"

#define PERIODE_AFFICHAGE 5.0 /* secondes entre deux lignes MESURE */

static const char *NOMS[] = { "FCFS strict", "SJF strict",
                              "SJF avec depassement" };

static struct timespec depart;

/* temps ecoule depuis le lancement, en secondes */
static double maintenant(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec - depart.tv_sec) + (t.tv_nsec - depart.tv_nsec) / 1e9;
}

static void afficher_liste(const Travail t[], int n, Etat etat)
{
    int vide = 1;
    for (int i = 0; i < n; i++) {
        if (t[i].etat == etat) {
            printf(" %s", t[i].nom);
            vide = 0;
        }
    }
    if (vide)
        printf(" aucun");
}

static void afficher_etat(const Travail t[], int n, int libre)
{
    printf("           actifs :");
    afficher_liste(t, n, ACTIF);
    printf(" | en attente :");
    afficher_liste(t, n, EN_ATTENTE);
    printf(" | libre : %d Mio\n", libre);
}

static void afficher_mesure(const Travail t[], int n, int reserve)
{
    long total = 0;
    printf("[%6.2f s] MESURE", maintenant());
    for (int i = 0; i < n; i++) {
        if (t[i].etat == ACTIF) {
            printf(" %s=%ld", t[i].nom, t[i].rss);
            total += t[i].rss;
        }
    }
    printf(" | mesure : %ld Mio, reserve : %d Mio\n", total, reserve);
}

/* Premier travail en attente selon la politique, parmi ceux qui demandent
 * au plus "limite" Mio. Retourne son indice, ou -1 s'il n'y en a pas. */
static int premier(const Travail t[], int n, Politique p, int limite)
{
    int choix = -1;
    for (int i = 0; i < n; i++) {
        if (t[i].etat != EN_ATTENTE || t[i].memoire > limite)
            continue;
        if (p == FCFS)
            return i;
        /* a duree egale, l'ordre d'arrivee est conserve */
        if (choix < 0 || t[i].duree < t[choix].duree)
            choix = i;
    }
    return choix;
}

/* cree le processus fils qui represente le travail */
static int lancer(Travail *t)
{
    fflush(stdout); /* evite que le fils herite d'un affichage en attente */

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0)
        travail_fils(t->reel, t->duree); /* ne revient jamais */

    t->pid = pid;
    t->etat = ACTIF;
    t->debut = maintenant();
    return 0;
}

/* lance tout ce que la politique et le budget autorisent */
static int admettre(Travail t[], int n, int budget, int *libre, Politique p)
{
    for (;;) {
        /* tete de file, sans regarder la memoire */
        int tete = premier(t, n, p, budget);
        if (tete < 0)
            return 0;

        int choix = tete;
        if (t[tete].memoire > *libre) {
            if (p != SJF_DEPASSEMENT)
                return 0;
            choix = premier(t, n, p, *libre);
            if (choix < 0)
                return 0;
            printf("[%6.2f s] DEPASSEMENT : %s passe devant %s\n",
                   maintenant(), t[choix].nom, t[tete].nom);
        }

        if (lancer(&t[choix]) < 0)
            return -1;
        *libre -= t[choix].memoire;
        printf("[%6.2f s] LANCEMENT %s (pid %d, %d Mio reserves)\n",
               t[choix].debut, t[choix].nom,
               (int)t[choix].pid, t[choix].memoire);
    }
}

/* Mesure les fils actifs. Retourne 1 si un depassement est observe : un
 * processus au-dela de sa reservation, ou le total au-dela du budget.
 * "fautif" recoit l'indice du processus en cause, ou -1. */
static int surveiller(Travail t[], int n, int budget, int *fautif)
{
    long total = 0;
    *fautif = -1;

    for (int i = 0; i < n; i++) {
        if (t[i].etat != ACTIF)
            continue;

        long rss = lire_rss_mio(t[i].pid);
        if (rss >= 0) /* sinon on garde la derniere mesure */
            t[i].rss = rss;
        if (t[i].rss > t[i].pic)
            t[i].pic = t[i].rss;

        total += t[i].rss;
        if (t[i].rss > t[i].memoire)
            *fautif = i;
    }

    return *fautif >= 0 || total > budget;
}

int executer(Travail t[], int n, int budget, Politique politique)
{
    int libre = budget;
    int termines = 0;
    int suspendu = 0;  /* admissions suspendues apres un depassement */
    int change = 1;    /* l'etat doit etre reaffiche */
    double prochaine_mesure = 1.0;

    for (int i = 0; i < n; i++) {
        t[i].etat = EN_ATTENTE;
        t[i].rss = 0;
        t[i].pic = 0;
    }

    printf("Politique : %s\n", NOMS[politique]);
    clock_gettime(CLOCK_MONOTONIC, &depart);

    while (termines < n) {
        if (!suspendu && admettre(t, n, budget, &libre, politique) < 0)
            return -1;

        if (change) {
            int tete = premier(t, n, politique, budget);
            if (tete >= 0 && suspendu)
                printf("[%6.2f s] ADMISSIONS SUSPENDUES : %s attend\n",
                       maintenant(), t[tete].nom);
            else if (tete >= 0)
                printf("[%6.2f s] BLOCAGE %s : besoin %d Mio, libre %d Mio\n",
                       maintenant(), t[tete].nom, t[tete].memoire, libre);
            afficher_etat(t, n, libre);
            change = 0;
        }

        /* recuperation des fils termines, sans bloquer */
        int statut;
        pid_t pid;
        while ((pid = waitpid(-1, &statut, WNOHANG)) > 0) {
            for (int i = 0; i < n; i++) {
                if (t[i].etat != ACTIF || t[i].pid != pid)
                    continue;

                t[i].etat = TERMINE;
                t[i].fin = maintenant();
                libre += t[i].memoire; /* restitution de la reservation */
                termines++;
                change = 1;

                int code = WIFEXITED(statut) ? WEXITSTATUS(statut) : -1;
                printf("[%6.2f s] FIN %s (code %d), %d Mio rendus\n",
                       t[i].fin, t[i].nom, code, t[i].memoire);
            }
        }

        int fautif;
        int depassement = surveiller(t, n, budget, &fautif);
        if (depassement && !suspendu) {
            suspendu = 1;
            if (fautif >= 0)
                printf("[%6.2f s] SUSPENSION : %s utilise %ld Mio pour %d "
                       "reserves, plus de nouvelle admission\n",
                       maintenant(), t[fautif].nom, t[fautif].rss,
                       t[fautif].memoire);
            else
                printf("[%6.2f s] SUSPENSION : memoire mesuree au-dela du "
                       "budget\n", maintenant());
        } else if (!depassement && suspendu) {
            suspendu = 0;
            change = 1;
            printf("[%6.2f s] REPRISE des admissions\n", maintenant());
        }

        if (termines < n && maintenant() >= prochaine_mesure) {
            afficher_mesure(t, n, budget - libre);
            prochaine_mesure += PERIODE_AFFICHAGE;
        }

        struct timespec pause = { 0, 100 * 1000 * 1000 }; /* 100 ms */
        nanosleep(&pause, NULL);
    }

    afficher_etat(t, n, libre);

    /* bilan : tous les travaux arrivent a t = 0, donc attente = debut */
    double somme = 0, total = 0;
    printf("\nBilan %s\n", NOMS[politique]);
    for (int i = 0; i < n; i++) {
        printf("%s : debut %.1f s, fin %.1f s, attente %.1f s, "
               "reserve %d Mio, pic mesure %ld Mio\n",
               t[i].nom, t[i].debut, t[i].fin, t[i].debut,
               t[i].memoire, t[i].pic);
        somme += t[i].debut;
        if (t[i].fin > total)
            total = t[i].fin;
    }
    if (n > 0)
        printf("Attente moyenne : %.1f s\n", somme / n);
    printf("Duree totale : %.1f s\n", total);
    return 0;
}
