/*
 * ============================================================================
 *  PixMob "Cement V1.1r3" - Rétro-ingénierie RF
 *  ÉTAPE 2 : ÉMISSION OOK
 * ============================================================================
 *
 *  Carte  : Seeed Studio XIAO ESP32-C3
 *  Radio  : CC1101 (transceiver sub-GHz)
 *  Lib    : SmartRC-CC1101-Driver-Lib v3.0.2 "2026 Reboot" (LSatan)
 *
 *  Trames : issues de captures Flipper Zero publiées par la communauté,
 *           converties en tableaux C++ dans include/pixmob_trames.h
 *           https://github.com/danielweidman/pixmob-ir-reverse-engineering
 *
 *  DÉROULEMENT :
 *    1. On revalide la présence du CC1101 (test strict de l'étape 1).
 *    2. On configure la radio en OOK, mode série asynchrone.
 *    3. Phase de RÉVEIL : on répète la trame "nothing" pendant 30 s. Les
 *       bracelets s'endorment après quelques minutes et ignorent tout tant
 *       qu'ils n'ont pas reçu ce code un long moment. Il ne les allume pas,
 *       il les réveille.
 *    4. On enchaîne ensuite les effets colorés.
 *
 *  Câblage (inchangé depuis l'étape 1) :
 *    CC1101 SCK  -> D8  (GPIO 8)
 *    CC1101 MISO -> D2  (GPIO 4)   <-- PAS D9 : GPIO 9 est la broche BOOT
 *    CC1101 MOSI -> D10 (GPIO 10)
 *    CC1101 CSN  -> D7  (GPIO 20)
 *    CC1101 GDO0 -> D6  (GPIO 21)
 *    VCC -> 3V3   |   GND -> GND
 *
 *  >>> VISSE L'ANTENNE SMA AVANT DE METTRE SOUS TENSION. <<<
 *      Un étage de puissance qui émet à vide se renvoie sa propre énergie.
 * ============================================================================
 */

#include <Arduino.h>
#include <SmartRC_CC1101.h>
#include "pixmob_trames.h"     // tableaux de durées générés depuis les captures

// ---------------------------------------------------------------------------
// CONFIGURATION
// ---------------------------------------------------------------------------

// Fréquence porteuse. 868.0 = Europe/UK, 915.0 = USA.
// Les PCB sont identiques d'une région à l'autre : seul le quartz change.
// Les MÊMES codes fonctionnent sur les deux bandes, d'où l'intérêt de balayer
// les deux si tu ignores l'origine de ton bracelet.
static const float FREQUENCE_EU  = 868.0f;
static const float FREQUENCE_US  = 915.0f;

// Si true, chaque passe complète alterne 868 -> 915 -> 868...
//
// CONFIRME LE 21/07/2026 : le bracelet "Cement V1.1r3" repond en 868 MHz.
// Les effets se jouaient aux passes impaires (868) et restaient sans effet aux
// passes paires (915). C'est donc un modele europeen, et il n'y a plus lieu
// d'emettre sur 915 : on figerait la moitie du temps sur une bande morte.
// Remettre a true seulement pour tester un AUTRE bracelet d'origine inconnue.
static const bool ALTERNER_FREQUENCES = false;

// Puissance d'émission en dBm. Plage utile du CC1101 : -30 à +12.
// 0 dBm (1 mW) suffit largement à quelques dizaines de centimètres et reste
// discret. Monte à 10 seulement si rien ne réagit à bout de bras.
static const int PUISSANCE_DBM = 0;

// Nombre de répétitions d'un effet envoyé SEUL.
// Valeur alignée sur la capture de référence wine_fade_in.sub du dossier
// "withrepeats", qui contient exactement 72 répétitions consécutives, soit
// environ 3,6 s d'émission continue. Un envoi trop bref est ignoré.
static const uint16_t REPETITIONS_EFFET = 72;

// Nombre de paires pour le mode ALTERNÉ (effet, nothing, effet, nothing...).
// C'est la structure observée dans rand_turq_blink_nothing.sub, qui alterne
// strictement les deux trames 15 fois. On double pour tenir ~3 s.
static const uint16_t PAIRES_ALTERNEES = 30;

