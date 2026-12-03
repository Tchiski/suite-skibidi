# Tchiskibidi Suite

Suite de plugins audio maison, en VST3 et AU, qui marche dans Ableton, FL Studio, Logic, Reaper, Bitwig…

| Plugin | Inspiré de | Ce qu'il fait |
|---|---|---|
| **Tchiskibidi Master** | LeMaster, Ozone | Mastering complet en un plugin, avec bouton AUTO |
| **Tchiskibidi Mix** | Neutron | Tout le traitement d'une piste : EQ, compresseur, transitoires, exciteur, clipper |
| **Tchiskibidi Vocal** | Nectar | Chaîne voix complète : autotune, auto-level, de-esser, EQ, comp, saturation, doubleur, delay, reverb |
| **Tchiskibidi Clean** | RX | Nettoyage : débruiteur, anti-ronflette, anti-clics |
| **Tchiskibidi Space** | – | Écho façon bande + reverb |

---|---|---|
| **Tchiskibidi Space** | v0.1 | Écho stéréo façon bande + reverb |
| Distortion | à venir | |
| Filter | à venir | |
| EQ | à venir | |
| Synth | à venir | |

---

## Nouveautés v0.3 (toute la suite)

- **Ciel animé** derrière chaque plugin, avec sa couleur : Space (mauve/rose/bleu), Mix (vert), Vocal (bleu nuit),
  Clean (turquoise), Master (rouge/orange). Les nébuleuses pulsent avec la musique et les yeux s'ouvrent sur les passages forts.
- **Petits « i »** à côté de chaque module : laisse la souris dessus pour lire l'explication.
- **Roue de réglages** (en haut à droite) : couper les animations, fluidité (Éco / Normale / Fluide), ciel réactif ou non,
  bulles d'info, taille de la fenêtre, réinitialiser le plugin. Ces réglages valent pour tous les plugins Tchiskibidi.
  En plus : **Master** → qualité du limiteur (Éco 2x / Haute 4x), **Vocal** → type de voix pour l'autotune.
- **Space** : pad XY (temps / répétitions), échos en bulles (ping-pong visible), réverb en nébuleuse.
- **Mix** : EQ à attraper à la souris, bouton **PARAM / MULTI** (EQ 10 bandes), courbe du compresseur, avant/après des transitoires.
- **Vocal** : piano roll de l'autotune (ta voix en blanc, la voix corrigée en turquoise), le « S » du de-esser qui s'allume.
- **Clean** : anneau de progression autour de LEARN, la mascotte qui écoute.
- **Master** : jauge LUFS autour de la mascotte, vectorscope stéréo, curseur **SPICE MOI ÇA BABY** qui dose tout le master.
- **Moins de CPU** : calculs de volume accélérés, autotune et Clean qui ne calculent rien d'inutile quand ils sont éteints.

## Tchiskibidi Master : mode d'emploi

À mettre **en dernier** sur ta piste Master.

1. Choisis un **preset** (Rap / Trap, Pop / Voix, Club…) ou garde « Défaut ».
2. Choisis ta **CIBLE** sous le bouton AUTO : *Streaming -14* (Spotify, Deezer…), *Fort -10* (rap actuel), *Club -8*…
3. Appuie sur **AUTO** et lance la partie la plus forte de ton son pendant 10 à 20 secondes : le Master règle tout seul le
   gain du limiteur pour atteindre la cible. Le compteur **LUFS S** affiche « OK » quand c'est bon. Coupe AUTO ensuite.
4. Ajuste à l'oreille et compare avec **BYPASS**. Avec **MATCH** activé, l'original est joué au même volume, ce qui permet
   de comparer honnêtement (plus fort paraît toujours meilleur).

