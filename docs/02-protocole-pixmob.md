# Le protocole radio PixMob

Source de vérité : <https://github.com/danielweidman/pixmob-ir-reverse-engineering>
(dossier `rf/`). Ce document résume ce qui a été **vérifié sur notre matériel**.

## Fréquence

| Région | Fréquence | Bracelets |
|---|---|---|
| Europe / UK | **868,000 MHz** | ✅ **notre bracelet** |
| USA | 915 MHz | — |

Les circuits imprimés sont **identiques** d'une région à l'autre : seul le
quartz change. **Les mêmes codes fonctionnent sur les deux bandes.** On peut
donc reprendre n'importe quelle capture 915 MHz et l'émettre en 868.

**Confirmé par test le 21/07/2026** : le firmware alternait 868 et 915 d'une
passe à l'autre ; les effets ne se jouaient qu'aux passes 868.

## Modulation

**OOK** — *On-Off Keying* : la porteuse est présente (1) ou absente (0). C'est
la modulation la plus simple qui soit.

Aucun encodage de canal, aucune structure de paquet gérée par la puce : on
dessine les impulsions nous-mêmes.

## Structure temporelle

- **Unité de temps élémentaire : 510 µs.** Toutes les durées en sont des
  multiples : 510, 1020, 1530, 2040.
- **Une trame fait exactement 90 unités, soit 45,9 ms.** Vérifié sur les six
  captures utilisées — cette régularité parfaite est un bon test d'intégrité
  après toute conversion.
- **Silence entre deux répétitions : 4500 µs.**

Chaque trame commence par un préambule reconnaissable : sept paires
`510 / -510` suivies d'un `510 / -1020`.

Format de représentation, hérité du `.sub` Flipper Zero :

```
valeur POSITIVE  = porteuse ÉMISE   pendant N microsecondes
valeur NÉGATIVE  = porteuse COUPÉE  pendant N microsecondes
```

## Les deux règles qui font tout fonctionner

### 1. Le réveil est obligatoire

Les bracelets s'endorment après quelques minutes d'inactivité et **ignorent
alors tous les codes d'effet**.

La trame `nothing` les réveille **sans allumer aucune LED**. Elle doit être
répétée longuement : 10 s suffisent en général, jusqu'à 30 s après une longue
inactivité.

Ne pas s'inquiéter de l'absence de réaction pendant cette phase : c'est le
comportement attendu.

### 2. Un effet doit être émis longuement

**C'est le point qui bloquait notre émission.** Une trame d'effet envoyée
quelques fois est ignorée. Les captures de référence montrent :

| Capture | Structure réelle |
|---|---|
| `wine_fade_in.sub` (withrepeats) | le même effet **72 fois d'affilée**, soit ≈ 3,6 s |
| `rand_turq_blink_nothing.sub` | alternance stricte **effet, nothing, effet, nothing…** |

Notre firmware envoie donc **72 répétitions** par effet. C'est
`REPETITIONS_EFFET` dans `src/main.cpp`.

L'outil `tools/analyse_captures.py` permet de retrouver cette structure sur
n'importe quelle capture.

## Ce qui reste inconnu

Le contenu des 90 unités de temps n'est **pas décodé**. Le dépôt de référence
évoque une conversion RLE (*run-length encoding*) en binaire, probablement une
couche d'encodage supplémentaire, et sans doute un CRC — rien de tout cela
n'est élucidé.

Conséquence pratique : on ne sait que **rejouer** des trames capturées, pas en
**générer**. Impossible pour l'instant de demander une couleur arbitraire.

C'est le chantier de l'étape 3.

## Effets disponibles

Fichiers présents dans `captures/868Mhz/` et compilés dans
`include/pixmob_trames.h` :

| Fichier | Effet |
|---|---|
| `nothing.sub` | réveil, n'allume rien |
| `rand_white_fade.sub` | blanc, fondu |
| `rand_red_fade.sub` | rouge, fondu |
| `rand_turq_blink.sub` | turquoise, clignotant |
| `rand_gold_blink.sub` | doré, clignotant |
| `wine_fade_in.sub` | bordeaux, fondu entrant |

Le dossier `915Mhz` du dépôt d'origine en contient **beaucoup plus**. Puisque
les codes sont interchangeables entre bandes, on peut y piocher librement.
