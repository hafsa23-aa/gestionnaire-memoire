#!/bin/bash
# Tests du gestionnaire. Usage : bash tests/test.sh (environ 3 minutes)

cd "$(dirname "$0")/.." || exit 1
make -s || exit 1

reussis=0
echecs=0

# verifier "description" commande... : reussi si la commande retourne 0
verifier() {
    local description=$1
    shift
    if "$@"; then
        echo "  OK    $description"
        reussis=$((reussis + 1))
    else
        echo "  ECHEC $description"
        echecs=$((echecs + 1))
    fi
}

# vrai si les deux nombres different de moins de la tolerance
proche() {
    awk -v a="$1" -v b="$2" -v t="$3" \
        'BEGIN { d = a - b; if (d < 0) d = -d; exit !(a != "" && d <= t) }'
}

contient() {
    grep -q -- "$2" <<< "$1"
}

refuse() {
    ! ./gestionnaire "$@" > /dev/null 2>&1
}

# scenario fichier politique attente_attendue duree_attendue
scenario() {
    echo "Scenario : $1 ($2)"
    sortie=$(./gestionnaire "$1" "$2")
    verifier "le programme se termine sans erreur" test $? -eq 0
    attente=$(awk '/^Attente moyenne/ { print $4 }' <<< "$sortie")
    duree=$(awk '/^Duree totale/ { print $4 }' <<< "$sortie")
    verifier "attente moyenne $attente s (attendu $3)" proche "$attente" "$3" 0.8
    verifier "duree totale $duree s (attendu $4)" proche "$duree" "$4" 1.5
}

scenario data/travaux.txt fcfs 10 45
verifier "P3 bloque la file" contient "$sortie" "BLOCAGE P3"

scenario data/travaux.txt sjf 5 40
verifier "P2 bloque la file" contient "$sortie" "BLOCAGE P2"

scenario data/travaux.txt sjf-dep 3 30
verifier "P4 passe devant P2" contient "$sortie" "P4 passe devant P2"

scenario data/depassement.txt fcfs 12 50
verifier "les admissions sont suspendues" contient "$sortie" "SUSPENSION : P1"
verifier "les admissions reprennent" contient "$sortie" "REPRISE"

echo "Cas d'erreur"
verifier "fichier absent refuse" refuse absent.txt fcfs
verifier "ligne invalide refusee" refuse data/invalide.txt fcfs
verifier "travail trop gros refuse" refuse data/trop_gros.txt fcfs
verifier "politique inconnue refusee" refuse data/travaux.txt xyz

echo
echo "Resultat : $reussis reussis, $echecs echecs"
test "$echecs" -eq 0
