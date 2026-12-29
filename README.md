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

## Nouveautés v0.21 (révision du son de toute la suite)

- **Le numéro de version** est écrit en haut de chaque plugin : tu vois tout de suite si c'est bien le nouvel installateur.
- **Une nouvelle reverb pour toute la suite** (Space, Aurora, Twistybidi, BRRR, Supernova, Milky Way, Fusion) :
  plus de son « métallique » ni de boue dans les graves. La queue est lisse, large, et s'arrête proprement.
- **SPLIT** : les pistes sortent au tempo de ta prod, en boucles de mesures rondes, et tombent pile sur la grille d'Ableton.
  Le tempo et la tonalité écrits dans le nom des samples sont lus directement ; la tonalité est mieux reconnue.
- **Aurora (voix)** : la reverb arrive un peu après la voix (les mots restent clairs), l'écho et la reverb s'effacent quand tu chantes
  et reviennent dans les silences, la chaleur ne crée plus de sifflements ni de grondements, et la voix ne dépasse plus jamais -1 dB.
- **Prisme (mix)** : le compresseur n'est plus « pompé » par le kick ou la 808, et il garde le même volume :
  quand tu compares avec / sans, tu entends la différence de son, pas juste un son plus fort.
- **Zénith (master)** : les crêtes restent vraiment sous -1 dB (ce que demandent Spotify, Apple Music…).
- **Space** : la reverb ne salit plus les graves et laisse un petit temps avant de répondre (plus la pièce est grande, plus il est long).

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

**Moins de CPU (v0.5)** : quand un plugin ne reçoit plus de son, sa fenêtre arrête de s’animer, et les animations tournent par défaut à 15 images/s (réglable dans la roue crantée).

## TCHISKI BRRR : tous les sons de création dans un seul plugin

TCHISKI BRRR remplace les 9 plugins de style (Botanica, West Coast, R&B, Neo Soul, Trap, Funk, Soul, Expérimental, Grains) :
tous leurs sons sont dans **le bac à sons**, et tu les poses sur **12 cassettes**, façon Incredibox.

**Dans Ableton** : mets TCHISKI BRRR sur une piste MIDI. Joue des accords sur cette piste (ou utilise Supernova) :
toutes les cassettes jouent dans ces accords, au tempo du projet. Sans accords, la box joue en La m7.
Le bouton **JOUER** permet d'écouter sans lancer Ableton.

- **Le bac à sons** (en bas) : 7 catégories (Batterie, Basses & subs, Claviers, Nappes, Percus, Mélodies & voix, Ambiances & glitch),
  et un filtre par style. **Attrape un sticker et lâche-le sur une cassette** (ou clique dessus, puis clique sur une cassette).
  Lâché sur une cassette pleine, il la remplace.
- **Une cassette** :
  - clique sur son **nom** (ou molette) pour choisir parmi **8 variantes** du son ;
  - **VOLUME**, **DENSITÉ** (plus ou moins de notes), **COULEUR** (plus sombre ↔ plus clair), **ESPACE** (réverbération) ;
  - **M** coupe, **S** solo, **↻** nouveau rythme, **cadenas** (SURPRENDS-MOI n'y touche pas), **✕** vide la cassette ;
  - **⠿ stem** : glisse-le dans Ableton pour avoir 8 mesures de cette cassette ;
  - attrape le **haut** d'une cassette pour la déplacer sur une autre (elles s'échangent).
- Un clic sur une cassette **vide** ouvre un menu avec tous les sons.
- **GROOVE** : le swing de toute la box. **VOLUME** : le volume général.
- **SURPRENDS-MOI** : une box au hasard (au moins une batterie, une basse et des claviers), sauf les cassettes sous cadenas.
  **◀ ▶** pour revenir en arrière ou en avant.
- **FAVORIS** : garde la box sous un nom, retrouve-la dans n'importe quel projet.
- **Jouer en live** : maintiens **A Z E R T** (ou les notes MIDI Do0 à Mi0) : FILL, DROP, BREAK, MONTÉE, STUTTER. Plus le **FILTRE DJ**.
- **TOUS LES STEMS** : un fichier par cassette ; un clic choisit WAV ou MIDI.

**Économe** : une cassette vide ou coupée ne coûte rien, et quand rien ne joue la box se met en veille.
L'installateur enlève tout seul les 9 anciens plugins de style.

