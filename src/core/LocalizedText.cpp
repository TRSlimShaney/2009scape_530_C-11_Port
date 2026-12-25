#include "core/LocalizedText.h"

#include "jvm/Exceptions.h"

namespace rt4 {

Text LocalizedText::ATTACK;
Text LocalizedText::ATTEMPT_TO_REESTABLISH;
Text LocalizedText::CANCEL;
Text LocalizedText::CHATCOL0;
Text LocalizedText::CHATCOL1;
Text LocalizedText::CHATCOL2;
Text LocalizedText::CHATCOL3;
Text LocalizedText::CHATCOL4;
Text LocalizedText::CHATCOL5;
Text LocalizedText::CHATCOL6;
Text LocalizedText::CHATCOL7;
Text LocalizedText::CHATCOL8;
Text LocalizedText::CHATCOL9;
Text LocalizedText::CHATCOL10;
Text LocalizedText::CHATCOL11;
Text LocalizedText::CHATEFFECT1;
Text LocalizedText::CHATEFFECT2;
Text LocalizedText::CHATEFFECT3;
Text LocalizedText::CHATEFFECT4;
Text LocalizedText::CHATEFFECT5;
Text LocalizedText::CHECKING_FOR_UPDATES;
Text LocalizedText::CHOOSE_OPTION;
Text LocalizedText::CLOSE;
Text LocalizedText::CONLOST;
Text LocalizedText::CONTINUE;
Text LocalizedText::DROP;
Text LocalizedText::EXAMINE;
Text LocalizedText::FACEHERE;
Text LocalizedText::FRIENDCANTADDSELF;
Text LocalizedText::FRIENDLISTDUPE;
Text LocalizedText::FRIENDLISTFULL;
Text LocalizedText::FRIENDLOGIN;
Text LocalizedText::FRIENDLOGOUT;
Text LocalizedText::GAME0_LOADING;
Text LocalizedText::HIDDEN;
Text LocalizedText::IGNORECANTADDSELF;
Text LocalizedText::IGNORELISTDUPE;
Text LocalizedText::IGNORELISTFULL;
Text LocalizedText::LENT_ITEM_RETURN;
Text LocalizedText::LEVEL;
Text LocalizedText::LOADING;
Text LocalizedText::LOADINGDOTDOTDOT;
Text LocalizedText::MAINLOAD0;
Text LocalizedText::MAINLOAD0B;
Text LocalizedText::MAINLOAD10B;
Text LocalizedText::MAINLOAD30;
Text LocalizedText::MAINLOAD30B;
Text LocalizedText::MAINLOAD40B;
Text LocalizedText::MAINLOAD45B;
Text LocalizedText::MAINLOAD50;
Text LocalizedText::MAINLOAD50B;
Text LocalizedText::MAINLOAD60;
Text LocalizedText::MAINLOAD60B;
Text LocalizedText::MAINLOAD65B;
Text LocalizedText::MAINLOAD70;
Text LocalizedText::MAINLOAD70B;
Text LocalizedText::MAINLOAD80;
Text LocalizedText::MAINLOAD80B;
Text LocalizedText::MAINLOAD90;
Text LocalizedText::MAINLOAD90B;
Text LocalizedText::MAINLOAD110B;
Text LocalizedText::MAINLOAD120;
Text LocalizedText::MAINLOAD120B;
Text LocalizedText::MAINLOAD130;
Text LocalizedText::MAINLOAD130B;
Text LocalizedText::MAINLOAD135;
Text LocalizedText::MAINLOAD135B;
Text LocalizedText::MAINLOAD140;
Text LocalizedText::MAINLOAD150B;
Text LocalizedText::MEMBERS_OBJECT;
Text LocalizedText::MILLION;
Text LocalizedText::MILLION_SHORT;
Text LocalizedText::MINISEPARATOR;
Text LocalizedText::MOREOPTIONS;
Text LocalizedText::OK;
Text LocalizedText::PLEASEWAIT;
Text LocalizedText::RATING;
Text LocalizedText::REMOVEFRIEND;
Text LocalizedText::REMOVEIGNORE;
Text LocalizedText::REMOVESOCIAL1;
Text LocalizedText::REMOVESOCIAL2;
Text LocalizedText::SELECT;
Text LocalizedText::SKILL;
Text LocalizedText::TAKE;
Text LocalizedText::THOUSAND;
Text LocalizedText::THOUSAND_SHORT;
Text LocalizedText::TRADEREQ;
Text LocalizedText::UNABLETOFIND;
Text LocalizedText::USE;
Text LocalizedText::WALKHERE;
Text LocalizedText::STABLE_CHATCOL0;
Text LocalizedText::STABLE_CHATCOL1;
Text LocalizedText::STABLE_CHATCOL2;
Text LocalizedText::STABLE_CHATCOL3;
Text LocalizedText::STABLE_CHATCOL4;
Text LocalizedText::STABLE_CHATCOL5;
Text LocalizedText::STABLE_CHATCOL6;
Text LocalizedText::STABLE_CHATCOL7;
Text LocalizedText::STABLE_CHATCOL8;
Text LocalizedText::STABLE_CHATCOL9;
Text LocalizedText::STABLE_CHATCOL10;
Text LocalizedText::STABLE_CHATCOL11;
Text LocalizedText::STABLE_CHATEFFECT1;
Text LocalizedText::STABLE_CHATEFFECT2;
Text LocalizedText::STABLE_CHATEFFECT3;
Text LocalizedText::STABLE_CHATEFFECT4;
Text LocalizedText::STABLE_CHATEFFECTC5;

namespace {

struct Phrase {
    Text* text;
    const char *english, *german, *french;  // no translation: the same in every language
};

const Phrase PHRASES[] = {
    {&LocalizedText::ATTACK, "Attack", "Angreifen", "Attaquer"},
    {&LocalizedText::ATTEMPT_TO_REESTABLISH, "Please wait - attempting to reestablish.", "Bitte warten Sie - es wird versucht, die Verbindung wiederherzustellen.", "Veuillez patienter - tentative de r\xe9tablissement."},
    {&LocalizedText::CANCEL, "Cancel", "Abbrechen", "Annuler"},
    {&LocalizedText::CHATCOL0, "yellow:", "gelb:", "jaune:"},
    {&LocalizedText::CHATCOL1, "red:", "rot:", "rouge:"},
    {&LocalizedText::CHATCOL2, "green:", "gr\xfcn:", "vert:"},
    {&LocalizedText::CHATCOL3, "cyan:", "blaugr\xfcn:", "cyan:"},
    {&LocalizedText::CHATCOL4, "purple:", "lila:", "violet:"},
    {&LocalizedText::CHATCOL5, "white:", "weiss:", "blanc:"},
    {&LocalizedText::CHATCOL6, "flash1:", "blinken1:", "clignotant1:"},
    {&LocalizedText::CHATCOL7, "flash2:", "blinken2:", "clignotant2:"},
    {&LocalizedText::CHATCOL8, "flash3:", "blinken3:", "clignotant3:"},
    {&LocalizedText::CHATCOL9, "glow1:", "leuchten1:", "brillant1:"},
    {&LocalizedText::CHATCOL10, "glow2:", "leuchten2:", "brillant2:"},
    {&LocalizedText::CHATCOL11, "glow3:", "leuchten3:", "brillant3:"},
    {&LocalizedText::CHATEFFECT1, "wave:", "welle:", "ondulation:"},
    {&LocalizedText::CHATEFFECT2, "wave2:", "welle2:", "ondulation2:"},
    {&LocalizedText::CHATEFFECT3, "shake:", "sch\xfctteln:", "tremblement:"},
    {&LocalizedText::CHATEFFECT4, "scroll:", "scrollen:", "d\xe9roulement:"},
    {&LocalizedText::CHATEFFECT5, "slide:", "gleiten:", "glissement:"},
    {&LocalizedText::CHECKING_FOR_UPDATES, "Checking for updates - ", "Suche nach Updates - ", "V\xe9rification des mises \xe0 jour - "},
    {&LocalizedText::CHOOSE_OPTION, "Choose Option", "W\xe4hlen Sie eine Option", "Choisir une option"},
    {&LocalizedText::CLOSE, "Close", "Schlie\xdf" "en", "Fermer"},
    {&LocalizedText::CONLOST, "Connection lost.", "Verbindung abgebrochen.", "Connexion perdue."},
    {&LocalizedText::CONTINUE, "Continue", "Weiter", "Continuer"},
    {&LocalizedText::DROP, "Drop", "Fallen lassen", "Poser"},
    {&LocalizedText::EXAMINE, "Examine", "Untersuchen", "Examiner"},
    {&LocalizedText::FACEHERE, "Face here", "Hierhin drehen", "Regarder dans cette direction"},
    {&LocalizedText::FRIENDCANTADDSELF, "You can't add yourself to your own friend list.", "Sie k\xf6nnen sich selbst nicht auf Ihre Freunde-Liste setzen!", "Vous ne pouvez pas ajouter votre nom \xe0 votre liste d'amis."},
    {&LocalizedText::FRIENDLISTDUPE, " is already on your friend list.", " steht bereits auf Ihrer Freunde-Liste!", " est d\xe9j\xe0 dans votre liste d'amis."},
    {&LocalizedText::FRIENDLISTFULL, "Your friend list is full. Max of 100 for free users, and 200 for members.", "Ihre Freunde-Liste ist voll! Maximale Eintr\xe4ge: Mitglieder 200/freie Spieler 100", "Votre liste d'amis est pleine (100 noms maximum pour la version gratuite et 200 pour les abonn\xe9s)."},
    {&LocalizedText::FRIENDLOGIN, " has logged in.", " loggt sich ein.", " s'est connect\xe9."},
    {&LocalizedText::FRIENDLOGOUT, " has logged out.", " loggt sich aus.", " s'est d\xe9" "connect\xe9."},
    {&LocalizedText::GAME0_LOADING, "RuneScape is loading - please wait...", "RuneScape wird geladen - bitte warten...", "Chargement de RuneScape en cours - veuillez patienter..."},
    {&LocalizedText::HIDDEN, "Hidden", "Versteckt", "Cach\xe9"},
    {&LocalizedText::IGNORECANTADDSELF, "You can't add yourself to your own ignore list.", "Sie k\xf6nnen sich selbst nicht selbst auf Ihre Ignorieren-Liste setzen!", "Vous ne pouvez pas ajouter votre nom \xe0 votre liste noire."},
    {&LocalizedText::IGNORELISTDUPE, " is already on your ignore list.", " steht bereits auf Ihrer Ignorieren-Liste!", " est d\xe9j\xe0 dans votre liste noire."},
    {&LocalizedText::IGNORELISTFULL, "Your ignore list is full. Max of 100 users.", "Ihre Ignorieren-Liste ist voll, Sie k\xf6nnen nur 100 Spieler darauf eintragen.", "Votre liste noire est pleine (100 noms maximum)."},
    {&LocalizedText::LENT_ITEM_RETURN, "Discard", "Ablegen", "Jeter"},
    {&LocalizedText::LEVEL, "level: ", "Stufe: ", "niveau "},
    {&LocalizedText::LOADING, "Loading - please wait.", "Ladevorgang - bitte warten Sie.", "Chargement en cours. Veuillez patienter."},
    {&LocalizedText::LOADINGDOTDOTDOT, "Loading...", "Lade...", "Chargement en cours..."},
    {&LocalizedText::MAINLOAD0, "Allocating memory", "Speicher wird zugewiesen.", "M\xe9moire en cours d'attribution"},
    {&LocalizedText::MAINLOAD0B, "Allocated memory", "Zugewiesener Speicher.", "M\xe9moire attribu\xe9" "e"},
    {&LocalizedText::MAINLOAD10B, "Created gameworld", "Spielwelt erstellt.", "Monde de jeu cr\xe9\xe9"},
    {&LocalizedText::MAINLOAD30, "Connecting to update server", "Verbindung mit Update-Server...", "Connexion au serveur de mise \xe0 jour en cours"},
    {&LocalizedText::MAINLOAD30B, "Connected to update server", "Verbindung zum Update-Server hergestellt.", "Connect\xe9 au serveur de mise \xe0 jour"},
    {&LocalizedText::MAINLOAD40B, "Loaded update list", "Update-Liste geladen.", "Liste des mises \xe0 jour charg\xe9" "e"},
    {&LocalizedText::MAINLOAD45B, "Prepared sound engine", "Musik-Engine vorbereitet.", "Moteur son pr\xe9par\xe9"},
    {&LocalizedText::MAINLOAD50, "Loading fonts - ", "Lade Schrifts\xe4tze - ", "Chargement des polices - "},
    {&LocalizedText::MAINLOAD50B, "Loaded fonts", "Schrifts\xe4tze geladen.", "Polices charg\xe9" "es"},
    {&LocalizedText::MAINLOAD60, "Loading title screen - ", "Lade Titelbild - ", "Chargement de l'\xe9" "cran-titre - "},
    {&LocalizedText::MAINLOAD60B, "Loaded title screen", "Titelbild geladen.", "\xc9" "cran-titre charg\xe9"},
    {&LocalizedText::MAINLOAD65B, "Opened title screen", "Titelbild ge\xf6" "ffnet.", "\xc9" "cran-titre ouvert"},
    {&LocalizedText::MAINLOAD70, "Loading config - ", "Lade Konfiguration - ", "Chargement des fichiers config - "},
    {&LocalizedText::MAINLOAD70B, "Loaded config", "Konfig geladen.", "Fichiers config charg\xe9s"},
    {&LocalizedText::MAINLOAD80, "Loading sprites - ", "Lade Sprites - ", "Chargement des sprites - "},
    {&LocalizedText::MAINLOAD80B, "Loaded sprites", "Sprites geladen.", "Sprites charg\xe9s"},
    {&LocalizedText::MAINLOAD90, "Loading textures - ", "Lade Texturen - ", "Chargement des textures - "},
    {&LocalizedText::MAINLOAD90B, "Loaded textures", "Texturen geladen.", "Textures charg\xe9" "es"},
    {&LocalizedText::MAINLOAD110B, "Loaded input handler", "Eingabeprozedur geladen.", "Gestionnaire de saisie charg\xe9"},
    {&LocalizedText::MAINLOAD120, "Loading wordpack - ", "Lade Wordpack - ", "Chargement du module texte - "},
    {&LocalizedText::MAINLOAD120B, "Loaded wordpack", "Wordpack geladen.", "Module texte charg\xe9"},
    {&LocalizedText::MAINLOAD130, "Loading interfaces - ", "Lade Benutzeroberfl\xe4" "che - ", "Chargement des interfaces - "},
    {&LocalizedText::MAINLOAD130B, "Loaded interfaces", "Benutzeroberfl\xe4" "che geladen.", "Interfaces charg\xe9" "es"},
    {&LocalizedText::MAINLOAD135, "Loading world list data", "Lade Liste der Welten", "Chargement de la liste des serveurs"},
    {&LocalizedText::MAINLOAD135B, "Loaded world list data", "Liste der Welten geladen", "Liste des serveurs charg\xe9" "e"},
    {&LocalizedText::MAINLOAD140, "Starting 3d Library", "Starte 3D-Softwarebibliothek.", "D\xe9marrage de la librairie 3D"},
    {&LocalizedText::MAINLOAD150B, "Started 3d Library", "3D-Softwarebibliothek gestartet.", "Librairie 3D d\xe9marr\xe9" "e"},
    {&LocalizedText::MEMBERS_OBJECT, "Members object", "Gegenstand f\xfcr Mitglieder", "Objet d'abonn\xe9s"},
    {&LocalizedText::MILLION, "M", nullptr, nullptr},
    {&LocalizedText::MILLION_SHORT, "M", nullptr, nullptr},
    {&LocalizedText::MINISEPARATOR, " ", ": ", " "},
    {&LocalizedText::MOREOPTIONS, " more options", " weitere Optionen", " autres options"},
    {&LocalizedText::OK, "Ok", "Okay", "OK"},
    {&LocalizedText::PLEASEWAIT, "Please wait...", "Bitte warten Sie...", "Veuillez patienter..."},
    {&LocalizedText::RATING, "rating: ", "Kampfstufe: ", "classement "},
    {&LocalizedText::REMOVEFRIEND, " from your friend list first.", " zuerst von Ihrer Freunde-Liste!", " de votre liste d'amis."},
    {&LocalizedText::REMOVEIGNORE, " from your ignore list first.", " zuerst von Ihrer Ignorieren-Liste!", " de votre liste noire."},
    {&LocalizedText::REMOVESOCIAL1, "Please remove ", "Bitte entfernen Sie ", "Veuillez commencer par supprimer "},
    {&LocalizedText::REMOVESOCIAL2, "Please remove ", "Bitte entfernen Sie ", "Veuillez commencer par supprimer "},
    {&LocalizedText::SELECT, "Select", "Ausw\xe4hlen", "S\xe9lectionner"},
    {&LocalizedText::SKILL, "skill: ", "Fertigkeit: ", "comp\xe9tence "},
    {&LocalizedText::TAKE, "Take", "Nehmen", "Prendre"},
    {&LocalizedText::THOUSAND, "K", "T", "K"},
    {&LocalizedText::THOUSAND_SHORT, "K", "T", "K"},
    {&LocalizedText::TRADEREQ, "wishes to trade with you.", "m\xf6" "chte mit Ihnen handeln.", "voudrait faire un \xe9" "change avec vous."},
    {&LocalizedText::UNABLETOFIND, "Unable to find ", "Spieler kann nicht gefunden werden: ", "Impossible de trouver "},
    {&LocalizedText::USE, "Use", "Benutzen", "Utiliser"},
    {&LocalizedText::WALKHERE, "Walk here", "Hierhin gehen", "Atteindre"},
    {&LocalizedText::STABLE_CHATCOL0, "yellow:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL1, "red:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL2, "green:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL3, "cyan:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL4, "purple:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL5, "white:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL6, "flash1:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL7, "flash2:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL8, "flash3:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL9, "glow1:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL10, "glow2:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATCOL11, "glow3:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATEFFECT1, "wave:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATEFFECT2, "wave2:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATEFFECT3, "shake:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATEFFECT4, "scroll:", nullptr, nullptr},
    {&LocalizedText::STABLE_CHATEFFECTC5, "slide:", nullptr, nullptr},
};

} // namespace

int LocalizedText::languageId(const Text& code) {
    static const char* const CODES[] = {"en", "de", "fr", "pt"};
    for (int i = 0; i < 4; i++) {
        if (code.equalsIgnoreCase(CODES[i])) return i;
    }
    return -1;
}

void LocalizedText::setLanguage(int languageId) {
    if (languageId < 0 || languageId > 2) throw jvm::RuntimeException();
    for (const Phrase& p : PHRASES) {
        const char* translation = languageId == 1 ? p.german : languageId == 2 ? p.french : nullptr;
        *p.text = translation != nullptr ? translation : p.english;
    }
}

} // namespace rt4
