// =====================================================================
//  claudy_messages.h — messages ESP-NOW échangés entre les ESP32 de Claudy
//
//  La bouche (cerveau) envoie ce message ; les yeux et le panneau LED
//  l'appliquent. Fichier partagé : à inclure tel quel dans chaque firmware
//  pour que tout le monde parle la même langue.
// =====================================================================
#pragma once
#include <stdint.h>

// Ce fichier (et claudy_envoi.h) existe en DEUX exemplaires identiques :
//   github.com/crest78/Claudy-robot  firmware/commun/   (robot, yeux, télécommande) = la référence
//   github.com/crest78/dalle-led-    firmware/commun/   (panneau LED)
// Après une modification, recopie-le dans l'autre dépôt (dalle-led- : outils/synchro_commun.sh)
// et augmente CLAUDY_MESSAGES_REVISION. Chaque carte l'affiche au démarrage.
#define CLAUDY_MESSAGES_REVISION 5

#define CLAUDY_MSG_MAGIC    0xC1   // octet de reconnaissance
#define CLAUDY_MSG_VERSION  1

// Qui doit appliquer le message
enum ClaudyCible : uint8_t {
  CIBLE_TOUS    = 0,
  CIBLE_YEUX    = 1,
  CIBLE_PANNEAU = 2,
  CIBLE_BOUCHE  = 3,
};

// Expressions communes à tous les visages de Claudy
enum ClaudyExpression : uint8_t {
  EXPR_NEUTRE = 0,
  EXPR_CONTENT,
  EXPR_TRISTE,
  EXPR_FACHE,
  EXPR_SURPRIS,
  EXPR_ENDORMI,
  EXPR_CURIEUX,
  EXPR_NB,
  EXPR_INCHANGEE = 0xFF,   // ne pas changer l'expression
};

// Actions ponctuelles
enum ClaudyAction : uint8_t {
  ACTION_AUCUNE   = 0,
  ACTION_CLIGNER  = 1,
  ACTION_DEMO_ON  = 2,   // le visage vit sa vie tout seul
  ACTION_DEMO_OFF = 3,
  ACTION_REPLIQUE = 4,   // panneau : Claudy et Pixel échangent une réplique
};

struct __attribute__((packed)) ClaudyMessage {
  uint8_t magic;        // CLAUDY_MSG_MAGIC
  uint8_t version;      // CLAUDY_MSG_VERSION
  uint8_t cible;        // ClaudyCible
  uint8_t expression;   // ClaudyExpression
  uint8_t action;       // ClaudyAction
  uint8_t luminosite;   // 0 = inchangée, sinon 1..255
  int8_t  regardX;      // -100..100 : où regarder (0 = centre, -100 = vers la gauche
                        //   de celui qui regarde Claudy, +100 = vers sa droite)
  int8_t  regardY;      // -100..100 (-100 = en haut, +100 = en bas)
  uint8_t regardImpose; // 1 = utiliser regardX/Y, 0 = regard libre
};

// ---------------------------------------------------------------------
// Animations des yeux (le cerveau les déclenche avec claudyEnvoyerAnimation)
// Format à part (magic 0xC3) : le panneau l'ignore.
// ---------------------------------------------------------------------
enum ClaudyAnimation : uint8_t {
  ANIM_AUCUNE = 0,     // arrête l'animation en cours
  ANIM_CLIN_OEIL,      // clin d'œil complice
  ANIM_LOUCHE,         // les deux yeux louchent vers le nez
  ANIM_ROULE_YEUX,     // lève les yeux au ciel... pfff
  ANIM_POMPETTE,       // un verre de trop : spirales, regard qui tangue, hoquet, bulles
  ANIM_TOURNIS,        // la tête qui tourne : spirales rapides
  ANIM_AMOUREUX,       // iris en cœur qui bat, petits cœurs qui montent
  ANIM_EBLOUI,         // iris en étoile, étincelles
  ANIM_LARMES,         // triste, larmes qui coulent
  ANIM_COLERE,         // fâché tout rouge, l'iris tremble, ça fume
  ANIM_DODO,           // s'endort, Zzz
  ANIM_REGARD_SUIT,    // suit lentement quelque chose qui passe
  ANIM_SURSAUT,        // sursaute puis sourit
  ANIM_NEIGE,          // flocons qui tombent, iris glacé
  ANIM_NOEL,           // iris flocon rouge et vert, neige et étoiles
  ANIM_HOQUET,         // hic ! hic ! hic !
  ANIM_ARC_EN_CIEL,    // iris aux couleurs qui tournent (fête)
  ANIM_FEU_ARTIFICE,   // nouvel an : bouquets de couleurs
  ANIM_REFLECHIT,      // réfléchit (pendant que Claude répond) : points qui tournent
  ANIM_ECOUTE,         // écoute : ondes qui partent de l'iris
  ANIM_HALLOWEEN,      // iris orange, pupille fendue
  ANIM_BOUDE,          // regarde par terre en boudant
  ANIM_BAILLE,         // bâillement
  ANIM_RIRE,           // rit aux éclats (les yeux sautillent)
  ANIM_ETERNUE,        // a... a... atchoum !
  ANIM_GLITCH,         // écran qui bugue (rare)
  ANIM_NB
};

