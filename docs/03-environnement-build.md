# Environnement, compilation, moniteur série

## Chaîne d'outils

- VS Code + PlatformIO
- Plateforme `espressif32` 7.0.1, `framework-arduinoespressif32` 3.20017
  (cœur Arduino **2.0.17**)
- Carte `seeed_xiao_esp32c3`

## Commandes

```powershell
pio run                    # compiler
pio run -t upload          # compiler et téléverser
pio run -t upload -t monitor   # ...et ouvrir le moniteur dans la foulée
pio device monitor         # moniteur seul (la carte tourne déjà)
pio device list            # retrouver le port COM
pio run -t clean           # purger les artefacts de compilation
```

**Toujours préférer `pio run -t upload -t monitor`** : le moniteur s'accroche
juste après le reset, alors qu'en deux commandes séparées tout l'affichage de
démarrage part dans le vide.

## Bibliothèque radio

```ini
lib_deps = lsatan/SmartRC-CC1101-Driver-Lib@^3.0.2
```

La **v3 « 2026 Reboot »** a renommé la classe et l'en-tête, mais fournit une
couche de compatibilité :

| Ancien nom | Nom v3 | Statut |
|---|---|---|
| `ELECHOUSE_CC1101_SRC_DRV.h` | `SmartRC_CC1101.h` | l'ancien redirige vers le nouveau |
| classe `ELECHOUSE_CC1101` | `SmartRC_CC1101` | `typedef` de compatibilité |
| objet `ELECHOUSE_cc1101` | `SmartRC_cc1101` | **les deux existent** |

Les fonctions `getCC1101()`, `setSpiPin()`, `setGDO0()`, `Init()` n'ont **pas**
été renommées. Le code utilise l'en-tête moderne et l'objet historique
`ELECHOUSE_cc1101`, celui qu'on trouve dans tous les tutoriels.

> En cas de doute sur une API, lire la source : elle est sur le disque, dans
> `.pio/libdeps/seeed_xiao_esp32c3/SmartRC-CC1101-Driver-Lib/`. C'est plus
> rapide et plus sûr que de chercher en ligne.

## Le moniteur série : deux réglages indispensables

```ini
monitor_dtr = 0
monitor_rts = 0
```

Sur XIAO ESP32-C3, l'USB-C est relié au périphérique **USB-Serial/JTAG interne**
du microcontrôleur. Sur ce périphérique, DTR et RTS ne sont pas décoratifs :
c'est par elles qu'`esptool` pilote le reset et le mode téléchargement. Si le
moniteur les affirme en ouvrant le port (comportement par défaut de pyserial),
la carte peut rester bloquée et n'afficher **rien du tout**.

## Le port série passe par l'USB natif

La définition de carte force déjà :

```
-DARDUINO_USB_MODE=1
-DARDUINO_USB_CDC_ON_BOOT=1
```

Donc `Serial` = USB CDC (classe `HWCDC`), et **pas** UART0. C'est heureux :
UART0 sort sur GPIO 20 et 21, qui portent CSN et GDO0.

**Conséquence : on ne peut PAS basculer `Serial` sur l'UART matériel** sans
libérer d'abord ces deux broches.

### Le piège du `HWCDC`

Dans le cœur Arduino 2.0.17, `HWCDC::write()` **jette silencieusement** tout ce
qu'on écrit tant que la classe ne se considère pas « connectée » :

```cpp
// HWCDC.cpp
if(!isCDC_Connected()) {
    flushTXBuffer(buffer, size);   // les données sont perdues
}
```

Et `connected` ne devient vrai qu'à la réception d'un octet venant du PC, ou
quand l'hôte accuse réception de données déjà parties. D'où un possible
problème de l'œuf et de la poule.

**Conséquences pratiques :**

1. Ne jamais faire reposer un diagnostic sur un affichage **unique** dans
   `setup()`. Republier l'information en boucle depuis `loop()`.
2. Si le moniteur reste vide, **taper une touche** : le moindre octet reçu
   force `connected = true` et débloque l'affichage.
3. Débrancher/rebrancher le câble USB est le moyen le plus fiable de forcer une
   réénumération propre. Le bouton RESET, lui, fait *disparaître* le port COM.

## Options de compilation

```ini
monitor_filters = esp32_exception_decoder   ; backtraces lisibles en cas de plantage
build_flags = -Wall                          ; tous les avertissements
upload_speed = 460800                        ; redescendre à 115200 si échec
```
