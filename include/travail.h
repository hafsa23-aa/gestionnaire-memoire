#ifndef TRAVAIL_H
#define TRAVAIL_H

#define MAX_TRAVAUX 100

/* Un travail lu dans le fichier de donnees */
typedef struct {
    char nom[16];
    int memoire; /* besoin estime en Mio */
    int duree;   /* duree estimee en secondes */
} Travail;

/* Remplit le tableau et retourne le nombre de travaux, ou -1 si erreur */
int lire_travaux(const char *chemin, Travail travaux[], int max);

#endif
