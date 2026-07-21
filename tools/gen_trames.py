"""Convertit les captures Flipper Zero (.sub) en un en-tete C++ pour le XIAO.

Usage, depuis la racine du projet :
    python tools/gen_trames.py

Lit  : captures/868Mhz/*.sub
Ecrit: include/pixmob_trames.h  (NE PAS editer ce fichier a la main)

Pour ajouter un effet : deposer son .sub dans captures/868Mhz/, ajouter une
ligne dans EFFETS ci-dessous, relancer le script.
"""
import os

RACINE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(RACINE, "captures", "868Mhz")
OUT = os.path.join(RACINE, "include", "pixmob_trames.h")

# (nom_fichier, identifiant C, libelle affiche)
EFFETS = [
    ("nothing",         "TRAME_REVEIL",      "reveil (n'allume rien)"),
    ("rand_white_fade", "TRAME_BLANC_FADE",  "blanc, fondu"),
    ("rand_red_fade",   "TRAME_ROUGE_FADE",  "rouge, fondu"),
    ("rand_turq_blink", "TRAME_TURQ_BLINK",  "turquoise, clignotant"),
    ("rand_gold_blink", "TRAME_OR_BLINK",    "dore, clignotant"),
    ("wine_fade_in",    "TRAME_BORDEAUX",    "bordeaux, fondu entrant"),
]

UNITE = 510  # microsecondes


def lire_sub(chemin):
    """Retourne la liste des durees signees de la premiere ligne RAW_Data."""
    with open(chemin, "r", encoding="utf-8") as fh:
        for ligne in fh:
            if ligne.startswith("RAW_Data:"):
                return [int(x) for x in ligne.split(":", 1)[1].split()]
    raise ValueError("pas de RAW_Data dans " + chemin)


def verifier(durees, nom):
    """Controles de coherence : sans eux, une capture corrompue passerait."""
    for d in durees:
        if d == 0:
            raise ValueError(nom + " : duree nulle")
        if abs(d) % UNITE != 0 and abs(d) != 4500:
            print("  ! %s : %d n'est pas un multiple de %d" % (nom, d, UNITE))
    # Le signal doit alterner strictement ON / OFF.
    for i in range(len(durees) - 1):
        if (durees[i] > 0) == (durees[i + 1] > 0):
            raise ValueError(nom + " : deux durees de meme signe en position %d" % i)
    if durees[0] < 0:
        raise ValueError(nom + " : commence par un silence")
    if durees[-1] < 0:
        print("  ! %s : se termine par un silence" % nom)


lignes = [
    "// ============================================================================",
    "//  pixmob_trames.h - Trames OOK pour bracelets PixMob (bande 868 MHz, EU/UK)",
    "// ============================================================================",
    "//",
    "//  FICHIER GENERE AUTOMATIQUEMENT - ne pas editer a la main.",
    "//",
    "//  Source : https://github.com/danielweidman/pixmob-ir-reverse-engineering",
    "//           dossier rf/edited_rf_captures/868Mhz (captures Flipper Zero)",
    "//",
    "//  Convention, identique au format .sub du Flipper Zero :",
    "//    valeur POSITIVE  = porteuse EMISE   pendant N microsecondes",
    "//    valeur NEGATIVE  = porteuse COUPEE  pendant N microsecondes",
    "//  Toutes les durees sont des multiples de 510 us (l'unite de temps du",
    "//  protocole PixMob). C'est de l'OOK : On-Off Keying, soit 'porteuse",
    "//  presente = 1, porteuse absente = 0'.",
    "// ============================================================================",
    "",
    "#ifndef PIXMOB_TRAMES_H",
    "#define PIXMOB_TRAMES_H",
    "",
    "#include <Arduino.h>",
    "",
    "// Unite de temps elementaire du protocole, en microsecondes.",
    "static const uint16_t PIXMOB_UNITE_US = %d;" % UNITE,
    "",
    "// Silence a respecter entre deux repetitions d'une meme trame.",
    "// Valeur relevee dans les captures 'withrepeats' du depot.",
    "static const uint16_t PIXMOB_PAUSE_US = 4500;",
    "",
]

for fichier, ident, libelle in EFFETS:
    durees = lire_sub(os.path.join(SRC, fichier + ".sub"))
    verifier(durees, fichier)
    total = sum(abs(d) for d in durees)
    print("%-18s %3d durees, %6.1f ms" % (fichier, len(durees), total / 1000.0))

    lignes.append("// %s  (%s.sub) - %d durees, %.1f ms" % (libelle, fichier, len(durees), total / 1000.0))
    lignes.append("static const int16_t %s[] = {" % ident)
    for i in range(0, len(durees), 10):
        lignes.append("  " + ", ".join("%5d" % d for d in durees[i:i + 10]) + ",")
    lignes.append("};")
    lignes.append("")

# Table recapitulative, pour parcourir les effets en boucle.
lignes += [
    "// Une entree par effet, pour pouvoir les enchainer dans une boucle.",
    "struct TrameePixMob {",
    "  const char    *nom;       // libelle affiche sur le moniteur serie",
    "  const int16_t *durees;    // pointeur vers le tableau de durees",
    "  uint16_t       taille;    // nombre de durees dans ce tableau",
    "};",
    "",
    "static const TrameePixMob PIXMOB_EFFETS[] = {",
]
for fichier, ident, libelle in EFFETS[1:]:      # on exclut le reveil
    lignes.append('  { "%s", %s, sizeof(%s) / sizeof(%s[0]) },' % (libelle, ident, ident, ident))
lignes += [
    "};",
    "",
    "static const uint8_t PIXMOB_NB_EFFETS = sizeof(PIXMOB_EFFETS) / sizeof(PIXMOB_EFFETS[0]);",
    "",
    "static const uint16_t TRAME_REVEIL_TAILLE = sizeof(TRAME_REVEIL) / sizeof(TRAME_REVEIL[0]);",
    "",
    "#endif // PIXMOB_TRAMES_H",
    "",
]

os.makedirs(os.path.dirname(OUT), exist_ok=True)
with open(OUT, "w", encoding="utf-8") as fh:
    fh.write("\n".join(lignes))
print("\n-> ecrit : " + OUT)
