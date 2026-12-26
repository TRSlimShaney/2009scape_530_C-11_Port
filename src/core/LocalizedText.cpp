#include "core/LocalizedText.h"

#include "core/Errors.h"

namespace rt4 {

namespace {

const int COUNT = (int)Phrase::COUNT;

// In the order of Phrase. Without a translation the English one is used.
const struct { Phrase phrase; const char *english, *german, *french; } PHRASES[COUNT] = {
    {Phrase::ATTACK, "Attack", "Angreifen", "Attaquer"},
    {Phrase::ATTEMPT_TO_REESTABLISH, "Please wait - attempting to reestablish.", "Bitte warten Sie - es wird versucht, die Verbindung wiederherzustellen.", "Veuillez patienter - tentative de r\xe9tablissement."},
    {Phrase::CANCEL, "Cancel", "Abbrechen", "Annuler"},
    {Phrase::CHATCOL0, "yellow:", "gelb:", "jaune:"},
    {Phrase::CHATCOL1, "red:", "rot:", "rouge:"},
    {Phrase::CHATCOL2, "green:", "gr\xfcn:", "vert:"},
    {Phrase::CHATCOL3, "cyan:", "blaugr\xfcn:", "cyan:"},
    {Phrase::CHATCOL4, "purple:", "lila:", "violet:"},
    {Phrase::CHATCOL5, "white:", "weiss:", "blanc:"},
    {Phrase::CHATCOL6, "flash1:", "blinken1:", "clignotant1:"},
    {Phrase::CHATCOL7, "flash2:", "blinken2:", "clignotant2:"},
    {Phrase::CHATCOL8, "flash3:", "blinken3:", "clignotant3:"},
    {Phrase::CHATCOL9, "glow1:", "leuchten1:", "brillant1:"},
    {Phrase::CHATCOL10, "glow2:", "leuchten2:", "brillant2:"},
    {Phrase::CHATCOL11, "glow3:", "leuchten3:", "brillant3:"},
    {Phrase::CHATEFFECT1, "wave:", "welle:", "ondulation:"},
    {Phrase::CHATEFFECT2, "wave2:", "welle2:", "ondulation2:"},
    {Phrase::CHATEFFECT3, "shake:", "sch\xfctteln:", "tremblement:"},
    {Phrase::CHATEFFECT4, "scroll:", "scrollen:", "d\xe9roulement:"},
    {Phrase::CHATEFFECT5, "slide:", "gleiten:", "glissement:"},
    {Phrase::CHECKING_FOR_UPDATES, "Checking for updates - ", "Suche nach Updates - ", "V\xe9rification des mises \xe0 jour - "},
    {Phrase::CHOOSE_OPTION, "Choose Option", "W\xe4hlen Sie eine Option", "Choisir une option"},
    {Phrase::CLOSE, "Close", "Schlie\xdf" "en", "Fermer"},
    {Phrase::CONLOST, "Connection lost.", "Verbindung abgebrochen.", "Connexion perdue."},
    {Phrase::CONTINUE, "Continue", "Weiter", "Continuer"},
    {Phrase::DROP, "Drop", "Fallen lassen", "Poser"},
    {Phrase::EXAMINE, "Examine", "Untersuchen", "Examiner"},
    {Phrase::FACEHERE, "Face here", "Hierhin drehen", "Regarder dans cette direction"},
    {Phrase::FRIENDCANTADDSELF, "You can't add yourself to your own friend list.", "Sie k\xf6nnen sich selbst nicht auf Ihre Freunde-Liste setzen!", "Vous ne pouvez pas ajouter votre nom \xe0 votre liste d'amis."},
    {Phrase::FRIENDLISTDUPE, " is already on your friend list.", " steht bereits auf Ihrer Freunde-Liste!", " est d\xe9j\xe0 dans votre liste d'amis."},
    {Phrase::FRIENDLISTFULL, "Your friend list is full. Max of 100 for free users, and 200 for members.", "Ihre Freunde-Liste ist voll! Maximale Eintr\xe4ge: Mitglieder 200/freie Spieler 100", "Votre liste d'amis est pleine (100 noms maximum pour la version gratuite et 200 pour les abonn\xe9s)."},
    {Phrase::FRIENDLOGIN, " has logged in.", " loggt sich ein.", " s'est connect\xe9."},
    {Phrase::FRIENDLOGOUT, " has logged out.", " loggt sich aus.", " s'est d\xe9" "connect\xe9."},
    {Phrase::GAME0_LOADING, "RuneScape is loading - please wait...", "RuneScape wird geladen - bitte warten...", "Chargement de RuneScape en cours - veuillez patienter..."},
    {Phrase::HIDDEN, "Hidden", "Versteckt", "Cach\xe9"},
    {Phrase::IGNORECANTADDSELF, "You can't add yourself to your own ignore list.", "Sie k\xf6nnen sich selbst nicht selbst auf Ihre Ignorieren-Liste setzen!", "Vous ne pouvez pas ajouter votre nom \xe0 votre liste noire."},
    {Phrase::IGNORELISTDUPE, " is already on your ignore list.", " steht bereits auf Ihrer Ignorieren-Liste!", " est d\xe9j\xe0 dans votre liste noire."},
    {Phrase::IGNORELISTFULL, "Your ignore list is full. Max of 100 users.", "Ihre Ignorieren-Liste ist voll, Sie k\xf6nnen nur 100 Spieler darauf eintragen.", "Votre liste noire est pleine (100 noms maximum)."},
    {Phrase::LENT_ITEM_RETURN, "Discard", "Ablegen", "Jeter"},
    {Phrase::LEVEL, "level: ", "Stufe: ", "niveau "},
    {Phrase::LOADING, "Loading - please wait.", "Ladevorgang - bitte warten Sie.", "Chargement en cours. Veuillez patienter."},
    {Phrase::LOADINGDOTDOTDOT, "Loading...", "Lade...", "Chargement en cours..."},
    {Phrase::MAINLOAD0, "Allocating memory", "Speicher wird zugewiesen.", "M\xe9moire en cours d'attribution"},
    {Phrase::MAINLOAD0B, "Allocated memory", "Zugewiesener Speicher.", "M\xe9moire attribu\xe9" "e"},
    {Phrase::MAINLOAD10B, "Created gameworld", "Spielwelt erstellt.", "Monde de jeu cr\xe9\xe9"},
    {Phrase::MAINLOAD30, "Connecting to update server", "Verbindung mit Update-Server...", "Connexion au serveur de mise \xe0 jour en cours"},
    {Phrase::MAINLOAD30B, "Connected to update server", "Verbindung zum Update-Server hergestellt.", "Connect\xe9 au serveur de mise \xe0 jour"},
    {Phrase::MAINLOAD40B, "Loaded update list", "Update-Liste geladen.", "Liste des mises \xe0 jour charg\xe9" "e"},
    {Phrase::MAINLOAD45B, "Prepared sound engine", "Musik-Engine vorbereitet.", "Moteur son pr\xe9par\xe9"},
    {Phrase::MAINLOAD50, "Loading fonts - ", "Lade Schrifts\xe4tze - ", "Chargement des polices - "},
    {Phrase::MAINLOAD50B, "Loaded fonts", "Schrifts\xe4tze geladen.", "Polices charg\xe9" "es"},
    {Phrase::MAINLOAD60, "Loading title screen - ", "Lade Titelbild - ", "Chargement de l'\xe9" "cran-titre - "},
    {Phrase::MAINLOAD60B, "Loaded title screen", "Titelbild geladen.", "\xc9" "cran-titre charg\xe9"},
    {Phrase::MAINLOAD65B, "Opened title screen", "Titelbild ge\xf6" "ffnet.", "\xc9" "cran-titre ouvert"},
    {Phrase::MAINLOAD70, "Loading config - ", "Lade Konfiguration - ", "Chargement des fichiers config - "},
    {Phrase::MAINLOAD70B, "Loaded config", "Konfig geladen.", "Fichiers config charg\xe9s"},
    {Phrase::MAINLOAD80, "Loading sprites - ", "Lade Sprites - ", "Chargement des sprites - "},
    {Phrase::MAINLOAD80B, "Loaded sprites", "Sprites geladen.", "Sprites charg\xe9s"},
    {Phrase::MAINLOAD90, "Loading textures - ", "Lade Texturen - ", "Chargement des textures - "},
    {Phrase::MAINLOAD90B, "Loaded textures", "Texturen geladen.", "Textures charg\xe9" "es"},
    {Phrase::MAINLOAD110B, "Loaded input handler", "Eingabeprozedur geladen.", "Gestionnaire de saisie charg\xe9"},
    {Phrase::MAINLOAD120, "Loading wordpack - ", "Lade Wordpack - ", "Chargement du module texte - "},
    {Phrase::MAINLOAD120B, "Loaded wordpack", "Wordpack geladen.", "Module texte charg\xe9"},
    {Phrase::MAINLOAD130, "Loading interfaces - ", "Lade Benutzeroberfl\xe4" "che - ", "Chargement des interfaces - "},
    {Phrase::MAINLOAD130B, "Loaded interfaces", "Benutzeroberfl\xe4" "che geladen.", "Interfaces charg\xe9" "es"},
    {Phrase::MAINLOAD135, "Loading world list data", "Lade Liste der Welten", "Chargement de la liste des serveurs"},
    {Phrase::MAINLOAD135B, "Loaded world list data", "Liste der Welten geladen", "Liste des serveurs charg\xe9" "e"},
    {Phrase::MAINLOAD140, "Starting 3d Library", "Starte 3D-Softwarebibliothek.", "D\xe9marrage de la librairie 3D"},
    {Phrase::MAINLOAD150B, "Started 3d Library", "3D-Softwarebibliothek gestartet.", "Librairie 3D d\xe9marr\xe9" "e"},
    {Phrase::MEMBERS_OBJECT, "Members object", "Gegenstand f\xfcr Mitglieder", "Objet d'abonn\xe9s"},
    {Phrase::MILLION, "M", nullptr, nullptr},
    {Phrase::MILLION_SHORT, "M", nullptr, nullptr},
    {Phrase::MINISEPARATOR, " ", ": ", " "},
    {Phrase::MOREOPTIONS, " more options", " weitere Optionen", " autres options"},
    {Phrase::OK, "Ok", "Okay", "OK"},
    {Phrase::PLEASEWAIT, "Please wait...", "Bitte warten Sie...", "Veuillez patienter..."},
    {Phrase::RATING, "rating: ", "Kampfstufe: ", "classement "},
    {Phrase::REMOVEFRIEND, " from your friend list first.", " zuerst von Ihrer Freunde-Liste!", " de votre liste d'amis."},
    {Phrase::REMOVEIGNORE, " from your ignore list first.", " zuerst von Ihrer Ignorieren-Liste!", " de votre liste noire."},
    {Phrase::REMOVESOCIAL1, "Please remove ", "Bitte entfernen Sie ", "Veuillez commencer par supprimer "},
    {Phrase::REMOVESOCIAL2, "Please remove ", "Bitte entfernen Sie ", "Veuillez commencer par supprimer "},
    {Phrase::SELECT, "Select", "Ausw\xe4hlen", "S\xe9lectionner"},
    {Phrase::SKILL, "skill: ", "Fertigkeit: ", "comp\xe9tence "},
    {Phrase::TAKE, "Take", "Nehmen", "Prendre"},
    {Phrase::THOUSAND, "K", "T", "K"},
    {Phrase::THOUSAND_SHORT, "K", "T", "K"},
    {Phrase::TRADEREQ, "wishes to trade with you.", "m\xf6" "chte mit Ihnen handeln.", "voudrait faire un \xe9" "change avec vous."},
    {Phrase::UNABLETOFIND, "Unable to find ", "Spieler kann nicht gefunden werden: ", "Impossible de trouver "},
    {Phrase::USE, "Use", "Benutzen", "Utiliser"},
    {Phrase::WALKHERE, "Walk here", "Hierhin gehen", "Atteindre"},
    {Phrase::STABLE_CHATCOL0, "yellow:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL1, "red:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL2, "green:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL3, "cyan:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL4, "purple:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL5, "white:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL6, "flash1:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL7, "flash2:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL8, "flash3:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL9, "glow1:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL10, "glow2:", nullptr, nullptr},
    {Phrase::STABLE_CHATCOL11, "glow3:", nullptr, nullptr},
    {Phrase::STABLE_CHATEFFECT1, "wave:", nullptr, nullptr},
    {Phrase::STABLE_CHATEFFECT2, "wave2:", nullptr, nullptr},
    {Phrase::STABLE_CHATEFFECT3, "shake:", nullptr, nullptr},
    {Phrase::STABLE_CHATEFFECT4, "scroll:", nullptr, nullptr},
    {Phrase::STABLE_CHATEFFECTC5, "slide:", nullptr, nullptr},
};

Text s_texts[COUNT];  // in the chosen language

} // namespace

const Text& LocalizedText::of(Phrase phrase) { return s_texts[(int)phrase]; }

int LocalizedText::languageId(const Text& code) {
    static const char* const CODES[] = {"en", "de", "fr", "pt"};
    for (int i = 0; i < 4; i++) {
        if (code.equalsIgnoreCase(CODES[i])) return i;
    }
    return -1;
}

void LocalizedText::setLanguage(int languageId) {
    if (languageId < 0 || languageId > 2) throw Error();
    for (int i = 0; i < COUNT; i++) {
        const auto& p = PHRASES[i];
        if ((int)p.phrase != i) throw StateError();
        const char* const translation = languageId == 1 ? p.german : languageId == 2 ? p.french : nullptr;
        s_texts[i] = translation != nullptr ? translation : p.english;
    }
}

} // namespace rt4
