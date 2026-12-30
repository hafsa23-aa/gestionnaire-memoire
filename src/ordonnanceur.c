#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "travail.h"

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

/* cree le processus fils qui represente le travail */
static int lancer(Travail *t)
{
    fflush(stdout); /* evite que le fils herite d'un affichage en attente */

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        sleep(t->duree); /* le fils simule son travail */
        _exit(EXIT_SUCCESS);
    }

    t->pid = pid;
    t->etat = ACTIF;
    t->debut = maintenant();
    return 0;
}

int executer_fcfs(Travail t[], int n, int budget)
{
    int libre = budget;
    int prochain = 0; /* tete de la file d'attente */
    int termines = 0;

    for (int i = 0; i < n; i++)
        t[i].etat = EN_ATTENTE;

    clock_gettime(CLOCK_MONOTONIC, &depart);

    while (termines < n) {
        /* admission : on lance la tete de file tant qu'elle tient en memoire */
        while (prochain < n && t[prochain].memoire <= libre) {
            if (lancer(&t[prochain]) < 0)
                return -1;
            libre -= t[prochain].memoire;
            printf("[%6.2f s] LANCEMENT %s (pid %d, %d Mio reserves)\n",
                   t[prochain].debut, t[prochain].nom,
                   (int)t[prochain].pid, t[prochain].memoire);
            prochain++;
        }

        if (prochain < n)
            printf("[%6.2f s] BLOCAGE %s : besoin %d Mio, libre %d Mio\n",
                   maintenant(), t[prochain].nom, t[prochain].memoire, libre);

        afficher_etat(t, n, libre);

        /* attente de la fin d'un fils */
        int statut;
        pid_t pid = waitpid(-1, &statut, 0);
        if (pid < 0) {
            perror("waitpid");
            return -1;
        }

        for (int i = 0; i < n; i++) {
            if (t[i].etat == ACTIF && t[i].pid == pid) {
                t[i].etat = TERMINE;
                t[i].fin = maintenant();
                libre += t[i].memoire; /* restitution de la reservation */
                termines++;

                int code = WIFEXITED(statut) ? WEXITSTATUS(statut) : -1;
                printf("[%6.2f s] FIN %s (code %d), %d Mio rendus\n",
                       t[i].fin, t[i].nom, code, t[i].memoire);
            }
        }
    }

    afficher_etat(t, n, libre);

    /* bilan : tous les travaux arrivent a t = 0, donc attente = debut */
    double somme = 0, total = 0;
    printf("\nBilan FCFS strict\n");
    for (int i = 0; i < n; i++) {
        printf("%s : debut %.1f s, fin %.1f s, attente %.1f s\n",
               t[i].nom, t[i].debut, t[i].fin, t[i].debut);
        somme += t[i].debut;
        if (t[i].fin > total)
            total = t[i].fin;
    }
    if (n > 0)
        printf("Attente moyenne : %.1f s\n", somme / n);
    printf("Duree totale : %.1f s\n", total);
    return 0;
}