#define CLAUDY_ANIM_MAGIC    0xC3
#define CLAUDY_ANIM_VERSION  1
#define CLAUDY_ANIM_EN_BOUCLE 0xFFFF   // dureeDs : jusqu'à ANIM_AUCUNE

struct __attribute__((packed)) ClaudyAnimationMsg {
  uint8_t magic;        // CLAUDY_ANIM_MAGIC
  uint8_t version;      // CLAUDY_ANIM_VERSION
  uint8_t cible;        // ClaudyCible (CIBLE_TOUS ou CIBLE_YEUX)
  uint8_t animation;    // ClaudyAnimation
  uint16_t dureeDs;     // 0 = durée normale, sinon dixièmes de seconde (0xFFFF = en boucle)
};

// ---------------------------------------------------------------------
// Synchro du visage (format à part, magic différent : le panneau l'ignore).
// L'œil gauche mène : il envoie ~20 fois par seconde son humeur, son regard,
// ses clignements et l'animation en cours ; l'œil droit ET la bouche suivent,
// pour que tout le visage bouge ensemble.
// Quand on tapote l'œil droit (source = 1) ou la bouche (source = 2), ils
// envoient aussi ce message pour que l'œil gauche réagisse.
// ---------------------------------------------------------------------
#define CLAUDY_SYNC_MAGIC    0xC2
#define CLAUDY_SYNC_VERSION  5

struct __attribute__((packed)) ClaudyYeuxSync {
  uint8_t magic;        // CLAUDY_SYNC_MAGIC
  uint8_t version;      // CLAUDY_SYNC_VERSION
  uint8_t expression;   // ClaudyExpression affichée par l'œil meneur
  int8_t  regardX;      // -100..100, même repère que ClaudyMessage
  int8_t  regardY;      // -100..100
  uint8_t clignements;  // compteur : +1 à chaque clignement du meneur
  uint8_t source;       // 0 = envoyé par l'œil gauche (meneur), 1 = par l'œil droit, 2 = par la bouche
  uint8_t tapotements;  // compteur : +1 à chaque tapotement sur l'écran de l'œil source
  uint8_t animation;    // ClaudyAnimation jouée par le meneur
  uint8_t animSeq;      // +1 à chaque nouvelle animation lancée par le meneur
  uint16_t animDureeDs; // durée de cette animation (dixièmes de seconde)
  int8_t  inclX;        // décalage dû à l'inclinaison de la tête (pixels, accéléromètre du meneur)
  int8_t  inclY;
  uint8_t doigt;        // 1 = un doigt est posé sur l'écran de l'œil source
  int8_t  doigtX;       // position du doigt (-100..100, même repère que le regard)
  int8_t  doigtY;
  uint8_t gesteSeq;     // +1 à chaque geste (glissé, appui long) sur l'œil source
  uint8_t geste;        // ClaudyGeste
  uint8_t style;        // style du visage (styles_visage.h), choisi par le meneur
};

enum ClaudyGeste : uint8_t {
  GESTE_AUCUN = 0,
  GESTE_GLISSE_HAUT,    // fait rouler les yeux vers le haut / réveille
  GESTE_GLISSE_BAS,     // baisse les paupières : dodo
  GESTE_GLISSE_GAUCHE,  // les yeux suivent le doigt
  GESTE_GLISSE_DROITE,
  GESTE_APPUI_LONG,     // un câlin : yeux en cœur
  GESTE_CERCLE,         // tourner le doigt en rond : tournis
  GESTE_STYLE_SUIVANT,  // glisser sur la bouche : style de visage suivant
  GESTE_STYLE_PRECEDENT,
};

