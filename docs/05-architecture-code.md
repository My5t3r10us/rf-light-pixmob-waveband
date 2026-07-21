# Architecture du code

## Arborescence

```
rf-light/
├── CLAUDE.md                  instructions pour l'assistant IA
├── platformio.ini             configuration de compilation et du moniteur
├── docs/                      cette documentation
├── captures/868Mhz/           captures Flipper Zero brutes (.sub)
├── tools/
│   ├── gen_trames.py          captures  ->  include/pixmob_trames.h
│   └── analyse_captures.py    révèle la structure des émissions réelles
├── include/
│   └── pixmob_trames.h        GÉNÉRÉ — ne pas éditer à la main
└── src/
    └── main.cpp               le firmware
```

## Chaîne de génération des trames

```
captures/868Mhz/*.sub  ──[ tools/gen_trames.py ]──>  include/pixmob_trames.h
```

Pour **ajouter un effet** :

1. Déposer le `.sub` dans `captures/868Mhz/`
2. Ajouter une ligne dans la liste `EFFETS` de `tools/gen_trames.py`
3. `python tools/gen_trames.py`
4. Recompiler

Le script **valide** au passage : durées multiples de 510 µs, alternance
stricte émission/silence, pas de durée nulle. Il affiche la longueur de chaque
trame — elles doivent toutes faire **45,9 ms**.

> Ne jamais recopier des durées à la main. Transcrire 57 nombres est le moyen
> le plus sûr d'introduire une erreur invisible.

## `src/main.cpp`

### Constantes de réglage (en tête de fichier)

| Constante | Valeur | Rôle |
|---|---|---|
| `FREQUENCE_EU` | `868.0f` | bande européenne, celle de notre bracelet |
| `FREQUENCE_US` | `915.0f` | bande américaine |
| `ALTERNER_FREQUENCES` | `false` | à remettre à `true` pour un bracelet d'origine inconnue |
| `PUISSANCE_DBM` | `0` | 1 mW ; monter à 10 si rien ne réagit à distance |
| `REPETITIONS_EFFET` | `72` | **critique** — aligné sur les captures de référence |
| `PAIRES_ALTERNEES` | `30` | pour le mode effet/`nothing` alterné |
| `DUREE_REVEIL_MS` | `10000` | monter à 30000 après une longue inactivité |

### Fonctions

| Fonction | Rôle |
|---|---|
| `cc1101Valide()` | détection stricte : identité **et** écriture-relecture |
| `configurerEmission(mhz)` | passe la radio en OOK série asynchrone |
| `envoyerTrame(durees, taille)` | **le cœur** : pilote GDO0 impulsion par impulsion |
| `emettreRafale(...)` | répète une trame N fois |
| `emettreAlterne(...)` | alterne effet / `nothing` |
| `reveiller()` | répète `nothing` pendant `DUREE_REVEIL_MS` |

### Configuration radio : la séquence exacte

L'ordre des appels compte.

```cpp
ELECHOUSE_cc1101.setCCMode(false);   // mode série asynchrone (PKTCTRL0 = 0x32)
ELECHOUSE_cc1101.setModulation(2);   // 2 = ASK/OOK (MDMCFG2, FREND0 = 0x11)
ELECHOUSE_cc1101.setMHZ(mhz);        // fréquence PUIS recalibration
ELECHOUSE_cc1101.setPA(PUISSANCE_DBM); // APRÈS setMHZ : la table dépend de la bande
pinMode(PIN_GDO0, OUTPUT);           // ← l'oubli classique
digitalWrite(PIN_GDO0, LOW);
```

Trois points à comprendre :

**`setCCMode(false)`** bascule la puce en mode **série asynchrone** : elle cesse
de gérer préambule, adresse et CRC, et se contente de recopier sur la porteuse
le niveau logique présent sur GDO0. C'est ce qui nous laisse dessiner nos
impulsions.

**`pinMode(PIN_GDO0, OUTPUT)`** est indispensable. À la détection, `setGDO0()`
avait configuré la broche en **entrée** (utile en réception). C'est l'oubli qui
produit un montage « qui détecte bien mais n'émet rien ».

**En OOK, la puissance vit dans `PATABLE[1]`**, pas `PATABLE[0]` — ce dernier
sert au niveau « éteint ». La bibliothèque le gère (`if (modulation == 2)
{ paTable[0] = 0; paTable[1] = a; }`), mais uniquement si `setModulation(2)` a
été appelé **avant** `setPA()`.

### Le générateur d'impulsions

```cpp
uint32_t echeance = micros();
for (...) {
  digitalWrite(PIN_GDO0, (d > 0) ? HIGH : LOW);
  echeance += abs(d);
  while ((int32_t)(micros() - echeance) < 0) { }
}
```

On vise des **échéances absolues** plutôt que d'enchaîner des
`delayMicroseconds()`. Chaque `digitalWrite()` coûte quelques microsecondes ;
en relatif ces retards s'**additionnent** et la trame dérive. En absolu, une
lenteur ponctuelle est rattrapée au pas suivant.

La soustraction sur entiers non signés suivie d'une conversion en signé gère
correctement le débordement de `micros()`, qui repasse à zéro toutes les
~71 minutes.

Entre deux trames, on utilise `delay()` et non une attente active : contrairement
à cette dernière, `delay()` rend la main à FreeRTOS. Monopoliser le processeur
plusieurs dizaines de secondes d'affilée finirait par déclencher le chien de
garde.

## Déroulement à l'exécution

```
setup()
  ├─ port série (attente USB CDC, 3 s max)
  ├─ brochage SPI + Init()
  └─ cc1101Valide()  ──échec──>  arrêt, message répété toutes les 5 s

loop()  (une « passe »)
  ├─ configurerEmission(868 MHz)
  ├─ reveiller()            10 s de `nothing` — aucune LED, c'est normal
  └─ pour chaque effet :
       ├─ 2 s de silence    (le bracelet s'éteint, le changement sera visible)
       ├─ A) effet seul, 72 répétitions
       ├─ 2 s de silence
       └─ B) effet alterné avec `nothing`, 30 paires
```

Les méthodes A et B existent pour **isoler la variable** : si l'une allume le
bracelet et pas l'autre, on sait laquelle compte. Une fois tranché, supprimer
la branche inutile.
