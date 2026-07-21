# Journal de débogage

Les pannes traversées, leur cause réelle, et ce qu'elles ont appris. Ce
document existe pour éviter de refaire les mêmes détours.

## 1. Moniteur série totalement muet

**Symptôme** — Téléversement réussi, mais aucun affichage. Pas même le journal
du bootloader ROM. `esptool` se connectait pourtant parfaitement à chaque
essai, *sans jamais qu'on ait à presser le bouton BOOT* — indice qu'on avait
sous-estimé.

**Fausses pistes explorées** — DTR/RTS du moniteur, verrou `connected` de la
classe `HWCDC`, artefact de compilation obsolète. Chacune était plausible et
techniquement réelle, mais aucune n'était la cause.

**Cause réelle** — Double :

1. Les barrettes n'étaient **pas soudées**. Aucune mesure n'était reproductible.
2. Une fois soudé, MISO tenait fermement `GPIO 9` — la broche BOOT — au niveau
   bas pendant le reset, faisant démarrer la puce en **mode téléchargement**.

**Correctif** — Souder, puis déporter MISO de `D9` vers `D2` (GPIO 4).

**Leçon** — Ironie du diagnostic : la soudure a *aggravé* le symptôme, en
rendant fiable un contact qui déclenchait le défaut. Un montage qui « marche
par intermittence » peut cacher un défaut déterministe.

## 2. Registres CC1101 renvoyant `0x0F` partout

**Symptôme** — `PARTNUM=0x0F  VERSION=0x0F`. Deux registres à des adresses
différentes renvoyaient la même valeur.

**Diagnostic** — Une valeur identique quelle que soit l'adresse signifie que
**l'octet d'adresse n'atteint pas la puce**. Elle décode toujours la même chose
et répond toujours pareil.

**Cause** — Contacts non soudés, encore : suffisants pour l'alimentation, pas
pour du SPI à 4 MHz.

**Outil créé** — Le **test d'écriture-relecture** : écrire deux motifs
différents (`0xA5`, `0x5A`) dans deux registres différents (`SYNC1`, `SYNC0`),
puis les relire. C'est la seule preuve que MOSI achemine adresse *et* donnée,
que la puce décode l'adresse, et que MISO ramène le contenu.

## 3. `getCC1101()` annonçait un faux positif

**Symptôme** — Le firmware affichait « CC1101 détecté » alors que les registres
valaient `0x0F`.

**Cause** — La fonction de la bibliothèque est trop laxiste :

```cpp
bool SmartRC_CC1101::getCC1101(void) {
    byte version = SpiReadStatus(CC1101_VERSION);
    return (version > 0 && version < 255);   // 0x0F passe !
}
```

**Correctif** — Test strict maison : `PARTNUM == 0x00`, `VERSION == 0x14`
(ou `0x04` sur d'anciens lots), **et** réussite de l'écriture-relecture.

**Leçon** — Un test qui ne peut pas échouer ne prouve rien. Se méfier des
fonctions de détection fournies par une bibliothèque.

## 4. Les effets ne s'affichaient pas sur le bracelet

**Symptôme** — La phase de réveil se déroulait bien, les effets défilaient dans
la console, mais le bracelet restait éteint.

**Cause** — Les effets n'étaient répétés que **10 fois (0,5 s)**, valeur que
j'avais choisie au jugé. Les captures de référence en contiennent **72
d'affilée (≈ 3,6 s)**. Un ordre trop bref est ignoré par le bracelet.

**Comment ça a été trouvé** — En analysant la structure réelle des captures du
dossier `withrepeats` avec `tools/analyse_captures.py`, au lieu de supposer.

**Leçon** — Les paramètres choisis « au jugé » sont des bugs en attente. Quand
une donnée de référence existe, la mesurer plutôt que l'estimer.

## 5. Aucun effet aux passes paires

**Symptôme** — Les effets fonctionnaient une passe sur deux.

**Cause** — Ce n'était pas une panne. Le firmware alternait délibérément
868 MHz (passes impaires) et 915 MHz (passes paires). Le bracelet est un modèle
**européen à 868 MHz** : il ignore simplement la bande américaine.

**Résultat** — Fréquence confirmée par test différentiel, `ALTERNER_FREQUENCES`
passé à `false`.

## Méthode : ce qu'il faut retenir

1. **Vérifier la fiabilité physique du montage avant toute théorie logicielle.**
   Si les symptômes changent entre deux essais identiques, le banc d'essai est
   instable et aucune conclusion n'est valide.
2. **Lire le code source plutôt que se fier à sa mémoire.** La bibliothèque et
   le cœur Arduino sont sur le disque. Chaque percée de ce projet est venue
   d'une lecture de source, jamais d'une supposition.
3. **Ne changer qu'une variable à la fois** et faire dire au firmware ce qu'il
   est en train de tester.
4. **Republier l'état en boucle**, jamais une seule fois au démarrage : sur USB
   natif, on ne contrôle pas le moment où le moniteur s'accroche.
5. **Se méfier des faux positifs** autant que des pannes.