// Durée de la phase de réveil, en millisecondes.
// 10 s suffisent une fois le bracelet réveillé ; remonte à 30000 s'il a dormi
// longtemps (le dépôt évoque jusqu'à 30 s après une longue inactivité).
static const uint32_t DUREE_REVEIL_MS = 10000;

// --- Brochage (voir étape 1 pour le détail des broches de démarrage) ---
static const uint8_t PIN_SCK  = 8;
static const uint8_t PIN_MISO = 4;    // D2 — surtout pas D9 (GPIO 9 = BOOT)
static const uint8_t PIN_MOSI = 10;
static const uint8_t PIN_CSN  = 20;
static const uint8_t PIN_GDO0 = 21;   // c'est PAR ICI que sortent les impulsions

// ---------------------------------------------------------------------------
// ÉTAT
// ---------------------------------------------------------------------------
static float    g_frequence = FREQUENCE_EU;
static uint32_t g_passe     = 0;

// ---------------------------------------------------------------------------
// Détection stricte du CC1101 (reprise de l'étape 1)
// ---------------------------------------------------------------------------
// Bien plus sévère que getCC1101() de la bibliothèque, qui accepte toute
// valeur autre que 0x00/0xFF et produit des faux positifs.
static bool cc1101Valide() {
  const uint8_t partnum = ELECHOUSE_cc1101.SpiReadStatus(CC1101_PARTNUM);
  const uint8_t version = ELECHOUSE_cc1101.SpiReadStatus(CC1101_VERSION);

  // Écriture-relecture de deux motifs différents dans deux registres
  // différents : seule preuve que MOSI achemine bien l'adresse ET la donnée.
  ELECHOUSE_cc1101.SpiWriteReg(CC1101_SYNC1, 0xA5);
  ELECHOUSE_cc1101.SpiWriteReg(CC1101_SYNC0, 0x5A);
  const bool relecture = (ELECHOUSE_cc1101.SpiReadReg(CC1101_SYNC1) == 0xA5) &&
                         (ELECHOUSE_cc1101.SpiReadReg(CC1101_SYNC0) == 0x5A);

  char tampon[64];
  snprintf(tampon, sizeof(tampon), "PARTNUM=0x%02X  VERSION=0x%02X  relecture=%s",
           partnum, version, relecture ? "OK" : "ECHEC");
  Serial.println(tampon);

  return (partnum == 0x00) && (version == 0x14 || version == 0x04) && relecture;
}

// ---------------------------------------------------------------------------
// Configuration de la radio pour l'émission OOK brute
// ---------------------------------------------------------------------------
static void configurerEmission(float mhz) {
  // setCCMode(false) = mode "série asynchrone" (registre PKTCTRL0 = 0x32).
  // La puce cesse de gérer des paquets structurés (préambule, adresse, CRC) et
  // se contente de recopier sur la porteuse le niveau logique présent sur GDO0.
  // C'est ce qui nous permet de dessiner nos impulsions nous-mêmes.
  ELECHOUSE_cc1101.setCCMode(false);

  // 2 = ASK/OOK. "On-Off Keying" : porteuse présente = 1, absente = 0.
  // C'est la modulation la plus simple qui soit, et celle de PixMob.
  ELECHOUSE_cc1101.setModulation(2);

  // setMHZ() programme les registres de fréquence PUIS recalibre l'oscillateur.
  ELECHOUSE_cc1101.setMHZ(mhz);

  // À appeler APRÈS setMHZ : la table de puissance dépend de la bande.
  ELECHOUSE_cc1101.setPA(PUISSANCE_DBM);

  // GDO0 doit devenir une SORTIE côté ESP32 : à l'étape 1, setGDO0() l'avait
  // configurée en entrée (utile en réception). C'est l'oubli classique qui
  // fait qu'un montage "détecte bien mais n'émet rien".
  pinMode(PIN_GDO0, OUTPUT);
  digitalWrite(PIN_GDO0, LOW);   // porteuse coupée au repos
}

