# rf-light

Pilotage par radio d'un bracelet LED **PixMob « Cement V1.1r3 »** depuis un
**Seeed XIAO ESP32-C3** équipé d'un transceiver **CC1101**.

Ces bracelets, distribués lors de concerts, sont pilotés par l'organisateur en
**OOK sub-GHz**. Ce projet les réveille et leur envoie des effets colorés
depuis un microcontrôleur, pour leur donner une seconde vie.

**État : fonctionnel.** Le bracelet s'allume et joue les effets transmis.

## Matériel

| Élément | Référence |
|---|---|
| Microcontrôleur | Seeed Studio XIAO ESP32-C3 |
| Radio | Module CC1101 + antenne SMA 868 MHz |
| Cible | Bracelet PixMob « Cement V1.1r3 » (récepteur CMT2210LH) |

### Brochage

| Signal CC1101 | Pastille XIAO | GPIO |
|---|---|---|
| VCC / GND | `3V3` / `GND` | — |
| SCK | `D8` | 8 |
| MISO | `D2` | **4** |
| MOSI | `D10` | 10 |
| CSN | `D7` | 20 |
| GDO0 | `D6` | 21 |

> ⚠️ **`D9` (GPIO 9) doit rester libre.** C'est la broche de démarrage BOOT de
> l'ESP32-C3 : y brancher MISO — pourtant le brochage SPI « officiel » du XIAO —
> fait démarrer la carte en mode téléchargement, et plus rien ne s'exécute.
> C'est pourquoi MISO est déporté sur `D2`.

## Utilisation

```bash
pio run -t upload -t monitor
```

Antenne SMA vissée, bracelet à 20-30 cm. Le firmware vérifie le CC1101,
réveille le bracelet pendant 10 s (aucune LED ne s'allume, c'est normal), puis
enchaîne les effets.

## Le protocole en trois lignes

- **868 MHz** (modèle EU ; 915 MHz aux USA, codes interchangeables)
- **OOK**, unité de temps **510 µs**, trames de 90 unités (**45,9 ms**)
- Un réveil préalable est **obligatoire**, et un effet doit être répété
  **~72 fois (3,6 s)** pour être pris en compte

## Organisation

```
captures/868Mhz/*.sub  ──[ tools/gen_trames.py ]──>  include/pixmob_trames.h
                                                              │
                                                       src/main.cpp
```

`include/pixmob_trames.h` est **généré** : modifier `captures/`, puis relancer
`python tools/gen_trames.py`.

## Documentation

Le contexte complet est dans [`docs/`](docs/README.md) — matériel, protocole,
environnement, architecture, et un [journal de
débogage](docs/04-journal-debogage.md) détaillant les pannes rencontrées et la
méthode qui en découle.

## Crédits

Les trames proviennent du travail de rétro-ingénierie de la communauté :
[danielweidman/pixmob-ir-reverse-engineering](https://github.com/danielweidman/pixmob-ir-reverse-engineering)
(dossier `rf/edited_rf_captures/868Mhz`).
