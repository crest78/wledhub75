// =====================================================================
//  claudy_humeur — usermod WLED pour le panneau LED de Claudy
//
//  Le robot Claudy (bouche / cerveau, télécommande) envoie son humeur et
//  ses scènes par ESP-NOW, en diffusion (voir claudy_messages.h, copie
//  identique de firmware/commun/ de Claudy-robot et dalle-led-).
//  Ce usermod les reçoit dans WLED et les traduit en PRESETS WLED :
//
//    humeur  (ClaudyMessage 0xC1)    -> preset  baseHumeurs + expression
//                                       (1 neutre, 2 content, 3 triste, 4 fâché,
//                                        5 surpris, 6 endormi, 7 curieux)
//    scène   (ClaudyPanneauMsg 0xC7) -> preset  baseScenes + scène
//                                       (11 horloge, 12 aquarium, 13 jeu,
//                                        14 message, 15 fête, 16 auto)
//    fête    (SCENE_FETE + param)    -> preset  baseFetes + fête (21..26)
//    message (SCENE_MESSAGE)         -> preset 14 puis le texte reçu devient
//                                       le nom du segment (effet Scrolling Text)
//    (l'humeur ne change l'image que sur la scène « visage » : pendant
//     l'horloge ou l'aquarium, elle est retenue pour le retour au visage)
//    heure   (ClaudyHeureMsg 0xC4)   -> heure de WLED (si pas de NTP)
//    luminosité (ClaudyMessage)      -> luminosité générale de WLED
//
//  Les presets se créent / se modifient librement dans l'interface WLED ;
//  presets/presets_claudy.json en donne un jeu de départ.
//
//  Prérequis dans WLED : Config > WiFi Setup > « Enable ESP-NOW » coché, et
//  le même canal Wi-Fi que le robot (voir README, section ESP-NOW).
// =====================================================================
#include "wled.h"
#include "claudy_messages.h"

class ClaudyHumeur : public Usermod {
  private:
    // --- réglages (Config > Usermods) ---
    bool    enabled         = true;
    uint8_t baseHumeurs     = 1;    // preset = baseHumeurs + ClaudyExpression
    uint8_t baseScenes      = 10;   // preset = baseScenes + ClaudyScene
    uint8_t baseFetes       = 20;   // preset = baseFetes + ClaudyFete
    bool    suivreLuminosite = true;
    bool    suivreHeure     = true;

    // --- reçu dans le callback ESP-NOW (tâche Wi-Fi), traité dans loop() ---
    volatile bool    nvHumeur = false;
    volatile uint8_t humeur   = EXPR_NEUTRE;
    volatile bool    nvScene  = false;
    volatile uint8_t scene    = SCENE_VISAGE;
    volatile uint8_t sceneParam = 0;
    uint8_t          sceneActuelle = SCENE_VISAGE;  // l'humeur ne change l'image que sur le visage
    volatile bool    nvLum    = false;
    volatile uint8_t lum      = 0;
    volatile bool    nvHeure  = false;
    ClaudyHeureMsg   heure    = {};
    char             texte[CLAUDY_PANNEAU_TEXTE] = {0};

    // message à écrire dans le segment une fois le preset 14 appliqué
    bool          texteEnAttente = false;
    unsigned long texteDepuis    = 0;

    // compteurs affichés dans Info
    uint32_t nbRecus = 0;
    uint8_t  dernierePresetDemandee = 0;
    bool     initDone = false;

    static const char _name[];

    void appliquer(uint8_t preset) {
      if (preset == 0) return;
      dernierePresetDemandee = preset;
      applyPreset(preset, CALL_MODE_DIRECT_CHANGE);
    }

    void appliquerScene(uint8_t s, uint8_t param) {
      sceneActuelle = s;
      switch (s) {
        case SCENE_VISAGE:   appliquer(baseHumeurs + humeur); break;   // retour à l'humeur
        case SCENE_FETE:     appliquer(param ? baseFetes + param : baseScenes + SCENE_FETE); break;
        case SCENE_MESSAGE:
          appliquer(baseScenes + SCENE_MESSAGE);
          texteEnAttente = true;            // le texte est posé ~0,3 s plus tard,
          texteDepuis = millis();           // quand le preset est en place
          break;
        default:             appliquer(baseScenes + s); break;
      }
    }

    void poserTexte() {
      char copie[CLAUDY_PANNEAU_TEXTE];
      memcpy(copie, texte, sizeof(copie));
      copie[sizeof(copie) - 1] = '\0';
      Segment& seg = strip.getMainSegment();
      seg.setMode(FX_MODE_2DSCROLLTEXT);
      seg.setName(copie);
      stateChanged = true;
      stateUpdated(CALL_MODE_DIRECT_CHANGE);
    }

    void poserHeure() {
      if (heure.annee < 2024 || heure.mois < 1 || heure.mois > 12 || heure.jour < 1 || heure.jour > 31) return;
      tmElements_t tm;
      tm.Year   = CalendarYrToTm(heure.annee);
      tm.Month  = heure.mois;
      tm.Day    = heure.jour;
      tm.Hour   = heure.heure;
      tm.Minute = heure.minute;
      tm.Second = heure.seconde;
      time_t local = makeTime(tm);
      // l'heure reçue est l'heure locale : on retire le décalage du fuseau de WLED
      long decalage = (long)localTime - (long)toki.second();
      setTimeFromAPI((uint32_t)(local - decalage));  // ne remplace pas une heure NTP plus précise
    }