// ---------------------------------------------------------------------------
// Émission d'une trame : le cœur du sujet
// ---------------------------------------------------------------------------
// On pilote GDO0 à la main en respectant les durées du tableau.
//
// Point technique important : on travaille avec des ÉCHÉANCES ABSOLUES plutôt
// qu'en enchaînant des delayMicroseconds(). Chaque digitalWrite() coûte
// quelques microsecondes ; en relatif, ces retards s'ADDITIONNENT et la trame
// dérive de plus en plus. En visant un instant absolu calculé depuis le début,
// une lenteur ponctuelle est rattrapée au pas suivant au lieu de s'accumuler.
static void envoyerTrame(const int16_t *durees, uint16_t taille) {
  uint32_t echeance = micros();

  for (uint16_t i = 0; i < taille; i++) {
    const int16_t d = durees[i];

    // Positif = porteuse émise, négatif = silence.
    digitalWrite(PIN_GDO0, (d > 0) ? HIGH : LOW);

    echeance += (uint32_t)((d > 0) ? d : -d);

    // Attente active jusqu'à l'échéance. La soustraction sur entiers non
    // signés puis la conversion en signé gèrent correctement le débordement
    // de micros() (qui repasse à zéro toutes les ~71 minutes).
    while ((int32_t)(micros() - echeance) < 0) {
      // rien : on compte les microsecondes
    }
  }

  digitalWrite(PIN_GDO0, LOW);   // on ne laisse jamais la porteuse allumée
}

// ---------------------------------------------------------------------------
// Émission d'une rafale : la même trame répétée N fois
// ---------------------------------------------------------------------------
static void emettreRafale(const int16_t *durees, uint16_t taille, uint16_t repetitions) {
  ELECHOUSE_cc1101.SetTx();      // la puce passe en émission

  for (uint16_t r = 0; r < repetitions; r++) {
    envoyerTrame(durees, taille);

    // Silence entre deux répétitions (valeur relevée dans les captures).
    // On utilise delay() pour la majeure partie : contrairement à une attente
    // active, il rend la main à FreeRTOS. Sans ça, monopoliser le processeur
    // 30 s d'affilée finirait par déclencher le chien de garde (watchdog).
    delay(PIXMOB_PAUSE_US / 1000);
    delayMicroseconds(PIXMOB_PAUSE_US % 1000);
  }

  ELECHOUSE_cc1101.setSidle();   // retour au repos : plus rien n'est émis
}

// ---------------------------------------------------------------------------
// Émission ALTERNÉE : effet, nothing, effet, nothing...
// ---------------------------------------------------------------------------
// Structure relevée dans rand_turq_blink_nothing.sub : les vraies émissions
// n'envoient pas l'effet en continu, elles l'intercalent avec la trame
// "nothing". L'hypothèse la plus probable est que "nothing" sert de trame
// d'entretien : elle maintient le bracelet éveillé entre deux ordres.
static void emettreAlterne(const int16_t *durees, uint16_t taille, uint16_t paires) {
  ELECHOUSE_cc1101.SetTx();

  for (uint16_t p = 0; p < paires; p++) {
    envoyerTrame(durees, taille);
    delay(PIXMOB_PAUSE_US / 1000);
    delayMicroseconds(PIXMOB_PAUSE_US % 1000);

    envoyerTrame(TRAME_REVEIL, TRAME_REVEIL_TAILLE);
    delay(PIXMOB_PAUSE_US / 1000);
    delayMicroseconds(PIXMOB_PAUSE_US % 1000);
  }

  ELECHOUSE_cc1101.setSidle();
}

// ---------------------------------------------------------------------------
// Phase de réveil
// ---------------------------------------------------------------------------
// Les bracelets s'endorment après quelques minutes et ignorent alors tous les
// codes d'effet. La trame "nothing" n'allume aucune LED mais les tire du
// sommeil, à condition d'être répétée longuement.
static void reveiller() {
  Serial.println();
  Serial.print("--- REVEIL : trame 'nothing' pendant ");
  Serial.print(DUREE_REVEIL_MS / 1000);
  Serial.println(" s ---");
  Serial.println("    (aucune LED ne doit s'allumer pendant cette phase)");

  const uint32_t debut = millis();
  uint32_t dernierPoint = 0;

  while (millis() - debut < DUREE_REVEIL_MS) {
    emettreRafale(TRAME_REVEIL, TRAME_REVEIL_TAILLE, 10);

    // Un point de progression toutes les 2 s, pour montrer que ça travaille.
    if (millis() - dernierPoint >= 2000) {
      dernierPoint = millis();
      Serial.print(".");
    }
  }
  Serial.println(" reveil termine.");
}

