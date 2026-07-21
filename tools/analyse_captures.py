"""Analyse la structure reelle d'une emission PixMob : quelles trames, dans quel ordre.

Usage, depuis la racine du projet :
    python tools/analyse_captures.py

C'est cet outil qui a revele la structure des emissions reelles : un effet
n'est pas envoye une fois, mais repete 72 fois d'affilee (~3,6 s), ou alterne
avec la trame 'nothing'. Voir docs/04-journal-debogage.md.
"""
import os

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(RACINE, "captures", "868Mhz")


def durees(chemin):
    """Concatene toutes les lignes RAW_Data du fichier."""
    out = []
    with open(chemin, "r", encoding="utf-8") as fh:
        for ligne in fh:
            if ligne.startswith("RAW_Data:"):
                out += [int(x) for x in ligne.split(":", 1)[1].split()]
    return out


def decouper(seq, seuil=-3000):
    """Decoupe en trames aux silences longs (le -4500 inter-trames)."""
    trames, courante = [], []
    for d in seq:
        if d <= seuil:
            if courante:
                trames.append(courante)
                courante = []
        else:
            courante.append(d)
    if courante:
        trames.append(courante)
    return trames


# Trames de reference, telles qu'on les emet actuellement.
ref = {}
for nom in ("nothing", "wine_fade_in", "rand_turq_blink"):
    ref[nom] = durees(os.path.join(SRC, nom + ".sub"))

for fichier in ("wr_wine_fade_in_nothing.sub", "wr_rand_turq_blink_nothing.sub", "wr_wine_fade_in.sub"):
    chemin = os.path.join(SRC, fichier)
    if not os.path.exists(chemin):
        continue
    trames = decouper(durees(chemin))
    print("=" * 70)
    print(fichier, "->", len(trames), "trames")

    sequence = []
    for t in trames:
        etiquette = "?%d" % len(t)
        for nom, r in ref.items():
            if t == r:
                etiquette = nom
                break
            # tolerance : meme contenu a la derniere duree pres
            if len(t) == len(r) and t[:-1] == r[:-1]:
                etiquette = nom + "~"
                break
        sequence.append(etiquette)

    # Affichage compact : on regroupe les repetitions consecutives.
    compact, precedent, compte = [], None, 0
    for e in sequence:
        if e == precedent:
            compte += 1
        else:
            if precedent is not None:
                compact.append("%s x%d" % (precedent, compte))
            precedent, compte = e, 1
    compact.append("%s x%d" % (precedent, compte))
    print("  sequence :", "  |  ".join(compact))

    tailles = sorted(set(len(t) for t in trames))
    print("  tailles de trames rencontrees :", tailles)