// ---------------------------------------------------------------------
// Style du visage (yeux + bouche), voir styles_visage.h
// Envoyé par la télécommande ou le cerveau ; l'œil gauche l'applique et le
// transmet à l'œil droit et à la bouche dans ClaudyYeuxSync.
// ---------------------------------------------------------------------
#define CLAUDY_STYLE_MAGIC    0xC9
#define CLAUDY_STYLE_VERSION  1
#define CLAUDY_STYLE_SUIVANT   0xFF
#define CLAUDY_STYLE_PRECEDENT 0xFE

struct __attribute__((packed)) ClaudyStyleMsg {
  uint8_t magic;        // CLAUDY_STYLE_MAGIC
  uint8_t version;      // CLAUDY_STYLE_VERSION
  uint8_t style;        // numéro du style, ou CLAUDY_STYLE_SUIVANT / CLAUDY_STYLE_PRECEDENT
};

// ---------------------------------------------------------------------
// Mise à l'heure des yeux et du panneau LED (envoyée par la télécommande toutes les
// minutes ; le cerveau l'aura par Internet).
// Sert aux saisons (neige, Halloween, nouvel an) et au mode nuit.
// ---------------------------------------------------------------------
#define CLAUDY_HEURE_MAGIC   0xC4
#define CLAUDY_HEURE_VERSION 1

struct __attribute__((packed)) ClaudyHeureMsg {
  uint8_t magic;        // CLAUDY_HEURE_MAGIC
  uint8_t version;      // CLAUDY_HEURE_VERSION
  uint16_t annee;
  uint8_t mois, jour, heure, minute, seconde;
};

// ---------------------------------------------------------------------
// Télécommande de poche (M5StickC Plus2) -> cerveau
// La télécommande pilote déjà les yeux avec les messages ci-dessus
// (ClaudyMessage, ClaudyAnimationMsg). Ces deux formats-ci servent au
// futur cerveau : les yeux et le panneau les ignorent (magic différent).
// ---------------------------------------------------------------------
#define CLAUDY_TELECO_MAGIC   0xC5
#define CLAUDY_TELECO_VERSION 1

enum ClaudyTelecoEvenement : uint8_t {
  TELECO_BONJOUR     = 0,  // la télécommande vient de s'allumer
  TELECO_PARLE_DEBUT = 1,  // bouton A enfoncé en mode « Parler » : on écoute
  TELECO_PARLE_FIN   = 2,  // bouton relâché ; valeur = durée en dixièmes de seconde
  TELECO_SECOUE      = 3,  // on a secoué la télécommande
  TELECO_BOUTON      = 4,  // valeur = numéro du bouton (libre pour le cerveau)
};

struct __attribute__((packed)) ClaudyTelecoMsg {
  uint8_t magic;        // CLAUDY_TELECO_MAGIC
  uint8_t version;      // CLAUDY_TELECO_VERSION
  uint8_t evenement;    // ClaudyTelecoEvenement
  uint8_t valeur;
  uint8_t batterie;     // 0..100 %
  uint16_t numero;      // +1 à chaque message (repérer les doublons)
};

// Voix enregistrée par la télécommande (push-to-talk) : PCM 16 bits mono
// 16 kHz, découpé en paquets ESP-NOW. Le cerveau recolle les paquets
// d'une même phrase puis les envoie à la reconnaissance vocale.
#define CLAUDY_AUDIO_MAGIC    0xC6
#define CLAUDY_AUDIO_VERSION  1
#define CLAUDY_AUDIO_FREQ     16000
#define CLAUDY_AUDIO_ECH_PAR_PAQUET 112

struct __attribute__((packed)) ClaudyAudioPaquet {
  uint8_t magic;        // CLAUDY_AUDIO_MAGIC
  uint8_t version;      // CLAUDY_AUDIO_VERSION
  uint8_t phrase;       // +1 à chaque nouvelle phrase
  uint16_t numero;      // numéro du paquet dans la phrase (0, 1, 2...)
  uint8_t dernier;      // 1 = dernier paquet de la phrase
  int16_t ech[CLAUDY_AUDIO_ECH_PAR_PAQUET];  // 230 octets en tout (< 250)
};