| Module | Réglages |
|---|---|
| **Spectral** | Équilibre tonal automatique : compare ton son à l'équilibre d'un master moderne et corrige doucement. *Amount* règle la force. La courbe montre ce qui est corrigé. |
| **Comp** | *Glue* : compresseur 3 bandes (L/M/H) qui « colle » le mix. *Detail* : remonte les petits détails (compression vers le haut). |
| **EQ** | *Bass* (80 Hz) et *Air* (12 kHz). |
| **Stereo** | *Width* : largeur stéréo. *Bass mono* : met les basses (sous 120 Hz) en mono, indispensable en club. Le point PHASE doit rester à droite. |
| **Analog** | Saturation *Tape*, *Tube* ou *Crunch*. *Color* règle la chaleur. |
| **Clip** | Coupe doucement les pics avant le limiteur, pour gagner du volume sans écraser. |
| **Limiter** | *Gain* : volume. *Ceiling* : plafond (-1 dB conseillé pour le streaming). True peak, oversampling 4x. |

Compteurs du bas : **LUFS S** (volume des 3 dernières secondes), **LUFS I** (volume moyen du morceau, RESET pour
recommencer), **TRUE PEAK**, **DYNAMICS** (PUNCHY = bien, ÉCRASÉ = trop compressé) et **STEREO** (PHASE ! = problème).
Il y a aussi **UNDO/REDO** et deux mémoires **A/B** pour comparer deux réglages.

## Tchiskibidi Mix
À mettre sur n'importe quelle piste (kick, 808, snare, guitare, bus…). Choisis un preset puis ajuste :
**EQ** 4 bandes + low cut avec courbe · **Comp** (threshold, ratio, attack, release, mix parallèle, gain automatique) ·
**Transient** (*Punch* = plus d'attaque, *Sustain* = plus ou moins de queue) · **Exciter** (ajoute des harmoniques
brillantes) · **Clip** · **Stereo** · **In/Out**.

## Tchiskibidi Vocal
À mettre sur ta piste voix. Presets : Rap lead, Rap douce / mélo, Chant pop, Backs, Adlibs, Podcast, Lo-fi, puis des presets
**façon artistes** (inspirés de leur son de voix habituel) : Travis Scott, Drake, Kanye West (808s), Future, The Weeknd, PNL,
Jul, Ninho, Damso. Les presets ne changent pas la tonalité de l'autotune : règle-la selon ton morceau.

**Autotune** : *Tonalité* + *Gamme* (Chromatique = marche sur tous les morceaux, sinon choisis la tonalité de ton instru),
*Speed* (0 ms = effet robot à la T-Pain / Travis, 100 ms et plus = correction naturelle), *Amount* (dose de correction).
L'écran montre la note chantée et la note visée.
**Level** (égalise automatiquement le volume de la voix) · **De-ess** (adoucit les « s ») · **EQ voix** (low cut, boue,
présence, air) · **Comp** (*Speed* = rapidité) · **Warm** (saturation à lampe) · **Double** (doublage stéréo) ·
**Delay** calé sur le tempo · **Reverb**.

## Tchiskibidi Clean
Pour réparer un enregistrement (souffle, ronflette, clics) :
- **De-noise** : en mode *Adaptatif*, il suit le bruit tout seul. Pour un meilleur résultat, lance un passage où on
  n'entend **que le bruit** (sans voix), puis appuie sur **LEARN** : il écoute 3 secondes et apprend le bruit.
  *Reduction* = combien on enlève, *Sensibilité* = jusqu'où on considère que c'est du bruit.
- **De-hum** : enlève la ronflette électrique (50 Hz en Europe) et ses harmoniques.
- **De-click** : enlève les clics et craquements.
- **Écoute** : « Écouter le bruit retiré » fait entendre uniquement ce qui est enlevé. Si tu entends la voix, baisse les réglages.

Clean ajoute environ 45 ms de latence (compensée automatiquement par Ableton). C'est un outil de réparation, pas pour s'enregistrer en direct.

---

## Tchiskibidi Space : les réglages