## Tchiskibidi Wah : la wah pour tes basses et tes guitares

Mets-la sur ta piste de basse ou de guitare. La bosse verte, c'est le filtre : à gauche « ou », à droite « ah ».

- **RECETTES** : clique pour partir d'un bon son (funk guitare, basse funky, wah en rythme, pédale à la main, fuzz wah, basse douce).
- **MOUVEMENT** :
  - **AUTO** : la wah suit ton jeu, chaque note fait « ouah ». SENSIBILITÉ = à partir de quelle force, VITESSE = à quelle vitesse elle se referme.
  - **TEMPO** : elle bouge au rythme de ta prod (RYTHME : 1 mesure à 1/16), calée sur les mesures d'Ableton.
  - **PÉDALE** : POSITION est ta pédale. Dessine son automation dans Ableton, ou relie-la à un bouton de ton clavier MIDI.
  - POSITION = d'où elle part, AMPLITUDE = jusqu'où elle monte.
- **SON** : GUITARE ou BASSE (la zone où elle se promène), COUINEMENT (plus pointu = ça « parle » plus),
  GRAVE PROPRE (les basses restent propres sous la wah : monte-le sur une basse), SALETÉ (une fuzz après la wah).
- **SORTIE** : MIX (wah / son d'origine) et OUTPUT. Le volume reste le même quand tu l'allumes : tu entends la couleur, pas un saut de volume.

## TCHISKI SPLIT : séparer une boucle en instruments

Mets TCHISKI SPLIT sur n'importe quelle piste (c'est un effet : le son de la piste passe sans changement).

1. **Glisse une boucle ou un sample** dans la fenêtre (depuis Ableton, le Finder ou ton navigateur), ou clique **CHOISIR UN FICHIER**.
   - SPLIT trouve le **tempo du sample** : c'est le tempo auquel le sample a été joué (par exemple 86), **pas** celui de ta prod.
     S'il est écrit dans le nom du fichier (« …_86BPM_… », « …_94_… »), il est lu directement ; sinon il est trouvé à l'écoute.
     S'il se trompe, tape le bon chiffre ou clique **÷2** / **×2**.
   - Il trouve aussi la **tonalité** (menu pour la changer) et la longueur de la boucle.
   - **TA PROD** : si ta prod est dans une autre tonalité (Splice a changé la hauteur du sample, par exemple),
     choisis-la ici (ou « Celle de Supernova ») : les pistes sortent transposées dans la tonalité de ta prod.
     Beaucoup de boucles de packs font 16 mesures + 1 mesure où les dernières notes résonnent : SPLIT le voit.
   - **GARDER** (chop) : pour ne pas découper tout un morceau, garde juste quelques mesures. Clique **1, 2, 4, 8 ou 16 MESURES**,
     puis glisse ou clique sur le son pour choisir lesquelles (ça se cale sur les mesures) ; double-clic ou **TOUT** pour tout reprendre.
     **▶ ÉCOUTER** joue le morceau gardé en boucle avant de découper. C'est aussi beaucoup plus rapide et moins lourd pour l'ordinateur.
2. **Que veux-tu séparer ?**
   - **Les instruments empilés** : chaque instrument ressort en boucle séparée.
     **4 instruments** (batterie, basse, voix, le reste) ou **6** (en plus la guitare et le piano, un peu moins précis).
   - **Les boucles à la suite** : ton sample contient plusieurs boucles l'une après l'autre, chacune ressort dans son fichier.
     **AUTO** coupe là où le son change, ou bien une boucle toutes les 1, 2, 4 ou 8 mesures.
3. **✂ DÉCOUPER**. Pour une boucle de quelques secondes, compte environ une demi-minute (tout se calcule sur ton ordinateur, sans internet).
4. **Les pistes sortent toujours pareil** : **au tempo de ta prod**, en boucles d'un nombre de mesures rond (1, 2, 4, 8, 16…),
   sans changer de hauteur. La fin qui résonne est reposée au début de la boucle, comme quand elle se répète : la boucle tourne sans coupure.
   Glisse-les dans Ableton à la même mesure que le sample : **elles tombent pile sur la grille**.
   Si tu changes le tempo de ta prod, elles se refont toutes seules.
   *Si une piste n'est pas calée* (Ableton a voulu deviner son tempo lui-même) : **coupe le Warp** sur ce clip, elle est déjà au bon tempo.