// ---------------------------------------------------------------------
// Panneau LED : scènes, fêtes, mini-jeu et messages perso
// (télécommande ou cerveau -> panneau ; les yeux l'ignorent)
// ---------------------------------------------------------------------
#define CLAUDY_PANNEAU_MAGIC   0xC7
#define CLAUDY_PANNEAU_VERSION 1
#define CLAUDY_PANNEAU_TEXTE   64     // longueur max d'un message perso (UTF-8, fin comprise)

enum ClaudyScene : uint8_t {
  SCENE_VISAGE = 0,     // le visage de Claudy (normal)
  SCENE_HORLOGE,        // grosse horloge dont les chiffres fondent
  SCENE_AQUARIUM,       // poissons, bulles, algues
  SCENE_PONG,           // Claudy contre Pixel (manetteY = raquette de Claudy)
  SCENE_MESSAGE,        // texte perso qui défile en grand (texte[])
  SCENE_FETE,           // visage + décor de fête (param = ClaudyFete, 0 = celle du jour)
  SCENE_AUTO,           // le panneau choisit seul (veille, nuit, fêtes du calendrier)
  SCENE_NB,
  SCENE_INCHANGEE = 0xFF,
};

enum ClaudyFete : uint8_t {
  FETE_AUCUNE = 0,
  FETE_NOEL,            // décembre : neige, bonnet ; 24-25 : guirlande
  FETE_SAINT_NICOLAS,   // 5-6 décembre : chocolats et spéculoos qui tombent
  FETE_NOUVEL_AN,       // 31 décembre soir et 1er janvier : feux d'artifice
  FETE_SAINT_VALENTIN,  // 14 février : cœurs
  FETE_HALLOWEEN,       // 25-31 octobre : chauves-souris, Pixel chat noir
  FETE_ANNIVERSAIRE,    // anniversaire de Claudy : confettis, chapeau
  FETE_NB,
};

struct __attribute__((packed)) ClaudyPanneauMsg {
  uint8_t magic;        // CLAUDY_PANNEAU_MAGIC
  uint8_t version;      // CLAUDY_PANNEAU_VERSION
  uint8_t scene;        // ClaudyScene (SCENE_INCHANGEE = ne pas changer)
  uint8_t param;        // SCENE_FETE : ClaudyFete ; SCENE_PONG : 1 = nouvelle partie
  uint8_t manette;      // 1 = manetteY est valable (mini-jeu)
  int8_t  manetteY;     // -100 (haut) .. 100 (bas)
  char    texte[CLAUDY_PANNEAU_TEXTE];   // SCENE_MESSAGE : le texte, sinon vide
};

// ---------------------------------------------------------------------
// La bouche qui parle (synchro des lèvres). Pendant que Claudy parle, le
// cerveau envoie ce message ~25 fois par seconde avec le volume du son
// (et, s'il la connaît, la voyelle). Sans message pendant 0,3 s, la bouche
// se referme toute seule.
// ---------------------------------------------------------------------
#define CLAUDY_PAROLE_MAGIC   0xC8   // (0xC5, 0xC6 : télécommande ; 0xC7 : panneau)
#define CLAUDY_PAROLE_VERSION 1

enum ClaudyVoyelle : uint8_t {
  VOY_AUTO = 0,   // la bouche choisit d'après le volume
  VOY_A,          // a : grand ouvert
  VOY_E,          // é, i : large, on voit les dents
  VOY_O,          // o, ou : rond
  VOY_M,          // m, b, p : lèvres fermées
  VOY_F,          // f, v : dents sur la lèvre
};

struct __attribute__((packed)) ClaudyParoleMsg {
  uint8_t magic;        // CLAUDY_PAROLE_MAGIC
  uint8_t version;      // CLAUDY_PAROLE_VERSION
  uint8_t ouverture;    // 0..255 : volume du son à cet instant
  uint8_t voyelle;      // ClaudyVoyelle
  uint8_t parle;        // 1 = en train de parler, 0 = a fini
};

// Canal Wi-Fi utilisé par ESP-NOW. Tous les ESP32 doivent être sur le même.
// Si la bouche se connecte plus tard à une box Wi-Fi, mettre ici le canal de la box.
// Révision 5 : canal 11 = celui de la box de matt (la bouche s'y connecte pour
// prévenir les dalles WLED). Si la box change de canal, changer ici et reflasher tout.
#ifndef CLAUDY_CANAL_ESPNOW
#define CLAUDY_CANAL_ESPNOW 11
#endif
