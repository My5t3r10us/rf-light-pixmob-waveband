# rf-light — pilotage radio d'un bracelet PixMob

Rétro-ingénierie d'un bracelet LED **PixMob « Cement V1.1r3 »** (récupéré à un
concert) piloté en **OOK sub-GHz** depuis un **XIAO ESP32-C3 + CC1101**.

**État : fonctionnel.** Le bracelet s'allume et joue les effets transmis.

## Attentes de l'utilisateur

- **Répondre en français.**
- Il débute en électronique RF et en C++/Arduino (notions d'ESP32).
  **Commenter le code ligne par ligne** et expliquer les termes techniques.
  Les explications de fond vont **en dehors** du bloc de code.
- Il procède **par étapes validées** sur le matériel réel : ne pas anticiper
  l'étape suivante tant que la précédente n'est pas prouvée. Livrer exactement
  le périmètre demandé.
- **Signaler toute incertitude sur une API en commentaire plutôt que
  d'inventer** un nom de fonction.

## Commandes

```powershell
pio run -t upload -t monitor   # à privilégier : le moniteur s'accroche après le reset
pio device monitor             # moniteur seul (la carte tourne déjà)
pio run -t clean               # purger les artefacts

python tools/gen_trames.py     # captures/*.sub -> include/pixmob_trames.h
python tools/analyse_captures.py   # révèle la structure des émissions réelles
```

## Faits matériels à ne jamais oublier

| | |
|---|---|
| Brochage | SCK=`D8`/GPIO8 · MISO=`D2`/**GPIO4** · MOSI=`D10`/GPIO10 · CSN=`D7`/GPIO20 · GDO0=`D6`/GPIO21 |
| Fréquence | **868 MHz confirmée** (modèle EU). 915 MHz = USA, sans effet ici. |
| Alimentation | CC1101 en **3,3 V strict**. Le 5 V le détruit. |
| Antenne | **Visser la SMA avant toute émission.** |

**`GPIO 9` (`D9`) doit rester libre.** C'est une broche de démarrage — celle du
bouton BOOT. Y brancher MISO fait démarrer la carte en mode téléchargement :
rien ne s'exécute et le moniteur reste totalement muet. Broches de démarrage à
éviter : **GPIO 2, 8, 9**.

## Faits protocolaires à ne jamais oublier

- **OOK**, unité de temps **510 µs**, trames de **90 unités = 45,9 ms**,
  silence inter-trames **4500 µs**.
- **Le réveil est obligatoire** : répéter la trame `nothing` ~10 s. Elle
  n'allume rien — c'est normal, ne pas diagnostiquer une panne.
- **Un effet doit être répété ~72 fois (≈ 3,6 s)** pour être pris en compte.
  Un envoi bref est silencieusement ignoré. C'est `REPETITIONS_EFFET`.
- En émission, **`GDO0` doit être passé en `OUTPUT`** — sinon « ça détecte mais
  ça n'émet rien ».

## Conventions

- **`include/pixmob_trames.h` est généré.** Ne jamais l'éditer à la main :
  modifier `captures/` puis relancer `tools/gen_trames.py`.
- **Lire la source des bibliothèques plutôt que se fier à sa mémoire.** Elles
  sont sur le disque : `.pio/libdeps/seeed_xiao_esp32c3/` pour le CC1101,
  `~/.platformio/packages/framework-arduinoespressif32/cores/esp32/` pour le
  cœur Arduino. Chaque percée de ce projet est venue d'une lecture de source.
- **Ne pas se fier à `getCC1101()`** de la bibliothèque : le test est trop
  laxiste et accepte des valeurs parasites. Utiliser `cc1101Valide()`, qui
  vérifie l'identité **et** une écriture-relecture.
- **Republier l'état en boucle depuis `loop()`**, jamais une seule fois dans
  `setup()` : sur USB natif, `HWCDC` jette ce qu'on écrit tant que l'hôte n'est
  pas détecté connecté.
- **Ne pas choisir de paramètre temporel « au jugé ».** Les captures de
  référence sont dans `captures/` : les mesurer avec
  `tools/analyse_captures.py`.

## Documentation

Le contexte complet est dans [`docs/`](docs/README.md) :
[matériel](docs/01-materiel-cablage.md) ·
[protocole](docs/02-protocole-pixmob.md) ·
[environnement](docs/03-environnement-build.md) ·
[journal de débogage](docs/04-journal-debogage.md) ·
[architecture](docs/05-architecture-code.md)

Source des trames :
<https://github.com/danielweidman/pixmob-ir-reverse-engineering>

## Prochaine étape envisagée

**Décoder** la structure des 90 unités de temps (couleur, animation) au lieu de
se contenter de rejouer des captures. Le dépôt de référence évoque un encodage
RLE, probablement une couche supplémentaire et un CRC — rien n'est élucidé.
