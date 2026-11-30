#pragma once

// Tchiskibidi STYLE plugins: what each style contains (instruments, sounds to choose from,
// the three big knobs and their explanations). Strings are UTF-8 (compile with /utf-8 on Windows).

#include "TchiskibidiStyleDSP.h"

namespace tstyle
{
enum class StyleId { Botanica = 0, WestCoast, Rnb, NeoSoul, Trap };
constexpr int kLayers = 6;    // 0 drums, 1 bass, 2 keys, 3 pads, 4 percussion, 5 lead / fx / nature
constexpr int kSounds = 4;    // sounds to choose from for each instrument

struct DrumKit { const char* name; const char* desc; KickP kick; SnareP snare; int clapLayer; HatP hat; };
struct BassVar { const char* name; const char* desc; BassP p; };
struct KeysVar { const char* name; const char* desc; KeysP p; };
struct PadVar  { const char* name; const char* desc; int model; float bright; };
struct PercVar { const char* name; const char* desc; int model; float tone; };
struct FxVar   { const char* name; const char* desc; int kind; };

struct StyleDef
{
    StyleId id;
    const char* title;        // shown big in the plugin
    const char* subtitle;
    const char* layerNames[kLayers];
    DrumKit kits[kSounds];
    BassVar bass[kSounds];
    KeysVar keys[kSounds];
    PadVar pads[kSounds];
    PercVar percs[kSounds];
    FxVar fx[kSounds];
    const char* macroNames[3];
    const char* macroHelp[3];
    float macroDefaults[3];
    const char* doseNames[3];
    const char* doseHelp[3];
    int defaultMask, defaultRoot;
    float swingMax;           // how much swing GROOVE can give
};

inline int maskOf (std::initializer_list<int> pcs) { int m = 0; for (int p : pcs) m |= 1 << (p % 12); return m; }

inline const StyleDef& styleDef (StyleId id)
{
    static const StyleDef defs[5] = {
    //================================================================= BOTANICA
    { StyleId::Botanica, "Botanica", "herbier.glitch",
      { "Batterie", "Basse", "Kalimba", "Souffle", "Graines", "Nature" },
      { { "Bois", "kick feutré, caisse claire cassée, clics de bois", { 150, 45, 36, 7.5f, 0.3f, 0.0f }, { 3, 195, 2100, 15, 1.0f }, -1, { 1, 2000, 60 } },
        { "Terre", "kick profond, clap de bois, shaker", { 120, 40, 28, 5.5f, 0.2f, 0.2f }, { 1, 0, 1500, 12, 1.0f }, -1, { 2, 6000, 30 } },
        { "Cassé", "tout est un peu détruit", { 170, 50, 45, 9.0f, 0.4f, 0.5f }, { 3, 230, 2600, 18, 1.2f }, 1, { 3, 7500, 70 } },
        { "Doux", "kick rond, rim, balais", { 110, 48, 30, 8.0f, 0.1f, 0.0f }, { 2, 0, 1900, 30, 1.0f }, -1, { 2, 5000, 25 } } },
      { { "Wobble", "basse qui fait wouwou", { 0, 260, 2.0f, 0, 0.6f, 0.03f, 0.0f, 0 } },
        { "Wobble lent", "wouwou plus large, plus rond", { 0, 200, 1.6f, 0, 0.4f, 0.05f, 0.0f, 0 } },
        { "Sub rond", "basse ronde et propre", { 2, 500, 0.8f, 0, 0, 0.02f, 0.0f, 1.5f } },
        { "Grinçante", "deux scies désaccordées", { 4, 420, 1.5f, 2.0f, 0, 0.03f, 0.4f, 0 } } },
      { { "Kalimba", "piano à pouces", { 0, 2.3f, 0.5f } }, { "Marimba", "lames de bois", { 7, 3.2f, 0.5f } },
        { "Pluck bois", "corde pincée", { 2, 1.2f, 0.4f } }, { "Verre", "cloche de verre", { 3, 1.6f, 0.6f } } },
      { { "Souffle", "nappe de souffle", 0, 0.5f }, { "Flûtes", "chœur doux « ouh »", 2, 0.4f },
        { "Nappe chaude", "synthé chaud", 5, 0.35f }, { "Verre", "nappe cristalline", 6, 0.6f } },
      { { "Graines", "grains qui crépitent", 7, 1.0f }, { "Bâton de pluie", "longs bâtons de pluie", 10, 1.0f },
        { "Bongos bois", "petites percus jouées", 3, 1.1f }, { "Clave", "clave de bois", 5, 1.0f } },
      { { "Pluie", "pluie et gouttes", 0 }, { "Oiseaux", "chants d'oiseaux", 1 }, { "Ruisseau", "eau qui coule", 2 }, { "Nuit", "grillons et grenouilles", 3 } },
      { "GROOVE", "AMBIANCE", "GLITCH" },
      { "GROOVE : plus tu tournes, plus le rythme se balance (swing).",
        "AMBIANCE : son plus doux et plus chaud, plus d'espace (réverb) et plus de nature autour.",
        "GLITCH : coupures qui bégaient et son dégradé façon bug numérique. À 0, plus de glitch." },
      { 0.5f, 0.5f, 0.4f },
      { "Une graine", "Une pousse", "Une forêt" },
      { "Juste des petites touches : percus, kalimba et nature autour de ta musique.",
        "Tout le groupe joue avec toi.",
        "Plus dense : plus de notes, plus de roulements, plus de glitch." },
      maskOf ({ 0, 3, 7, 10 }), 0, 0.32f },

    //================================================================= WEST COAST
    { StyleId::WestCoast, "West Coast", "g-funk edition",
      { "Batterie", "Basse", "Keys", "Cordes", "Percus", "Lead" },
      { { "G-Funk", "kick sec, snare + clap, charley serré", { 170, 48, 40, 8.0f, 0.4f, 0.2f }, { 0, 200, 2300, 16, 1.0f }, 1, { 0, 7500, 55 } },
        { "Lowrider", "kick plus grave, rim + clap", { 140, 42, 30, 6.0f, 0.3f, 0.1f }, { 2, 0, 1800, 30, 1.0f }, 1, { 0, 6500, 40 } },
        { "Westside 808", "kick 808 long, clap", { 130, 40, 22, 2.5f, 0.2f, 0.2f }, { 1, 0, 1300, 13, 1.0f }, -1, { 3, 8000, 60 } },
        { "Live", "batterie jouée, charley ouvert", { 160, 52, 36, 9.0f, 0.3f, 0.0f }, { 0, 185, 2000, 12, 1.1f }, -1, { 0, 6000, 22 } } },
      { { "Moog glide", "synthé basse qui glisse", { 1, 300, 2.5f, 4.0f, 0, 0.06f, 0.2f, 0 } },
        { "Synth sub", "sub rond et chaud", { 1, 220, 1.2f, 2.0f, 0, 0.04f, 0.0f, 0 } },
        { "Funk doigt", "basse jouée au doigt", { 2, 700, 0.8f, 0, 0, 0.0f, 0.1f, 2.0f } },
        { "808", "808 qui glisse", { 3, 0, 0, 0, 0, 0.05f, 0.25f, 0.8f } } },
      { { "Rhodes", "piano électrique funky", { 1, 1.6f, 0.5f } }, { "Clavi funk", "clavinet qui claque", { 6, 6.0f, 0.6f } },
        { "Piano", "piano sec", { 5, 2.0f, 0.5f } }, { "Orgue", "orgue chaud", { 4, 0.3f, 0.5f } } },
      { { "Cordes funk", "cordes chaudes", 1, 0.45f }, { "Synth chaud", "nappe synthé", 5, 0.4f },
        { "Chœur", "voix « aah »", 2, 0.4f }, { "Orgue", "nappe d'orgue", 3, 0.5f } },
      { { "Shaker", "shaker en 16e", 0, 1.0f }, { "Tambourin", "tambourin sur les temps", 1, 1.0f },
        { "Claps", "claps doublés", 9, 1.0f }, { "Congas", "congas funky", 2, 1.0f } },
      { { "Sifflement", "sifflement aigu qui glisse", 0 }, { "Talkbox", "voix robot funky", 1 }, { "Lead carré", "synthé carré rétro", 2 }, { "Moog lead", "lead moog gras", 3 } },
      { "BOUNCE", "SOLEIL", "FUNK" },
      { "BOUNCE : le rebond du groove (swing). Plus tu tournes, plus ça balance.",
        "SOLEIL : son plus chaud et vintage, plus d'espace.",
        "FUNK : effet « wah » sur les keys et le lead, qui s'ouvre et se ferme en rythme." },
      { 0.55f, 0.5f, 0.35f },
      { "Une touche", "Moitié-moitié", "À fond" },
      { "Quelques détails G-funk autour de ta musique : percus, lead, groove.",
        "Le groupe West Coast joue avec tes pistes.",
        "Toute la prod G-funk, plus de notes et de variations." },
      maskOf ({ 9, 0, 4, 7 }), 9, 0.3f },

    //================================================================= R&B
    { StyleId::Rnb, "R&B", "after midnight",
      { "Batterie", "Basse", "Piano", "Nappes", "Percus", "Voix" },
      { { "Moderne", "kick rond, rim, charley souple", { 130, 45, 30, 6.0f, 0.2f, 0.0f }, { 2, 0, 1900, 28, 1.0f }, -1, { 0, 8000, 70 } },
        { "90s", "groove 90s, snare claquante", { 160, 48, 38, 8.0f, 0.3f, 0.1f }, { 0, 210, 2400, 14, 1.0f }, -1, { 0, 7000, 45 } },
        { "Trap&B", "kick 808, clap, charley métal", { 125, 38, 20, 2.2f, 0.2f, 0.15f }, { 1, 0, 1400, 12, 1.0f }, -1, { 3, 8500, 65 } },
        { "Minimal", "presque rien, très doux", { 110, 45, 30, 9.0f, 0.1f, 0.0f }, { 2, 0, 2100, 40, 0.8f }, -1, { 2, 6000, 30 } } },
      { { "Sub chaud", "sub rond", { 2, 400, 0.7f, 0, 0, 0.03f, 0.0f, 0.6f } },
        { "Basse doigt", "basse jouée", { 2, 900, 0.8f, 0, 0, 0.0f, 0.1f, 1.4f } },
        { "808 douce", "808 longue et douce", { 3, 0, 0, 0, 0, 0.06f, 0.05f, 0.6f } },
        { "Synth rond", "synthé basse soyeux", { 1, 260, 1.0f, 1.5f, 0, 0.05f, 0.0f, 0 } } },
      { { "Piano électrique", "rhodes doux", { 1, 1.1f, 0.35f } }, { "Piano", "piano feutré", { 5, 1.5f, 0.35f } },
        { "Cloches", "cloches douces", { 3, 1.3f, 0.4f } }, { "Pluck doux", "corde pincée", { 2, 1.0f, 0.3f } } },
      { { "Aérien", "cordes aériennes", 1, 0.3f }, { "Chœurs", "chœurs « ooh »", 2, 0.35f },
        { "Soyeux", "synthé soyeux", 5, 0.3f }, { "Orgue doux", "orgue feutré", 3, 0.3f } },
      { { "Finger snaps", "claquements de doigts", 4, 1.0f }, { "Triangle", "petit triangle", 8, 1.0f },
        { "Shaker doux", "shaker léger", 0, 0.8f }, { "Claps", "claps", 9, 1.0f } },
      { { "Ooh", "voix « ooh » découpées", 0 }, { "Aah", "voix « aah »", 1 }, { "Hachées", "voix hachées rapides", 2 }, { "Reverse", "voix à l'envers", 3 } },
      { "GROOVE", "NUIT", "VELOURS" },
      { "GROOVE : le balancement du rythme (swing).",
        "NUIT : son plus doux et plus profond, plus d'espace.",
        "VELOURS : chorus et réverb soyeuse sur le piano, les nappes et les voix." },
      { 0.45f, 0.55f, 0.45f },
      { "Une touche", "Moitié-moitié", "À fond" },
      { "Quelques touches R&B : percus, voix, nappes.",
        "Le groupe R&B joue avec toi.",
        "Toute la prod, plus dense." },
      maskOf ({ 5, 9, 0, 4 }), 5, 0.28f },

    //================================================================= NEO SOUL
    { StyleId::NeoSoul, "Neo Soul", "modèle ns-74",
      { "Batterie", "Basse", "Keys", "Nappes", "Percus", "Mélodie" },
      { { "Dilla", "groove ivre, ghost notes", { 140, 46, 32, 7.0f, 0.25f, 0.1f }, { 0, 190, 2000, 16, 1.0f }, -1, { 0, 6500, 45 } },
        { "Jazz", "balais et ride", { 120, 48, 30, 9.0f, 0.1f, 0.0f }, { 0, 180, 3000, 9, 0.7f }, -1, { 2, 7000, 20 } },
        { "Vintage", "batterie poussiéreuse", { 150, 50, 36, 8.0f, 0.3f, 0.3f }, { 3, 200, 1800, 14, 1.0f }, -1, { 0, 5000, 40 } },
        { "Live", "batterie jouée, rim", { 155, 50, 36, 8.5f, 0.3f, 0.0f }, { 2, 0, 2000, 26, 1.0f }, -1, { 0, 6000, 50 } } },
      { { "Ronde", "basse ronde au doigt", { 2, 650, 0.8f, 0, 0, 0.0f, 0.1f, 1.2f } },
        { "Synth sub", "sub synthé", { 1, 240, 1.0f, 1.5f, 0, 0.05f, 0.0f, 0 } },
        { "Contrebasse", "contrebasse douce", { 2, 420, 0.7f, 0, 0, 0.0f, 0.0f, 2.5f } },
        { "Moog", "moog chaud", { 1, 350, 2.0f, 3.0f, 0, 0.05f, 0.15f, 0 } } },
      { { "Rhodes", "rhodes et accords riches", { 1, 1.3f, 0.45f } }, { "Wurli", "wurlitzer qui mord", { 8, 1.6f, 0.55f } },
        { "Piano", "piano jazz", { 5, 1.4f, 0.45f } }, { "Orgue", "orgue B3", { 4, 0.3f, 0.6f } } },
      { { "Orgue doux", "orgue feutré", 3, 0.35f }, { "Cordes", "cordes feutrées", 1, 0.3f },
        { "Chœur", "chœur soul", 2, 0.35f }, { "Synth chaud", "nappe chaude", 5, 0.3f } },
      { { "Congas", "congas", 2, 1.0f }, { "Shaker", "shaker", 0, 0.9f }, { "Tambourin", "tambourin", 1, 0.9f }, { "Bongos", "bongos", 3, 1.0f } },
      { { "Vinyle", "craquements de vinyle", 0 }, { "Flûte", "flûte jazzy", 1 }, { "Vibraphone", "vibraphone", 2 }, { "Bande", "souffle de bande", 3 } },
      { "SWING", "CHALEUR", "RETARD" },
      { "SWING : le balancement du rythme.",
        "CHALEUR : son plus chaud et vintage, plus d'espace et de craquements.",
        "RETARD : la caisse claire, la basse et les accords jouent un peu en retard, comme J Dilla, et le son ondule comme une vieille bande." },
      { 0.55f, 0.5f, 0.45f },
      { "Une touche", "Moitié-moitié", "À fond" },
      { "Quelques touches soul : percus, mélodie, nappes.",
        "Le groupe soul joue avec toi.",
        "Toute la prod, plus de notes." },
      maskOf ({ 2, 5, 9, 0, 4 }), 2, 0.34f },

    //================================================================= TRAP
    { StyleId::Trap, "TRAP", "808 // atlanta",
      { "Batterie", "808", "Mélodie", "Nappes", "Percus", "FX" },
      { { "Atlanta", "kick sec, clap, charley métal", { 180, 50, 45, 9.0f, 0.4f, 0.3f }, { 1, 0, 1400, 11, 1.0f }, -1, { 3, 8500, 75 } },
        { "Dark", "kick profond, snare lourde", { 150, 42, 30, 6.0f, 0.3f, 0.4f }, { 0, 180, 1800, 10, 1.2f }, 1, { 3, 9000, 85 } },
        { "Drill", "rythme drill", { 170, 48, 40, 8.0f, 0.4f, 0.2f }, { 0, 220, 2600, 13, 1.0f }, -1, { 3, 9000, 90 } },
        { "Rage", "tout saturé", { 190, 50, 50, 8.0f, 0.5f, 0.9f }, { 1, 0, 1600, 10, 1.3f }, 0, { 3, 8000, 70 } } },
      { { "808 glissée", "808 qui glisse", { 3, 0, 0, 0, 0, 0.07f, 0.3f, 0.35f } },
        { "808 sale", "808 saturée", { 3, 0, 0, 0, 0, 0.06f, 0.9f, 0.35f } },
        { "Sub pur", "sub très propre", { 3, 0, 0, 0, 0, 0.05f, 0.0f, 0.5f } },
        { "Reese", "basse reese sombre", { 4, 300, 1.2f, 1.0f, 0, 0.04f, 0.3f, 0 } } },
      { { "Cloches", "cloches mineures", { 3, 1.2f, 0.5f } }, { "Pluck sombre", "pluck sombre", { 2, 1.1f, 0.3f } },
        { "Piano sombre", "piano grave", { 5, 1.2f, 0.3f } }, { "Orgue sombre", "orgue", { 4, 0.3f, 0.35f } } },
      { { "Chœurs sombres", "chœurs", 2, 0.3f }, { "Nappe mineure", "nappe carrée sombre", 4, 0.3f },
        { "Cordes", "cordes", 1, 0.3f }, { "Glacé", "nappe de verre", 6, 0.5f } },
      { { "Percus métal", "percus métal", 6, 1.0f }, { "Rim", "rim", 5, 1.0f }, { "Snaps", "claquements", 4, 1.0f }, { "Shaker", "shaker", 0, 1.0f } },
      { { "Montées", "montées de bruit", 0 }, { "Reverse", "cymbale à l'envers", 1 }, { "Impacts", "boum en début de phrase", 2 }, { "Sirène", "sirène", 3 } },
      { "ROLLS", "SOMBRE", "SATURE" },
      { "ROLLS : la quantité de roulements de charley (les « trrrr »).",
        "SOMBRE : son plus sombre et profond, plus d'espace.",
        "SATURE : la 808 et le son entier saturent, et les nappes respirent avec le kick." },
      { 0.5f, 0.45f, 0.35f },
      { "Une touche", "Moitié-moitié", "À fond" },
      { "Quelques touches trap : charleys, percus, FX.",
        "La prod trap joue avec toi.",
        "Tout à fond, plus de rolls et de 808." },
      maskOf ({ 6, 9, 1 }), 6, 0.0f } };
    return defs[(int) id];
}
} // namespace tstyle
