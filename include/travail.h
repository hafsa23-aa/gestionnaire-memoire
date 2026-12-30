#ifndef TRAVAIL_H
#define TRAVAIL_H

#include <sys/types.h>

#define MAX_TRAVAUX 100

typedef enum { EN_ATTENTE, ACTIF, TERMINE } Etat;

typedef struct {
    /* lu dans le fichier de donnees */
    char nom[16];
    int memoire; /* besoin estime en Mio */
    int duree;   /* duree estimee en secondes */

    /* rempli pendant l'execution */
    Etat etat;
    pid_t pid;
    double debut; /* en secondes depuis le lancement du gestionnaire */
    double fin;
} Travail;

/* Remplit le tableau et retourne le nombre de travaux, ou -1 si erreur */
int lire_travaux(const char *chemin, Travail travaux[], int max);

/* Execute les travaux en FCFS strict ; retourne 0, ou -1 si erreur */
int executer_fcfs(Travail travaux[], int n, int budget);

#endif
