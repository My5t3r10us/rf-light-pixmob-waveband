# Matériel et câblage

## Composants

| Élément | Référence | Remarques |
|---|---|---|
| Microcontrôleur | Seeed Studio XIAO ESP32-C3 | RISC-V, 160 MHz, USB-C natif |
| Radio | Module CC1101 | Transceiver sub-GHz, **3,3 V strict** |
| Antenne | SMA 868 MHz | À visser **avant** toute mise sous tension |
| Cible | Bracelet PixMob « Cement V1.1r3 » | Récepteur CMT2210LH, OOK |

Le CC1101 est un composant **3,3 V**. L'alimenter en 5 V le détruit. La
pastille `5V` du XIAO est voisine de `3V3` : vérifier ce fil en priorité.

## Brochage

| Signal CC1101 | Pastille XIAO | GPIO | Rôle |
|---|---|---|---|
| VCC | `3V3` | — | alimentation |
| GND | `GND` | — | masse commune |
| SCK | `D8` | 8 | horloge SPI |
| MISO / SO | `D2` | **4** | données CC1101 → ESP32 |
| MOSI / SI | `D10` | 10 | données ESP32 → CC1101 |
| CSN | `D7` | 20 | sélection de puce (actif bas) |
| GDO0 | `D6` | 21 | **données OOK en émission** |
| GDO2 | non connecté | — | inutilisé |

### Plan de la carte, USB vers le haut

```
                    USB-C
             ┌───────▀▀▀───────┐
     D0/A0 ──┤ o             o ├── 5V      ⚠ NE RIEN BRANCHER
     D1/A1 ──┤ o             o ├── GND     ← GND du CC1101
  →  D2/A2 ──┤ o             o ├── 3V3     ← VCC du CC1101
     D3/A3 ──┤ o             o ├── D10  →  MOSI
     D4    ──┤ o             o ├── D9      ⚠ DOIT RESTER LIBRE
     D5    ──┤ o             o ├── D8   →  SCK
  →  D6    ──┤ o             o ├── D7   →  CSN
             └─────────────────┘
```

Les pastilles sont sérigraphiées **au dos** de la carte.

## Piège n°1 : les broches de démarrage (strapping pins)

Sur ESP32-C3, **GPIO 2, GPIO 8 et GPIO 9** sont des broches de démarrage : leur
niveau est échantillonné au moment du reset et détermine le mode de démarrage.

`GPIO 9` est la plus dangereuse — c'est physiquement celle du **bouton BOOT** :

| GPIO 9 au reset | Conséquence |
|---|---|
| Haut (état normal) | Démarrage sur la flash, le programme s'exécute |
| **Bas** | **Mode téléchargement : rien ne s'exécute, carte muette** |

Or le brochage SPI « officiel » du XIAO place MISO sur `D9` = GPIO 9. Comme
MISO est une **entrée** dont le niveau est imposé par le CC1101, le module peut
maintenir « BOOT enfoncé » à chaque reset et empêcher le firmware de démarrer.

**MISO a donc été déporté sur `D2` (GPIO 4).** L'ESP32-C3 route le SPI par sa
matrice de GPIO : aucune broche n'est imposée par le matériel.

`GPIO 8` (SCK) reste acceptable car c'est une **sortie** pilotée par l'ESP32 :
rien d'extérieur ne peut la forcer au niveau bas.

## Piège n°2 : les soudures

Les barrettes du XIAO sont livrées **non soudées**. Sans soudure, un fil posé
contre une pastille forme un contact intermittent : suffisant pour laisser
passer le 3,3 V et la masse (du continu), mais pas un signal SPI à **4 MHz**.

Symptôme caractéristique : le module s'alimente et signale « prêt », mais les
registres renvoient n'importe quoi. Et surtout, **les symptômes changent entre
deux essais identiques** — signe qu'aucune mesure n'est reproductible.

Règle : sur un montage non soudé, ne rien conclure d'un test.

## Piège n°3 : la longueur des fils

La bibliothèque impose une horloge SPI de **4 MHz** (`SPISettings(4000000,
MSBFIRST, SPI_MODE0)`, non configurable). Des fils Dupont de plus de 10 cm
suffisent à dégrader les fronts d'horloge.

## Sécurité

- **Toujours visser l'antenne avant d'émettre.** Un étage de puissance qui
  émet à vide se renvoie son énergie par désadaptation d'impédance.
- La puissance par défaut est de **0 dBm (1 mW)**, largement suffisante à
  quelques dizaines de centimètres. Plage du CC1101 : −30 à +12 dBm.
- La bande 868 MHz européenne impose un rapport cyclique limité (typiquement
  1 % selon la sous-bande). Nos rafales de quelques secondes restent
  anecdotiques, mais éviter de laisser tourner la boucle des heures.