**ECHO**
- **Time** : temps entre les répétitions (1 ms à 2 s). Il est grisé quand Sync est activé.
- **Sync** + **division** : l'écho se cale sur le tempo du projet (1/4, 1/8 pointée, triolets…).
- **Feedback** : nombre de répétitions. Au-dessus de 80 % ça part dans l'espace, et la saturation douce empêche que ça explose.
- **Wobble** : légère modulation du temps, comme une vieille bande. C'est l'effet « lo-fi ».
- **Low cut / High cut** : chaque répétition devient plus fine et plus sombre.
- **Ping-pong** : les répétitions rebondissent entre gauche et droite.
- **Level** : volume des échos.

**REVERB** (elle reçoit le son d'origine et les échos)
- **Size** : taille de la pièce. **Damping** : plus c'est haut, plus la reverb est sombre. **Width** : largeur stéréo. **Level** : volume.

**MASTER**
- **Mix** : dosage entre le son sec et l'effet. À 50 %, le son sec et l'effet sont tous les deux au maximum. À 100 %, il ne reste que l'effet, ce qui est pratique sur une piste de retour (send).
- **Output** : volume de sortie.

Astuce : double-clic sur un bouton pour revenir à sa valeur par défaut.

---

## Installer (le plus simple)

1. Sur la page GitHub du projet, clique à droite sur **Releases** → **latest**.
2. Télécharge **Tchiskibidi-Installer-macOS.pkg** (Mac) ou **Tchiskibidi-Installer-Windows.exe** (Windows).
3. Double-clique dessus et suis les étapes (« Continuer », « Installer », ton mot de passe).
4. Dans Ableton : Réglages → Plug-ins → **Examen**. Le plugin apparaît dans Plug-ins → Tchiskibidi.

**Mac, première fois seulement** : si le Mac dit qu'il ne peut pas vérifier l'installateur, clique sur « OK »,
puis ouvre **Réglages Système → Confidentialité et sécurité**, descends et clique sur **Ouvrir quand même**.

Chaque fois que le code change sur GitHub, un nouvel installateur est fabriqué automatiquement (10 à 15 min).

---

## Structure du projet
```
CMakeLists.txt              ← liste des plugins de la suite
Shared/                     ← look commun à tous les plugins Tchiskibidi
Plugins/Space/Source/
    PluginProcessor.*       ← le son (DSP)
    PluginEditor.*          ← l'interface
.github/workflows/build.yml ← compilation automatique Windows + Mac
```

Construit avec [JUCE](https://juce.com), téléchargé automatiquement au moment du build.
Licence JUCE : gratuite pour un usage perso et les petits revenus. Si tu veux vendre la suite un jour, vérifie les conditions de JUCE.

## Nouveautés v0.4

**Dans les 5 plugins :** les fusées pour les volumes, les planètes avec leur soleil pour les dosages (Mix / dry-wet), les constellations dans Mix. Les petits « i » montrent une phrase au survol et une fiche complète quand on clique dessus. Le cœur ♥ à côté de PRESETS (Mix, Vocal, Master) garde tes propres réglages (rangés dans Musique > Tchiskibidi > Presets).

**Trois nouveaux instruments** (à mettre sur une piste MIDI) :

- **Tchiskibidi Accords** : choisis la tonalité, la gamme, 4 ou 8 mesures et une ambiance, clique l'étoile : nouvelle suite d'accords. Elle joue avec Ableton (barre d'espace) et recommence au début de ta boucle. Grille MIDI modifiable, « Glisser le MIDI / l'audio » vers une piste. « Écouter mes pistes » : règle « MIDI From » sur ta piste (ou choisis-la dans Sidechain), lance la lecture, il propose une progression qui va avec.
- **Tchiskibidi Synthe** : 152 sons en 8 familles (pads, plucks, leads, cordes, basses, keys, cloches, effets), 4 macros (Brillance, Espace, Mouvement, Attaque) + 8 réglages fins. La comète tire des réglages au hasard, « Revenir » annule, ♥ garde le son dans « Mes sons ».
- **Tchiskibidi Basse** : 808 et lignes de basse en 8 styles (Trap, Drill, R&B, Afro, Boom bap, Reggaeton, House, Funk), 16 sons, clic droit sur une note = glissé. « Suivre mes accords » : sur la piste Basse, règle « MIDI From » sur ta piste Accords ; après un tour de boucle la basse suit tes accords.

**Tchiskibidi Twistybidi** (l'ancien Twist, effet, sur ta piste instru ou le master) : pose des effets à des moments précis du morceau (tape stop, tape start, ralenti, stutter, reverse, filtres, coupure, écho, vinyle, pompe, lo-fi). Choisis un effet, glisse sur la timeline ; tout se déclenche pile sur les mesures d'Ableton, aussi à l'export. « Saupoudrer » en place tout seul aux fins de phrases.

**Mode LIVE de Twistybidi** (onglet LIVE en haut) : chaque sticker est un effet que tu joues **en le maintenant** (souris, touche du clavier écrite sur le sticker, ou note MIDI de Do1 à Do3). Il démarre sur la double croche suivante (ou tout de suite), et au lâcher il s'arrête (ou reste, au choix). Le **FILTRE DJ** rend le son sourd vers la gauche, fin vers la droite. Barre espace = filtre au milieu.
L’installateur enlève tout seul l’ancien « Tchiskibidi Twist ».

## Les plugins STYLE : Botanica, West Coast, R&B, Neo Soul, Trap, Funk, Soul, Expérimental, Grains

Chaque plugin STYLE est un petit groupe qui joue **dans un style précis**, avec le tempo d'Ableton, et qui **suit tes accords**.
Tous les sons sont fabriqués par le plugin (aucun sample).

| Plugin | Le style | Ses 6 instruments |
|---|---|---|
| **Tchiskibidi Botanica** | nature + glitch hop | Batterie bois, Basse wobble, Kalimba, Souffle, Graines, Nature (pluie, oiseaux, ruisseau, nuit) |
| **Tchiskibidi West Coast** | G-funk | Batterie, Basse moog, Keys (rhodes, clavi…), Cordes, Percus, Lead (sifflement, talkbox…) |
| **Tchiskibidi RnB** | R&B moderne / 90s | Batterie, Basse, Piano, Nappes, Percus, Voix découpées |
| **Tchiskibidi Neo Soul** | soul jazzy, à la Dilla | Batterie, Basse ronde, Keys (rhodes, wurli…), Nappes, Percus, Mélodie (vinyle, flûte, vibraphone) |
| **Tchiskibidi Trap** | trap / drill | Batterie (rolls de charley), 808, Mélodie sombre, Nappes, Percus, FX (montées, reverse, impacts, flûte…) |
| **Tchiskibidi Funk** | funk 70s | Batterie, Basse slap, Guitare wah / clavi, Cordes, Percus, Cuivres |
| **Tchiskibidi Soul** | soul Motown / Stax | Batterie, Basse qui marche, Piano / orgue, Cordes, Tambourin, Cuivres & voix |
| **Tchiskibidi Experimental** | labo | Polyrythmes, Basse FM, Machines, Drones, Objets, Mutations (grains, radio, insectes…) |
| **Tchiskibidi Grains** | granulaire / glitch | Batterie glitch, Basse, Keys, Nappes, Percus, Grains (le groupe découpé en grains) |

### Démarrer

1. Crée une **piste MIDI** et mets le plugin dessus (il est rangé avec les instruments).
2. Donne-lui tes accords, au choix :
   - dans sa piste, menu **MIDI From** : choisis ta piste d'accords, et mets **Monitor** sur **In** ;
   - ou ouvre **Tchiskibidi Supernova** : le plugin suit ses accords tout seul.
   En haut à droite, il affiche l'accord qu'il entend.
3. Lance la lecture d'Ableton : ça joue. Le bouton **▶ ÉCOUTER** le fait jouer sans lancer Ableton, pour essayer.

**Passe la souris sur n'importe quel bouton : la barre du bas explique ce qu'il fait.**

### Les réglages

- **Combien de style ?** : *une touche* (juste des détails autour de ta musique), *moitié-moitié* (tout le groupe), *à fond* (plus dense).
- **Les 3 gros boutons** (leur nom change selon le style) :
  - le 1er règle le **groove** (le balancement ; en Trap : la quantité de rolls de charley) ;
  - le 2e règle l'**ambiance** (son plus chaud ou sombre, plus d'espace) ;
  - le 3e est l'**effet signature** du style : GLITCH (Botanica), FUNK = wah (West Coast), VELOURS = chorus soyeux (R&B),
    RETARD = jeu en retard façon Dilla + bande qui ondule (Neo Soul), SATURE = 808 saturée + nappes qui respirent (Trap),
    WAH (Funk), BANDE = vieille bande qui sature et ondule (Soul), MUTATION = notes tordues + grains (Expérimental),
    GRAINS = quantité de grains (Grains).
  - En Expérimental, le 1er bouton s'appelle **CHAOS** (rythmes qui se décalent) ; en Grains, **STUTTER** (bégaiements).
- **Chaque instrument a sa carte** : le rond pour l'allumer/éteindre, les flèches ‹ › pour choisir parmi **8 sons**,
  la **barre de 16 pas** (ce qu'il joue dans la mesure), **VOLUME** et **DENSITÉ** (plus ou moins de notes).

### Les variations

- **NOUVELLE VARIATION** : change les rythmes et les mélodies de tous les instruments (les sons ne changent pas).
- **◀ ▶** à côté : reviens à la variation précédente ou repars vers la suivante. Le compteur montre où tu es (ex. 3 / 7).
- **↻** sur une carte : nouvelle variation pour **cet instrument seulement**.
- **Cadenas** sur une carte : **garde** cet instrument. « Nouvelle variation » ne le changera plus.
- **SURPRENDS-MOI** : tire au sort de **nouveaux sons ET de nouveaux rythmes** pour tous les instruments, sauf ceux qui ont le cadenas. Pas content ? **◀** pour revenir.
- Tout l'historique est sauvegardé avec ton projet Ableton.

### Favoris

- **♥ GARDER** : sauvegarde la version actuelle (sons, rythmes, réglages) sous un nom.
- **FAVORIS ▾** (en haut à droite) : recharge un favori, ou supprime-le. Les favoris marchent dans **tous tes projets** (rangés dans *Musique / Tchiskibidi / Favoris*).

### Jouer en live

- **5 pads** à maintenir (souris, touches **A Z E R T**, ou notes MIDI **Do0 à Mi0**) :
  **FILL** (roulement de batterie), **DROP** (il reste le kick et la basse), **BREAK** (il reste l'ambiance),
  **MONTÉE** (la tension monte ; au lâcher, ça retombe sur la mesure suivante), **STUTTER** (le son bégaie).
- **FILTRE DJ** : vers la gauche le son devient sourd, vers la droite il devient fin. Double-clic = retour au milieu.
- Pour que le clavier marche, clique d'abord une fois dans la fenêtre du plugin.
- **Grains** a un 5e gros bouton, **INTERF.** : des interférences rythmées et accordées (petits bips, souffles, coupures, bégaiements 8 bits) entre le kick et la caisse claire.

### Exporter en stems (glisser-déposer)

- Un simple **clic** sur un bouton **⠿** choisit **WAV** (le son) ou **MIDI** (les notes, pour les jouer avec tes propres sons).
- Attrape le bouton **⠿** d'une carte et lâche-le sur une piste d'Ableton : tu obtiens cet instrument seul, 8 mesures au tempo du projet.
- **TOUS LES STEMS** : un fichier par instrument allumé. Maintiens **Cmd** en lâchant pour avoir une piste par fichier.
- Les fichiers sont rangés dans *Musique / Tchiskibidi / Stems*.

Double-clic sur un bouton = valeur par défaut. La fenêtre s'agrandit par le coin.