// ---------------------------------------------------------------------------
// setup()
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  const uint32_t debut = millis();
  while (!Serial && (millis() - debut) < 3000) {
    delay(10);
  }
  delay(300);

  Serial.println();
  Serial.println("=========================================");
  Serial.println(" PixMob RF - Etape 2 : emission OOK");
  Serial.println("=========================================");
  Serial.print(" Brochage GPIO : SCK=");   Serial.print(PIN_SCK);
  Serial.print("  MISO=");                 Serial.print(PIN_MISO);
  Serial.print("  MOSI=");                 Serial.print(PIN_MOSI);
  Serial.print("  CSN=");                  Serial.print(PIN_CSN);
  Serial.print("  GDO0=");                 Serial.println(PIN_GDO0);

  ELECHOUSE_cc1101.setSpiPin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CSN);
  ELECHOUSE_cc1101.setGDO0(PIN_GDO0);
  ELECHOUSE_cc1101.Init();

  // On ne tente RIEN tant que la puce n'est pas formellement identifiée.
  Serial.print(" Verification du CC1101 : ");
  if (!cc1101Valide()) {
    Serial.println(" >>> CC1101 NON VALIDE : emission annulee. <<<");
    Serial.println(" Reprends le sketch de detection de l'etape 1.");
    while (true) {
      delay(5000);
      Serial.println(" [ARRET] CC1101 non valide.");
    }
  }
  Serial.println(" CC1101 valide.");

  Serial.print(" Puissance : ");
  Serial.print(PUISSANCE_DBM);
  Serial.println(" dBm");
  Serial.println();
  Serial.println(" >>> L'ANTENNE SMA DOIT ETRE VISSEE. <<<");
  Serial.println(" Place le bracelet a 20-30 cm de l'antenne.");
}

// ---------------------------------------------------------------------------
// loop()
// ---------------------------------------------------------------------------
void loop() {
  g_passe++;

  // Choix de la bande pour cette passe.
  if (ALTERNER_FREQUENCES) {
    g_frequence = (g_passe % 2 == 1) ? FREQUENCE_EU : FREQUENCE_US;
  }

  Serial.println();
  Serial.println("=========================================");
  Serial.print(" PASSE ");
  Serial.print(g_passe);
  Serial.print("  -  ");
  Serial.print(g_frequence, 2);
  Serial.println(" MHz");
  Serial.println("=========================================");

  configurerEmission(g_frequence);

  // 1. Réveiller les bracelets.
  reveiller();

  // 2. Enchaîner les effets.
  // Chaque effet est essayé de DEUX façons, annoncées séparément sur le
  // moniteur. Le but est de ne changer qu'une variable à la fois : si l'une
  // des deux méthodes fonctionne et pas l'autre, on saura laquelle compte.
  Serial.println();
  Serial.println("--- EFFETS ---");
  Serial.println("  (2 s de silence avant chaque essai : le bracelet doit");
  Serial.println("   s'eteindre, sinon on ne verra pas le changement)");

  for (uint8_t i = 0; i < PIXMOB_NB_EFFETS; i++) {
    Serial.println();
    Serial.print("  > ");
    Serial.println(PIXMOB_EFFETS[i].nom);

    // --- Méthode A : l'effet seul, longuement ---
    delay(2000);                       // silence : on laisse le bracelet retomber
    Serial.print("      A) seul, ");
    Serial.print(REPETITIONS_EFFET);
    Serial.println(" repetitions (~3,6 s)");
    emettreRafale(PIXMOB_EFFETS[i].durees,
                  PIXMOB_EFFETS[i].taille,
                  REPETITIONS_EFFET);

    // --- Méthode B : alterné avec "nothing" ---
    delay(2000);
    Serial.print("      B) alterne avec 'nothing', ");
    Serial.print(PAIRES_ALTERNEES);
    Serial.println(" paires (~3 s)");
    emettreAlterne(PIXMOB_EFFETS[i].durees,
                   PIXMOB_EFFETS[i].taille,
                   PAIRES_ALTERNEES);
  }

  Serial.println();
  Serial.println("Passe terminee. Pause de 5 s.");
  delay(5000);
}
