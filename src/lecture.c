#include <stdio.h>
#include "travail.h"

int lire_travaux(const char *chemin, Travail travaux[], int max)
{
    FILE *f = fopen(chemin, "r");
    if (f == NULL) {
        perror(chemin);
        return -1;
    }

    char ligne[128];
    int n = 0, numero = 0;

    while (fgets(ligne, sizeof ligne, f) != NULL) {
        numero++;

        /* on ignore les commentaires et les lignes vides */
        char premier;
        if (sscanf(ligne, " %c", &premier) != 1 || premier == '#')
            continue;

        if (n == max) {
            fprintf(stderr, "Trop de travaux (maximum %d)\n", max);
            fclose(f);
            return -1;
        }

        Travail *t = &travaux[n];
        int lus = sscanf(ligne, "%15s %d %d %d",
                         t->nom, &t->memoire, &t->duree, &t->reel);

        /* sans 4e colonne, le travail consomme 90 % de son estimation */
        if (lus == 3)
            t->reel = t->memoire * 9 / 10;

        if (lus < 3 || t->memoire <= 0 || t->duree <= 0 || t->reel < 0) {
            fprintf(stderr, "%s : ligne %d invalide\n", chemin, numero);
            fclose(f);
            return -1;
        }
        n++;
    }

    fclose(f);
    return n;
}
