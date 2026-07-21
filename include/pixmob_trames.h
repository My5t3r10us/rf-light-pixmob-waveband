// ============================================================================
//  pixmob_trames.h - Trames OOK pour bracelets PixMob (bande 868 MHz, EU/UK)
// ============================================================================
//
//  FICHIER GENERE AUTOMATIQUEMENT - ne pas editer a la main.
//
//  Source : https://github.com/danielweidman/pixmob-ir-reverse-engineering
//           dossier rf/edited_rf_captures/868Mhz (captures Flipper Zero)
//
//  Convention, identique au format .sub du Flipper Zero :
//    valeur POSITIVE  = porteuse EMISE   pendant N microsecondes
//    valeur NEGATIVE  = porteuse COUPEE  pendant N microsecondes
//  Toutes les durees sont des multiples de 510 us (l'unite de temps du
//  protocole PixMob). C'est de l'OOK : On-Off Keying, soit 'porteuse
//  presente = 1, porteuse absente = 0'.
// ============================================================================

#ifndef PIXMOB_TRAMES_H
#define PIXMOB_TRAMES_H

#include <Arduino.h>

// Unite de temps elementaire du protocole, en microsecondes.
static const uint16_t PIXMOB_UNITE_US = 510;

// Silence a respecter entre deux repetitions d'une meme trame.
// Valeur relevee dans les captures 'withrepeats' du depot.
static const uint16_t PIXMOB_PAUSE_US = 4500;

// reveil (n'allume rien)  (nothing.sub) - 57 durees, 45.9 ms
static const int16_t TRAME_REVEIL[] = {
    510,  -510,   510,  -510,   510,  -510,   510,  -510,   510,  -510,
    510,  -510,   510,  -510,   510, -1020,   510,  -510,   510,  -510,
    510,  -510,  1020,  -510,   510, -2040,   510, -1020,   510, -2040,
    510, -1020,   510, -2040,   510, -1020,   510, -2040,   510, -1530,
   1020, -1530,   510, -1530,  1020,  -510,  1020,  -510,   510, -2040,
    510, -2040,   510,  -510,   510, -1020,   510,
};

// blanc, fondu  (rand_white_fade.sub) - 63 durees, 45.9 ms
static const int16_t TRAME_BLANC_FADE[] = {
    510,  -510,   510,  -510,   510,  -510,   510,  -510,   510,  -510,
    510,  -510,   510,  -510,   510, -1020,   510,  -510,  1020, -1020,
    510,  -510,  1020, -2040,   510, -1020,   510,  -510,  1020,  -510,
    510,  -510,  1020,  -510,  1020,  -510,   510,  -510,  1020,  -510,
   1020,  -510,   510,  -510,  1020, -1530,   510, -1020,  1020, -1530,
    510, -1020,  1020, -2040,   510, -1020,   510,  -510,   510,  -510,
   1020,  -510,   510,
};

// rouge, fondu  (rand_red_fade.sub) - 57 durees, 45.9 ms
static const int16_t TRAME_ROUGE_FADE[] = {
    510,  -510,   510,  -510,   510,  -510,   510,  -510,   510,  -510,
    510,  -510,   510,  -510,   510, -1020,  1020,  -510,   510, -1020,
    510, -1020,   510, -2040,   510, -1020,   510, -2040,   510, -1020,
    510,  -510,  1020,  -510,   510,  -510,  1020, -2040,   510, -1020,
    510, -1530,   510, -1020,  1020, -1530,   510, -1020,  1020, -2040,
    510, -1530,  1020, -1020,   510,  -510,   510,
};

// turquoise, clignotant  (rand_turq_blink.sub) - 59 durees, 45.9 ms
static const int16_t TRAME_TURQ_BLINK[] = {
    510,  -510,   510,  -510,   510,  -510,   510,  -510,   510,  -510,
    510,  -510,   510,  -510,   510, -1020,   510, -1020,  1020,  -510,
   1020,  -510,   510, -2040,   510, -1020,   510,  -510,  1020,  -510,
    510,  -510,  1020, -2040,   510, -1020,   510,  -510,  1020, -1530,
   1020,  -510,  1020,  -510,  1020, -1020,   510, -1020,  1020,  -510,
   1020, -2040,   510, -1020,   510, -1020,   510, -1530,   510,
};

// dore, clignotant  (rand_gold_blink.sub) - 59 durees, 45.9 ms
static const int16_t TRAME_OR_BLINK[] = {
    510,  -510,   510,  -510,   510,  -510,   510,  -510,   510,  -510,
    510,  -510,   510,  -510,   510, -1020,   510,  -510,   510, -2040,
    510,  -510,   510, -2040,   510, -1020,   510, -1020,   510, -1530,
   1020,  -510,  1020,  -510,   510,  -510,  1020, -2040,   510, -1530,
   1020, -1020,   510, -1530,  1020,  -510,   510,  -510,   510,  -510,
    510, -2040,   510, -1530,   510, -1020,   510, -1020,   510,
};

// bordeaux, fondu entrant  (wine_fade_in.sub) - 57 durees, 45.9 ms
static const int16_t TRAME_BORDEAUX[] = {
    510,  -510,   510,  -510,   510,  -510,   510,  -510,   510,  -510,
    510,  -510,   510,  -510,   510, -1020,  1020,  -510,   510, -1020,
   1020,  -510,   510, -2040,   510, -1020,   510, -2040,   510, -1020,
    510,  -510,  1020,  -510,   510,  -510,  1020, -2040,   510, -1020,
    510, -1530,  1020, -1530,   510, -1530,   510,  -510,  1020, -2040,
    510, -1020,   510,  -510,   510, -2040,   510,
};

// Une entree par effet, pour pouvoir les enchainer dans une boucle.
struct TrameePixMob {
  const char    *nom;       // libelle affiche sur le moniteur serie
  const int16_t *durees;    // pointeur vers le tableau de durees
  uint16_t       taille;    // nombre de durees dans ce tableau
};

static const TrameePixMob PIXMOB_EFFETS[] = {
  { "blanc, fondu", TRAME_BLANC_FADE, sizeof(TRAME_BLANC_FADE) / sizeof(TRAME_BLANC_FADE[0]) },
  { "rouge, fondu", TRAME_ROUGE_FADE, sizeof(TRAME_ROUGE_FADE) / sizeof(TRAME_ROUGE_FADE[0]) },
  { "turquoise, clignotant", TRAME_TURQ_BLINK, sizeof(TRAME_TURQ_BLINK) / sizeof(TRAME_TURQ_BLINK[0]) },
  { "dore, clignotant", TRAME_OR_BLINK, sizeof(TRAME_OR_BLINK) / sizeof(TRAME_OR_BLINK[0]) },
  { "bordeaux, fondu entrant", TRAME_BORDEAUX, sizeof(TRAME_BORDEAUX) / sizeof(TRAME_BORDEAUX[0]) },
};

static const uint8_t PIXMOB_NB_EFFETS = sizeof(PIXMOB_EFFETS) / sizeof(PIXMOB_EFFETS[0]);

static const uint16_t TRAME_REVEIL_TAILLE = sizeof(TRAME_REVEIL) / sizeof(TRAME_REVEIL[0]);

#endif // PIXMOB_TRAMES_H