5. Sur chaque résultat : **S** (solo), **M** (couper), **✨ nettoyer** (enlève les petits restes des autres instruments),
   **⠿ glisser** pour l'emmener dans Ableton. **▶ ÉCOUTER** joue le résultat (calé sur les mesures d'Ableton quand il joue) ;
   **TOUTES LES PISTES** les glisse d'un coup.

Les fichiers sont rangés dans *Musique / Tchiskibidi / Stems* ; les versions au tempo d'origine du sample sont dans le sous-dossier
*tempo d'origine*. La séparation utilise Demucs (modèle libre, MIT), installé avec la suite. Batterie, basse et voix ressortent bien ;
une nappe et un lead mélangés restent ensemble dans « le reste ». La mise au tempo utilise Signalsmith Stretch (libre, MIT).

Pourquoi c'était trop rapide / trop lent avant : un sample de 17 mesures (16 + la fin qui résonne) est trop long pour qu'Ableton le prenne
pour une boucle ; il essaie alors de deviner son tempo en l'écoutant, et sur une voix ou une basse seule il se trompe.
Une boucle de 16 mesures pile, déjà au tempo de la prod, il ne peut plus se tromper.

## Tchiskibidi Rolls : les rolls de caisse claire / charley en un clic (v0.24)

Un instrument (comme Supernova) : il joue lui-même le son (petit sampler, 6 sons d'exemple ou **ton son** glissé sur la fenêtre) **et** il envoie les notes MIDI pour piloter ta Drum Rack.

- **Déclenchement** : *Note jouée* (tu tiens ou écris une note → un roll part, calé sur le tempo) ou *Auto* (un roll tout seul sur les derniers temps, toutes les 1 / 2 / 4 / 8 mesures, avec une probabilité).
- **TYPE** : Triolets, Rafale (1/32), Grave, Montée, Trap, Aléatoire. **LONGUEUR** : 1/2 temps, 1 temps, 2 temps, 1 mesure. **VARIER** : une nouvelle version du même roll.
- **Avancé ▸** : division (1/8 à 1/64, triolets), accélération, courbe de vélocité, hauteur (-12..+12), pano (fixe / alterné / balaie), humaniser, note MIDI de sortie.
- **Export** : la petite zone MIDI se glisse directement dans un clip d'Ableton.
- Dans Ableton, pour piloter une Drum Rack : sur la piste de la Drum Rack, *MIDI From* = la piste Tchiskibidi Rolls (choisis le son *Aucun (MIDI seul)* si tu ne veux entendre que la Drum Rack). La courbe de hauteur ne s'entend que dans le sampler interne (en MIDI, c'est toujours le même pad).

## Tchiskibidi Plongeon : la chute et le hachage des vieux synthés (v0.24)

Effet audio (VST3 + AU) à mettre sur n'importe quel son tenu (nappe, voix, accord).

- **PROGRESSION** (le gros bouton, à automatiser) : de 0 à 50 % une copie aiguë (+12 / +19 / +24) **plonge** jusqu'à la note, et à l'arrivée les deux tournent ensemble (phasing). De 50 à 100 % le son se fait **hacher** de plus en plus vite, jusqu'à bourdonner.
- **Déclenchement** : *Manuel* (le bouton / ton automation), *À chaque note* (repart à chaque fois que le son revient après un silence), *Tempo* (dure la DURÉE choisie sur les mesures d'Ableton puis recommence). **DURÉE** : 1, 2, 4 ou 8 mesures.
- **Sortie** : MIX, OUTPUT, GRAIN (saturation qui monte avec le hachage), PRESETS (Korg vintage, Laser, Montée avant refrain, Chute lente, Hachoir, Voix robot, Nappe qui tombe, Chaos).
- **Avancé ▸** : départ de la chute, forme (linéaire / rapide puis lente), niveau de la copie, vitesse de départ et d'arrivée du hachage, profondeur, forme (dent de scie / carré / sinus), cible (volume / filtre / les deux).
- Latence d'environ 21 ms, annoncée à Ableton (il la compense tout seul). Limiteur de sécurité à -1 dB.