  public:
    void setup() override { initDone = true; }

    // Appelé par WLED pour CHAQUE message ESP-NOW (avant le filtre des télécommandes).
    // Tâche Wi-Fi : on ne fait que copier, le travail se fait dans loop().
    bool onEspNowMessage(uint8_t* sender, uint8_t* data, uint8_t len) override {
      if (!enabled || len < 2) return false;
      const uint8_t magic = data[0];

      if (magic == CLAUDY_MSG_MAGIC && len >= sizeof(ClaudyMessage)) {
        const ClaudyMessage* m = reinterpret_cast<const ClaudyMessage*>(data);
        if (m->version != CLAUDY_MSG_VERSION) return true;
        if (m->cible != CIBLE_TOUS && m->cible != CIBLE_PANNEAU) return true;
        nbRecus++;
        if (m->expression < EXPR_NB) { humeur = m->expression; nvHumeur = true; }
        if (m->action == ACTION_DEMO_ON) { scene = SCENE_AUTO; sceneParam = 0; nvScene = true; }
        if (m->action == ACTION_DEMO_OFF) { scene = SCENE_VISAGE; sceneParam = 0; nvScene = true; }
        if (m->luminosite && suivreLuminosite) { lum = m->luminosite; nvLum = true; }
        return true;
      }

      if (magic == CLAUDY_PANNEAU_MAGIC && len >= offsetof(ClaudyPanneauMsg, texte)) {
        const ClaudyPanneauMsg* p = reinterpret_cast<const ClaudyPanneauMsg*>(data);
        if (p->version != CLAUDY_PANNEAU_VERSION) return true;
        nbRecus++;
        if (p->scene < SCENE_NB) {
          if (p->scene == SCENE_MESSAGE) {
            size_t n = len - offsetof(ClaudyPanneauMsg, texte);
            if (n > sizeof(texte) - 1) n = sizeof(texte) - 1;
            memcpy(texte, p->texte, n);
            texte[n] = '\0';
          }
          scene = p->scene; sceneParam = p->param; nvScene = true;
        }
        return true;
      }

      if (magic == CLAUDY_HEURE_MAGIC && len >= sizeof(ClaudyHeureMsg)) {
        if (suivreHeure && !nvHeure) { memcpy(&heure, data, sizeof(heure)); nvHeure = true; }
        return true;
      }

      // Autres messages de Claudy (synchro des yeux 0xC2, animations 0xC3,
      // télécommande 0xC5/0xC6, parole 0xC8, style 0xC9) : pas pour le panneau.
      if (magic >= 0xC1 && magic <= 0xC9) return true;
      return false;   // le reste (ex. télécommande WiZmote) continue vers WLED
    }

    void loop() override {
      if (!enabled || !initDone) return;
      if (nvLum)    { nvLum = false; bri = lum; stateUpdated(CALL_MODE_DIRECT_CHANGE); }
      if (nvScene)  { nvScene = false; nvHumeur = false; appliquerScene(scene, sceneParam); }
      if (nvHumeur) {             // pendant l'horloge, l'aquarium... on garde la scène
        nvHumeur = false;
        if (sceneActuelle == SCENE_VISAGE) appliquer(baseHumeurs + humeur);
      }
      if (nvHeure)  { poserHeure(); nvHeure = false; }
      if (texteEnAttente && millis() - texteDepuis > 300) { texteEnAttente = false; poserTexte(); }
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray a = user.createNestedArray(F("Claudy (ESP-NOW)"));
      if (!enabled) { a.add(F("désactivé")); return; }
      if (!enableESPNow) { a.add(F("activer ESP-NOW dans WiFi Setup !")); return; }
      a.add(nbRecus);
      a.add(F(" messages reçus"));
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top[F("enabled")]          = enabled;
      top[F("baseHumeurs")]      = baseHumeurs;
      top[F("baseScenes")]       = baseScenes;
      top[F("baseFetes")]        = baseFetes;
      top[F("suivreLuminosite")] = suivreLuminosite;
      top[F("suivreHeure")]      = suivreHeure;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool ok = !top.isNull();
      ok &= getJsonValue(top[F("enabled")],          enabled,          true);
      ok &= getJsonValue(top[F("baseHumeurs")],      baseHumeurs,      (uint8_t)1);
      ok &= getJsonValue(top[F("baseScenes")],       baseScenes,       (uint8_t)10);
      ok &= getJsonValue(top[F("baseFetes")],        baseFetes,        (uint8_t)20);
      ok &= getJsonValue(top[F("suivreLuminosite")], suivreLuminosite, true);
      ok &= getJsonValue(top[F("suivreHeure")],      suivreHeure,      true);
      return ok;
    }
};

const char ClaudyHumeur::_name[] PROGMEM = "ClaudyHumeur";

static ClaudyHumeur claudy_humeur;
REGISTER_USERMOD(claudy_humeur);
