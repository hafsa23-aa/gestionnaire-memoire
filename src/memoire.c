#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "travail.h"

void travail_fils(int reel, int duree)
{
    struct timespec fin;
    clock_gettime(CLOCK_MONOTONIC, &fin);
    fin.tv_sec += duree; /* le temps d'allocation est compris dans la duree */

    size_t taille = (size_t)reel * 1024 * 1024;
    volatile char *bloc = malloc(taille);
    if (bloc == NULL)
        _exit(EXIT_FAILURE);

    /* malloc ne suffit pas : on ecrit dans chaque page pour que le noyau
     * l'attribue reellement au processus */
    long page = sysconf(_SC_PAGESIZE);
    for (size_t i = 0; i < taille; i += (size_t)page)
        bloc[i] = 1;

    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &fin, NULL) == EINTR)
        ;
    _exit(EXIT_SUCCESS);
}

long lire_rss_mio(pid_t pid)
{
    char chemin[64], ligne[128];
    snprintf(chemin, sizeof chemin, "/proc/%d/status", (int)pid);

    FILE *f = fopen(chemin, "r");
    if (f == NULL)
        return -1;

    long ko = -1;
    while (fgets(ligne, sizeof ligne, f) != NULL) {
        if (sscanf(ligne, "VmRSS: %ld", &ko) == 1)
            break;
    }
    fclose(f);

    return ko < 0 ? -1 : ko / 1024;
}
