# Documentation du projet rf-light

Pilotage par radio d'un bracelet LED **PixMob « Cement V1.1r3 »** récupéré à un
concert, depuis un **XIAO ESP32-C3** équipé d'un module radio **CC1101**.

## État du projet

| Étape | Statut |
|---|---|
| 1. Détection du CC1101 sur le bus SPI | ✅ validée |
| 2. Émission OOK, allumage du bracelet | ✅ validée le 21/07/2026 |
| 3. Décodage de la structure des trames | ⬜ non commencée |

Le système fonctionne : le bracelet s'allume et joue les effets colorés
transmis par radio.

## Les documents

| Fichier | Contenu |
|---|---|
| [01-materiel-cablage.md](01-materiel-cablage.md) | Matériel, brochage, pièges des broches de démarrage |
| [02-protocole-pixmob.md](02-protocole-pixmob.md) | Le protocole radio : fréquence, OOK, trames, réveil |
| [03-environnement-build.md](03-environnement-build.md) | PlatformIO, bibliothèque, moniteur série, USB natif |
| [04-journal-debogage.md](04-journal-debogage.md) | Les pannes rencontrées et comment elles ont été résolues |
| [05-architecture-code.md](05-architecture-code.md) | Organisation des fichiers, rôle de chaque fonction |

## Démarrage rapide

```powershell
pio run -t upload -t monitor
```

Prérequis : **antenne SMA vissée**, bracelet à 20-30 cm, pile chargée.

Le programme vérifie d'abord le CC1101, réveille le bracelet pendant 10 s
(aucune LED ne s'allume, c'est normal), puis enchaîne les effets colorés.

## Source des trames

Les trames proviennent du travail de rétro-ingénierie de la communauté :
<https://github.com/danielweidman/pixmob-ir-reverse-engineering>
(dossier `rf/edited_rf_captures/868Mhz`, captures au format Flipper Zero).
