# MonJeu

Petit jeu 2D en C++ avec SFML 3, en vue du dessus pour l'instant (vue 3/4 envisagée). Les cartes sont créées avec [Tiled](https://www.mapeditor.org/).

Un chevalier défend son village contre des vagues de monstres. Entre deux vagues, un marchand permet d'acheter et d'améliorer des armes.

---

## Concept

- **Boucle de jeu** : vague de monstres → phase calme → marchand → vague suivante
- **Enjeu** : protéger le village (barre de vie du village) tout en gardant le chevalier en vie
- **Argent** : les monstres laissent de l'or, à ramasser et à dépenser chez le marchand
- **Esquive** : roulade courte avec brève invincibilité et cooldown

---

## Commandes

Les touches du clavier **se changent dans Options > Touches** (voir plus bas). Les valeurs ci-dessous sont celles par défaut.

| Action | Clavier / souris | Manette |
|---|---|---|
| Se déplacer | Z Q S D (position physique) | stick gauche |
| Viser / s'orienter | direction de marche | stick droit |
| Attaque (arme principale) | Espace / clic gauche | bouton 0 |
| Tirer à l'arc (flèches limitées) | clic droit / E | bouton 2 (X) |
| Changer d'arme | 1, 2, 3 / molette | bumpers (boutons 4 et 5) |
| Esquive (roulade) | Maj gauche | bouton 1 (B) |
| Parler au marchand (entre les vagues) | F | bouton 3 (Y) |
| **Frapper le marchand** : lance la vague tout de suite | attaquer (épée, lance, marteau ou flèche) quand il est à portée | idem |
| Dans la boutique : choisir / changer d'onglet / acheter / fermer | haut-bas ou Z S / gauche-droite ou Q D / Entrée ou Espace / F ou Échap — **ou la souris** : survol et clic sur une ligne, clic sur un onglet, bouton « Fermer » ou clic droit | bumpers / X / A / B ou Y |
| Pause | Échap (ou quitter la fenêtre) | Start (bouton 7) |
| Menus : naviguer / valider / retour | flèches ou Z Q S D / Entrée ou Espace / Échap — **ou la souris** : survol = sélection, clic gauche = valider, clic droit = retour | bumpers / A / B ou Start |
| Éditeur de niveau | F1 (aussi dans le menu principal) | |

> Les axes du stick droit dépendent de la manette (`Z`/`R` ou `U`/`V`). Ils sont regroupés en constantes dans `Player.hpp`.

---

## Armes

| Arme | Zone | Vitesse | Dégâts | Particularité |
|---|---|---|---|---|
| **Épée** | arc de 160°, portée moyenne | moyenne | modérés | polyvalente, arc blanc visible à l'écran |
| **Lance** | arc très étroit, grande portée | la plus rapide | modérés (à équilibrer) | touche plusieurs ennemis alignés |
| **Marteau** | cercle placé **devant** le joueur | lente | élevés | grande zone, repousse les ennemis |
| **Arc** | projectile en ligne droite | cooldown moyen | modérés | toujours équipé, bouton dédié, **munitions limitées** (peut devenir un pistolet à poudre noire) |

Les armes partagent la même structure (`WeaponStats` : dégâts, portée, angle, cooldown). Un type de zone (`Arc` ou `Cercle`) et un décalage permettent de couvrir le marteau.

---

## Ennemis et comportements

Chaque ennemi suit une machine à états : **Poursuite → Préparation (signal visuel) → Attaque → Récupération**. La phase de préparation rend chaque attaque lisible, et donc esquivable ou contrable.

| Ennemi | Comportement |
|---|---|
| **Goblin** (de base) | Fonce vers le joueur. À portée, il s'arrête brièvement, lève son arme, puis frappe. Faible en vie, nombreux. |
| **Araignée** | Rapide. S'arrête un peu avant le joueur, puis lui **saute dessus** en ligne droite. Le saut peut être **contré** d'un coup bien placé ou **esquivé** par une roulade. Vulnérable pendant sa récupération. |
| **Orc** (gros monstre) | Lent, beaucoup de vie, peu repoussé. Frappe en zone au sol, avec une zone d'avertissement bien visible. Sert de mini-boss (par exemple toutes les 5 vagues). |

Idées pour plus tard :
- goblin archer (garde ses distances) ;
- ennemis qui visent le village plutôt que le joueur, et n'attaquent le joueur que s'il est proche ;
- ennemis qui se déplacent en groupe ou se contournent entre eux.

---

## Ressenti des coups

- l'ennemi clignote en blanc quand il est touché
- repoussement à l'impact (fort avec le marteau)
- léger tremblement de l'écran pour les gros coups
- sons d'impact, de mort et de ramassage d'or

---

## Vagues et marchand

### Vagues
- une vague apparaît après une courte pause (3 s au lancement, 6 s ensuite)
- composition de la vague *n* : `3 + 2n` goblins, `min(n - 1, 8)` araignées à partir de la vague 2, et un orc toutes les 5 vagues
- les ennemis apparaissent un par un (0,8 s d'écart), soit sur un **point d'apparition** posé dans l'éditeur (tiré au hasard), soit, s'il n'y en a pas, sur une **case libre choisie au hasard, à au moins 250 px du joueur**
- la vague est finie quand tous les ennemis sont apparus et morts : le joueur récupère **30 PV et 10 flèches**, et le marchand apparaît

### Flèches
- le carquois contient **20 flèches** au départ, une flèche est consommée à chaque tir ; à 0, impossible de tirer (le compteur du HUD devient rouge)
- sources de flèches : **+10 à la fin de chaque vague**, ou en acheter chez le marchand
- capacité : 20 au départ, jusqu'à 60 avec le « Grand carquois »

### Marchand
- il apparaît **uniquement entre deux vagues**, sur une case libre à 70-220 px du joueur, et repart quand la vague suivante commence
- on s'approche (cercle blanc au sol) et on appuie sur **F** (bouton 3 de la manette) pour ouvrir la boutique
- **frapper le marchand** (avec une arme de mêlée ou une flèche) le fait fuir et **lance immédiatement la vague suivante**, sans attendre la fin du compte à rebours. Un message s'affiche en haut de l'écran, et une indication rappelle la possibilité quand on est à côté de lui
- **le jeu est en pause tant que la boutique est ouverte** : le compte à rebours de la vague s'arrête aussi
- deux onglets, que l'on change avec gauche / droite (bouton X de la manette), ou en cliquant dessus

**Onglet Équipement**

| Article | Prix | Effet |
|---|---|---|
| Épée, Lance, Marteau, Arc | 30, 55, 80, 105, 130 or (selon le niveau) | niveau +1 (maximum : 5) : **+20 % de dégâts**, **-5 % de temps de recharge** |
| Potion de soin | 20 or | +50 PV (indisponible si la vie est pleine) |
| Vie maximale | 60 or | +20 PV max, et les 20 PV sont ajoutés à la vie actuelle |
| Flèches (+10) | 15 or | +10 flèches, dans la limite de la capacité (indisponible si le carquois est plein) |
| Grand carquois | 50 or | +10 de capacité (jusqu'à 60), et +10 flèches |

**Onglet Enchantements** : 3 niveaux chacun, prix **80, 140, 200 or**. Les enchantements s'appliquent à **toutes les armes** (mêlée et arc) et se cumulent.

| Enchantement | Niveau 1 | Niveau 2 | Niveau 3 |
|---|---|---|---|
| **Feu** | brûle 6 dégâts/s pendant 3 s | 9 dégâts/s | 12 dégâts/s |
| **Givre** | ralentit de 30 % pendant 2 s | 45 % | 60 % |
| **Foudre** | un éclair frappe un ennemi proche (130 px) pour 40 % des dégâts | 60 % | 80 % |
| **Vampirisme** | rend 5 % des dégâts infligés en vie | 10 % | 15 % |
| **Coup critique** | 10 % de chances de doubler les dégâts | 20 % | 30 % |

- un ennemi brûlé devient orange, un ennemi gelé devient bleu ; l'éclair de la Foudre est tracé en jaune entre les deux ennemis
- les enchantements et les améliorations sont perdus à la fin de la partie (rejouer repart de zéro)
- la boutique a besoin d'une police pour s'afficher : si aucune n'est trouvée, elle reste fermée (voir plus bas)

### À venir
- points d'apparition placés dans Tiled avec une couche d'objets
- sprite du marchand (aujourd'hui une silhouette violette provisoire)

---

## Menus et états du jeu

Le jeu est organisé en **états** (un `enum class State` dans `Game`). Chaque état a ses propres entrées et son propre affichage, et tout ce qui n'est pas `Playing` met la simulation en pause.

| État | Contenu |
|---|---|
| **Menu principal** | Jouer, Options, Quitter. La carte est visible en arrière-plan *(fait)* |
| **Jeu** | partie en cours (déplacement, combat, vagues) |
| **Pause** | Reprendre, Options, Menu principal, Quitter. Se déclenche aussi quand la fenêtre perd le focus *(fait)* |
| **Boutique** | marchand entre deux vagues : achat et amélioration des armes *(fait)* |
| **Options** | plein écran, zoom de la caméra, touches *(fait)*. Volume : à faire avec les sons |
| **Touches** | changer la touche de chaque action, réinitialiser *(fait)* |
| **Game over** | résumé (vague atteinte, or), Rejouer, Menu principal, Quitter *(fait)*. Victoire à faire |
| **Éditeur** | voir « Éditeur de niveau » *(fait)* |
| **Cinématique** | voir « Cinématiques » *(fait)* |

### Options

- **Plein écran** : bascule entre fenêtre 1920×1080 et plein écran (résolution du bureau). La fenêtre est recréée, et la caméra adaptée.
- **Zoom de la caméra** : de 1,0 à 3,0 par pas de 0,5 (gauche / droite, ou Entrée pour faire défiler à la manette).
- **Touches** : on sélectionne une action, on appuie sur Entrée, puis sur la nouvelle touche (Échap annule). Si la touche servait déjà à une autre action, **les deux s'échangent**, pour qu'aucune action ne se retrouve sans touche.
  - actions configurables : haut, bas, gauche, droite, attaque, arc, esquive, interaction ;
  - le clic gauche, le clic droit, la molette, les touches 1 2 3 et la manette restent toujours actifs.
- Les options sont **sauvegardées** dans `settings.json` (à la racine du projet) quand on quitte l'écran Options. Le fichier est relu au lancement ; s'il est absent ou abîmé, les valeurs par défaut sont utilisées.

### Principes

- une petite classe `Menu` réutilisable (liste de textes avec une sélection qui boucle) : elle ne gère ni l'affichage ni les entrées, `Game` s'en charge
- les entrées de menu sont d'abord **traduites** (clavier ou manette → Haut, Bas, Gauche, Droite, Valider, Retour), puis traitées par état : ajouter un menu ne demande pas de réécrire la gestion des entrées
- la **souris** passe par le même chemin : survoler une entrée la sélectionne, un clic gauche envoie « Valider », un clic droit envoie « Retour ». Tous les menus (principal, pause, game over, options, touches) fonctionnent donc à la souris sans code supplémentaire par menu
- l'interface est dessinée avec la **vue par défaut** (`window.getDefaultView()`), pour rester collée à l'écran au lieu de suivre la caméra
- un menu a besoin d'une police (voir « Texte et police ») ; sans police, le jeu démarre directement en partie et Échap ferme la fenêtre

---

## Éditeur de niveau

Un éditeur intégré au jeu pour **poser des décors, des murs invisibles, des portes, des points d'apparition, des déclencheurs de cinématique et des modèles 3D**, sans toucher à la carte Tiled. Il est inclus par défaut (voir « Compilation » pour le retirer d'une version finale) et demande une police (voir « Texte et police »).

**Ouvrir** : entrée « Éditeur de niveau » du menu principal, ou **F1** pendant la partie. F1 ramène au jeu.

### Principe : la carte Tiled n'est jamais modifiée

Tiled reste la source de vérité du terrain (tuiles, calque `collision`). Tout ce que l'éditeur ajoute est enregistré **à côté**, dans `assets/maps/<niveau>.level.json`. On peut donc continuer à retoucher la carte dans Tiled sans perdre le travail de l'éditeur, et inversement.

### Les outils (touches 1 à 8, ou boutons du panneau)

| Touche | Outil | Utilisation |
|---|---|---|
| 1 | **Cases solides** | clic gauche : rend une case solide, clic droit : la rend libre (glisser pour peindre). Se superpose à la carte Tiled |
| 2 | **Décors (images)** | clic : poser le décor choisi ; clic sur un décor existant : le déplacer (Maj : forcer la pose à cet endroit) ; clic droit : supprimer ; **Ctrl + glisser** sur un décor : dessiner sa zone de collision |
| 3 | **Murs invisibles** | glisser : tracer un rectangle bloquant ; clic droit : supprimer |
| 4 | **Apparition des ennemis** | clic : ajouter un point ; clic droit : supprimer. Sans aucun point, les ennemis apparaissent sur une case libre au hasard |
| 5 | **Portes (maisons)** | glisser : tracer la zone ; la destination se choisit dans le panneau ou avec Tab ; clic droit : supprimer |
| 6 | **Déclencheurs de cinématique** | glisser : tracer la zone ; choisir la cinématique ; « Une seule fois » ; bouton « Tester la cinématique » |
| 7 | **Modèles 3D** | clic : poser le modèle choisi (taille, rotation et inclinaison réglables) ; clic droit : supprimer |
| 8 | **Départ du joueur** | clic : placer le point où le joueur arrive dans ce niveau |

### Commandes générales

| Action | Commande |
|---|---|
| Déplacer la vue | Z Q S D ou flèches (Maj : plus vite), ou glisser avec le **clic molette** |
| Zoom | molette (de x0,25 à x4) |
| Grille + magnétisme (8 px) | G |
| Choix suivant / précédent (décor, modèle, destination, cinématique) | Tab / Maj + Tab |
| Recharger les images et les modèles du disque | R |
| **Sauvegarder** | Ctrl + S |
| **Annuler** | Ctrl + Z (jusqu'à 60 actions) |
| Niveau précédent / suivant | PageUp / PageDown, ou boutons < > du panneau |
| Quitter l'éditeur | F1 |

La vue de l'éditeur montre : les cases solides (rouge), les murs invisibles (bleu), la collision de chaque décor (orange), les points d'apparition (vert), les portes (violet, avec leur destination), les déclencheurs (cyan), les modèles 3D (cercle jaune) et le départ du joueur (croix blanche). Un astérisque `*` à côté de « ÉDITEUR » signale des modifications non sauvegardées.

### Sauvegarde : rien ne se perd

- **Ctrl + S** écrit `assets/maps/<niveau>.level.json` (et `assets/props/props.json` si les définitions de décors ont changé).
- L'écriture est **atomique** : le fichier est d'abord écrit dans un `.tmp`, puis remplace l'ancien. Un plantage ou une coupure pendant l'écriture ne laisse jamais un fichier à moitié écrit.
- Avant chaque remplacement, l'ancienne version est copiée en **`.bak`** (par exemple `test.level.json.bak`). Pour revenir en arrière : supprimer le fichier abîmé et retirer le `.bak` de son nom.
- **Sauvegarde automatique** en quittant l'éditeur (F1), en changeant de niveau depuis l'éditeur, et en créant un intérieur.
- Un fichier de niveau abîmé ou incomplet n'empêche pas le jeu de démarrer : les entrées valides sont lues, les autres ignorées.
- **Annuler** (Ctrl + Z) couvre tout ce qui est posé dans le niveau, mais pas les réglages des définitions de décors (collision, échelle, premier plan) : ceux-ci se refont à la main.

### Décors (images)

Un décor est une image posée **par-dessus le terrain**, indépendamment des tuiles, avec **sa propre collision**.

1. Déposer une image (`.png`, `.jpg`, `.bmp` ou `.tga`) dans **`assets/props/`**, par exemple `puits.png`.
2. Dans l'éditeur, appuyer sur **R** : l'image apparaît dans la liste de l'outil Décors. Pas besoin de recompiler ni de relancer.
3. Elle reçoit automatiquement une définition : échelle 1, **point d'ancrage au milieu du bas de l'image** (c'est le point posé sur la carte, donc « au sol »), collision = le bas de l'image (80 % de la largeur, 30 % de la hauteur).
4. Pour ajuster : **Ctrl + glisser** sur un décor posé dessine sa zone de collision exacte ; le panneau permet de désactiver la collision, de passer le décor « au premier plan » (toujours dessiné devant le joueur, par exemple des cimes d'arbres) ou de changer l'échelle.

La définition est partagée par **tous les exemplaires** du décor : régler la collision d'une maison la règle pour toutes les maisons. Les définitions sont dans `assets/props/props.json`.

**Profondeur** : un décor est dessiné derrière le joueur si son point d'ancrage est plus haut à l'écran que lui, devant sinon. Le joueur passe donc *derrière* une maison ou un arbre quand il remonte, et *devant* quand il descend. C'est ce qui fera fonctionner la vue 3/4.

Quatre décors d'exemple sont fournis : `house`, `tree`, `rock`, `barrel`.

---

## Maisons et intérieurs

Les maisons du village peuvent avoir un **intérieur** : un autre niveau, relié par une porte. Le système est prêt à l'emploi, il ne reste qu'à décorer.

### Créer une maison, pas à pas

1. **Poser la maison** au village avec l'outil Décors (`house`).
2. Cliquer sur **« Nouvel intérieur (modèle) »** dans le panneau. L'éditeur crée `interior_1` (puis `interior_2`...) en copiant le modèle `assets/maps/interior_template.tmj` (14 × 10 cases), avec un point de départ et une **porte de sortie** déjà placés, puis ouvre ce niveau.
3. **Peindre l'intérieur dans Tiled** : ouvrir `assets/maps/interior_1.tmj`. Le modèle utilise des tuiles provisoires : repeindre le sol et les murs. Le calque `collision` entoure déjà la pièce.
4. Revenir dans l'éditeur pour **meubler** la pièce avec des décors, ajouter des murs invisibles, déplacer le départ du joueur ou la porte de sortie.
5. Retourner au village (PageUp / PageDown), choisir l'outil **Portes**, sélectionner la destination `interior_1`, et **tracer la zone devant la porte de la maison**.
6. En jeu : se placer dans la zone et appuyer sur la touche **Interaction** (F par défaut) : fondu au noir, chargement, fondu retour. La porte de sortie (destination `@back`) ramène le joueur devant la porte par laquelle il est entré.

### Règles

- Les portes ne s'ouvrent **qu'entre deux vagues** (« Les portes sont verrouillées pendant la vague » sinon). Dans une maison, elles servent toujours à sortir.
- Pendant que le joueur est dans une maison, **la vague est en pause** ; elle reprend quand il ressort. Il n'y a ni ennemi ni marchand dans une maison.
- Le joueur arrive au **point de départ** du niveau d'arrivée (réglable avec l'outil « Départ du joueur »).
- Les maisons peuvent s'imbriquer (une porte dans un intérieur peut mener ailleurs) : le jeu garde la liste des niveaux traversés.
- Une porte vers un niveau inexistant affiche « Cette porte ne mène nulle part » au lieu de planter.

---

## Modèles 3D

Le jeu peut afficher des modèles 3D (fichiers Wavefront **`.obj`**) sur la carte : cristaux, orbes, **sorts vus du dessus**, objets qui tournent...

1. Déposer le fichier dans **`assets/models/`** et appuyer sur **R** dans l'éditeur.
2. Outil **Modèles 3D** : choisir le modèle, régler **taille** (en pixels), **rotation** (degrés par seconde) et **inclinaison** de la vue (90° = vu exactement du dessus), puis cliquer pour le poser.

Trois modèles d'exemple : `crystal`, `pyramid`, `orb`.

**Comment c'est dessiné** : il n'y a pas d'OpenGL. Chaque triangle est projeté par le code, éclairé (lumière directionnelle), trié du plus loin au plus proche, puis dessiné avec les primitives de SFML. Cela convient aux modèles légers (quelques centaines de triangles). Le modèle est recentré et ramené à un rayon de 1 au chargement, donc la taille ne dépend pas de l'unité utilisée dans le logiciel de modélisation. Seuls les sommets (`v`) et les faces (`f`, polygones découpés en triangles) sont lus : ni textures, ni couleurs, ni matériaux. La couleur est un réglage du jeu.

**Utiliser un modèle dans un sort (plus tard)** :

```cpp
const Model3D* orb = m_models.get("orb");
orb->draw(m_window, position, 24.f /*rayon px*/, angleDeg, 90.f /*vue du dessus*/, sf::Color(255, 120, 40));
```

---

## Cinématiques

Une cinématique est une suite d'étapes décrite dans un fichier JSON, dans **`assets/cinematics/<nom>.json`**. Aucun code à écrire.

```json
{
  "skippable": true,
  "steps": [
    { "type": "fade",      "from": 1, "to": 0, "duration": 1.5 },
    { "type": "letterbox", "amount": 1, "duration": 0.6 },
    { "type": "camera",    "x": 320, "y": 240, "zoom": 1.2, "duration": 2.5 },
    { "type": "text",      "speaker": "Narrateur", "text": "Le village dort...", "duration": 4 },
    { "type": "sound",     "name": "horn" },
    { "type": "shake",     "intensity": 6, "duration": 0.8 },
    { "type": "letterbox", "amount": 0, "duration": 0.6 }
  ]
}
```

| Étape | Champs | Effet |
|---|---|---|
| `wait` | `duration` | pause |
| `fade` | `from` (facultatif), `to`, `duration` | fondu vers ou depuis le noir (0 = rien, 1 = noir). Sans `from`, part de l'état actuel |
| `camera` | `x`, `y`, `zoom` (facultatif), `duration` | déplace la caméra en douceur vers ce point du monde. Elle revient au joueur à la fin |
| `text` | `speaker` (facultatif), `text`, `duration` (facultatif) | boîte de dialogue, texte « machine à écrire ». Sans durée : 0,05 s par caractère, au moins 2 s |
| `sound` | `name` | joue `assets/sounds/<name>` |
| `music` | `name` (`""` ou `"stop"` : coupe) | change la musique (`assets/music/<name>`) |
| `shake` | `intensity`, `duration` | tremblement de l'écran qui s'éteint |
| `letterbox` | `amount` (0 à 1), `duration` | bandes noires de cinéma |

Les étapes se jouent l'une après l'autre ; `sound` et `music` sont instantanées. Une étape inconnue ou mal formée est ignorée avec un message dans la console.

**Déclenchement** :
- **Introduction** : « Jouer » dans le menu principal lance `intro.json` si le fichier existe (supprimer le fichier pour l'enlever).
- **Zone** : l'outil Déclencheurs de l'éditeur pose une zone ; la cinématique se joue quand le joueur y **entre**, une seule fois ou à chaque entrée.
- **Test** : le bouton « Tester la cinématique » du panneau, sans quitter l'éditeur.

On passe une cinématique avec **Entrée**, **Espace**, **Échap**, un clic, ou A / Start à la manette (sauf si `"skippable": false`). Pendant une cinématique, le jeu est figé.

Deux exemples fournis : `intro` (18 s) et `demo`.

---

## Son et musique

Les fichiers audio se déposent dans **`assets/sounds/`** (effets) et **`assets/music/`** (musiques), en `.wav`, `.ogg`, `.flac` ou `.mp3`. Un fichier absent n'est pas une erreur : un avertissement s'écrit **une seule fois** dans la console et le jeu continue en silence.

Les ressources fournies sont des **sons synthétisés provisoires** (générés par `tools/generate_assets.py`) : à remplacer par les vôtres en gardant les mêmes noms.

| Fichier (`assets/sounds/`) | Quand |
|---|---|
| `swing` | coup d'arme de mêlée (plus aigu avec la lance, plus grave avec le marteau) |
| `arrow` | tir à l'arc |
| `hit` | coup porté à un ennemi (hauteur légèrement aléatoire) |
| `death` | mort d'un ennemi |
| `hurt` | le joueur perd de la vie |
| `dodge` | roulade |
| `coin` | ramassage d'une pièce |
| `buy`, `error` | achat réussi, achat impossible |
| `horn` | début d'une vague |
| `zap` | éclair de l'enchantement Foudre |
| `door` | passage d'une porte |
| `menu_move`, `menu_select` | navigation et validation dans les menus |
| `gameover` | mort du joueur |

| Fichier (`assets/music/`) | Quand |
|---|---|
| `village` | menus, pauses entre les vagues, intérieurs |
| `battle` | pendant une vague |

Les musiques sont lues **en boucle et en streaming** (jamais chargées entièrement en mémoire). Une cinématique peut changer ou couper la musique avec l'étape `music`. Un niveau peut avoir sa propre musique avec le champ `"music"` de son `.level.json` (à écrire à la main pour l'instant).

**Volumes** : Options > Volume général, musique, effets (de 0 à 100 %, par pas de 10). Le volume réel est « général × catégorie ». Les réglages sont sauvegardés dans `settings.json`.

---

## Organisation du projet

```
MonJeu/
│
├── assets/
│   ├── textures/
│   │   ├── MC32pxTextures1.png   // tileset (tuiles 32x32, espacement 2 px, 58 colonnes)
│   │   ├── chevalier.png         // joueur
│   │   └── gobelin.png           // goblin
│   │
│   ├── maps/
│   │   ├── test.tmj              // carte Tiled du village (en cours, niveau1.tmj à venir)
│   │   ├── test.level.json       // créé par l'éditeur : décors, portes, zones... (+ .bak)
│   │   ├── interior_template.tmj // modèle d'intérieur (14 x 10)
│   │   └── interior_1.tmj ...    // intérieurs créés depuis l'éditeur
│   │
│   ├── props/                    // images de décors + props.json (définitions et collisions)
│   ├── models/                   // modèles 3D .obj
│   ├── cinematics/               // cinématiques .json
│   ├── sounds/                   // effets sonores
│   ├── music/                    // musiques
│   ├── data/                     // weapons.json, enemies.json (prévu)
│   └── fonts/                    // font.ttf : police des menus et de l'éditeur
│
├── include/
│   ├── Game.hpp         Map.hpp         Player.hpp      Camera.hpp     Ennemies.hpp
│   ├── Projectile.hpp   Enchantment.hpp Settings.hpp    Menu.hpp       Weapon.hpp
│   ├── LevelData.hpp    PropLibrary.hpp Model3D.hpp     Cinematic.hpp
│   └── AudioManager.hpp Editor.hpp      FileUtil.hpp
│
├── src/
│   └── (un .cpp par en-tête, sauf Enchantment et Weapon qui sont des en-têtes seuls) + main.cpp
│
├── tools/
│   └── generate_assets.py       // génère les ressources d'exemple (sons, décors, modèles...)
│
├── CMakeLists.txt
├── run.ps1
├── settings.json                // créé automatiquement (options, volumes, touches)
└── README.md
```

### Rôle des classes

| Classe | Responsabilité |
|---|---|
| `Game` | fenêtre, boucle principale (`événements → update → draw`), liste des ennemis, textures partagées |
| `Player` | déplacement (clavier + manette), orientation, collisions, attaque |
| `Camera` | `sf::View` qui suit le joueur |
| `Map` | chargement du `.tmj`, dessin des tuiles, calque de collision, cases modifiables, zones bloquantes supplémentaires (décors) |
| `Ennemies` | trois types (goblin, araignée, orc) avec machine à états `Poursuite → Préparation → (Saut) → Récupération` |
| `Projectile` | flèche : trajectoire droite, disparaît contre un mur ou après sa portée |
| `Enchantment` (en-tête seul) | valeurs, prix et descriptions des 5 enchantements |
| `Settings` | touches configurables, plein écran, zoom ; sauvegarde et lecture de `settings.json` |
| `Menu` | liste d'entrées avec sélection (affichage et entrées gérés par `Game`) |
| `LevelData` | tout ce que l'éditeur ajoute à une carte (décors, murs, portes, zones, modèles) ; lecture / écriture de `.level.json` |
| `PropLibrary` | images de décors, leurs définitions (ancrage, échelle, collision) et leur dessin |
| `Model3D`, `ModelLibrary` | chargement d'un `.obj`, projection et dessin ; bibliothèque de modèles |
| `Cinematic` | déroulement d'une cinématique JSON (logique pure : fondu, caméra, texte, événements) |
| `AudioManager` | effets sonores (avec cache) et musique en streaming, volumes |
| `Editor` | éditeur de niveau : outils, annulation, aides visuelles, panneau |
| `FileUtil` | écriture atomique avec `.bak`, copie de fichier, liste de fichiers d'un dossier |

### Format des cartes (Tiled)

- carte orthogonale, tuiles de 32×32, couches enregistrées en **CSV**
- une couche de tuiles pour le décor
- une couche de tuiles nommée **`collision`** : une tuile posée = case bloquante (jamais dessinée)
- les valeurs de la couche de décor sont des GID bruts (`0` = case vide)

---

## Documentation technique

### Architecture

```
main ──> Game ──┬── Player          (entrées, déplacement, armes, vie, or, améliorations)
                ├── Camera          (sf::View qui suit le joueur, avec zoom)
                ├── Settings        (touches, plein écran, zoom ; fichier settings.json)
                ├── Menu x5         (principal, pause, game over, options, touches)
                ├── Map             (tuiles, collisions ; zones bloquantes des décors)
                ├── LevelData       (décors, portes, zones... du niveau en cours)
                ├── PropLibrary / ModelLibrary   (images et modèles 3D)
                ├── Cinematic       (déroulement d'une cinématique)
                ├── AudioManager    (sons et musique)
                ├── Editor          (outils d'édition ; modifie LevelData et Map)
                ├── Ennemies[]      (goblin / araignée / orc)
                ├── Projectile[]    (flèches)
                └── Coin[]          (pièces au sol)
```

- `Game` est le **seul** à connaître tous les objets : il les met à jour, applique les dégâts et décide de l'affichage.
- `Player` lit ses touches dans `Settings` (référence constante, donnée par `Game`, qui doit donc le déclarer **avant** le joueur). `Player`, `Ennemies` et `Projectile` ne connaissent sinon que la `Map` (passée en `const Map&`, pour interroger les collisions sans pouvoir la modifier).
- Les entités ne se connaissent pas entre elles. `Ennemies::update` **renvoie `true` quand son coup touche le joueur**, et c'est `Game` qui appelle `Player::takeDamage`. Cela évite les dépendances circulaires.

### Boucle de jeu

```
tant que la fenêtre est ouverte :
    dt = clock.restart()   (plafonné à 0,05 s)
    processEvents()        // événements ponctuels : fermeture, pause, changement d'arme, boutique
    update(dt)             // seulement si l'état est Playing
    render()
```

- **deltaTime** : tous les déplacements et minuteries utilisent `dt` (vitesse en px/s, durées en s), donc le jeu va à la même vitesse quel que soit le framerate (limité à 120 FPS).
- `dt` est plafonné à 0,05 s : après un gel ou une pause, les entités ne font pas un saut énorme.
- **Ordre d'`update`** (il compte) :
  1. joueur (entrées, déplacement), puis caméra
  2. attaques du joueur (mêlée, puis arc)
  3. flèches (déplacement, collisions avec murs et ennemis)
  4. ennemis (un coup qui touche blesse le joueur)
  5. ennemis morts : or laissé au sol, puis suppression avec `erase(remove_if(...))`
  6. pièces (aimant, ramassage)
  7. vagues (apparitions, fin de vague)
  8. test de mort du joueur

### Coordonnées et caméra

- Repère SFML : l'axe **Y est vers le bas**, et les angles sont mesurés **dans le sens horaire** depuis l'axe X.
- Le monde est en pixels, une tuile fait 32×32. La conversion position → tuile est `floor(position / 32)` (le `floor` est indispensable : une position -5 doit donner la case -1, pas 0).
- La **caméra** est une `sf::View` centrée sur le joueur. Fenêtre de 1920×1080 avec zoom ×2 : la vue couvre 960×540 px du monde (30×17 tuiles).
- L'**interface** (barre de vie, textes, menus) est dessinée après un `setView(getDefaultView())` : elle reste fixe à l'écran et n'est pas zoomée.
- Ordre de dessin (le dernier est au-dessus) : carte, marchand, pièces, ennemis, flèches, effet d'attaque, joueur, interface, puis l'overlay (pause, boutique, game over).

### Collisions

- La couche Tiled `collision` remplit un tableau `std::vector<bool> m_solid`, indexé par `x + y * largeur`. Une tuile posée = case bloquante. **Hors de la carte = bloqué**, ce qui ferme les bords sans rien peindre.
- `Map::isSolidRect(centre, demiTaille)` teste les **4 coins** de la hitbox, rognée de 0,01 px pour qu'une hitbox collée à un mur (bord pile sur la frontière entre deux cases) ne soit pas considérée comme dedans.
- **Résolution axe par axe** : on déplace d'abord en X et on annule si ça touche, puis on déplace en Y et on annule si ça touche. Si un axe est bloqué, l'autre continue : c'est ce qui donne le **glissement le long des murs**.
- La **hitbox est indépendante du sprite** (`m_halfSize`) : elle ne tourne pas avec lui.
- Limite : la méthode suppose qu'un déplacement par frame reste inférieur à une tuile. Avec `dt` plafonné à 0,05 s, c'est vrai jusqu'à 640 px/s ; le saut de l'araignée (700 px/s) pourrait traverser un mur sous 20 FPS.

### Cartes Tiled et tileset

- Le fichier `.tmj` est du JSON lu avec nlohmann/json. Les couches sont retrouvées **par leur nom** (`collision`), pas par leur position.
- Les couches de tuiles doivent être enregistrées en **CSV**, sinon `data` est une chaîne encodée.
- Les valeurs de `data` sont des **GID** : `0` = case vide, sinon identifiant de la tuile dans le tileset (`firstgid` vaut 1).
- Position d'une tuile dans l'image du tileset (32×32, **2 px d'espacement**, 58 colonnes) :

```
id = gid - 1
tx = id % 58          py = ty * (32 + 2)
ty = id / 58          px = tx * (32 + 2)
```

- Valeurs en dur dans `Map.hpp` (`TILESET_COLUMNS`, `TILESET_SPACING`) ; le `.tsx` externe n'est pas lu.
- Limites : les bits de retournement des GID (tuiles miroir ou pivotées) ne sont pas gérés, et chaque tuile est un `sf::Sprite` dessiné individuellement (~300 `draw` par frame, suffisant pour l'instant ; un `sf::VertexArray` ferait un seul appel).

### Orientation

- `m_facing` est un vecteur unitaire : **le stick droit s'il est actif, sinon la direction de marche, sinon le dernier regard** (il ne se remet pas à zéro quand on lâche les touches).
- Le sprite est dessiné regardant **vers le haut** : `setRotation(facing.angle() + 90°)`.
- Les armes, l'arc et la roulade utilisent `m_facing`. Ce sera aussi lui qui choisira le sprite directionnel en vue 3/4.

### Combat de mêlée

- **Cooldown** : un compteur décrémenté de `dt`, l'attaque part quand il est ≤ 0 puis il est remis à `cooldown`.
- **Les dégâts sont appliqués à l'instant du coup**, pas pendant l'animation :
  - zone en **arc** : `distance ≤ portée` **et** `|angle(facing, vers_ennemi)| ≤ arc / 2` (`Vector2::angleTo` donne un angle signé, d'où la valeur absolue) ;
  - zone en **cercle** (marteau) : le centre est `joueur + facing × décalage`, et l'ennemi est touché si `distance au centre ≤ rayon`.
- L'**effet visuel** (arc blanc ou cercle) dure 0,15 s et utilise la position, la direction et l'arme **mémorisées au moment du coup** : il ne suit ni la rotation ni le déplacement du joueur, et correspond exactement à la zone de dégâts.
- **Repoussement** : l'ennemi reçoit une vitesse de recul `direction × knockback` qui diminue à chaque frame (`v -= v × min(1, 8 × dt)`). La distance parcourue vaut environ `knockback / 8` : épée ≈ 31 px, lance ≈ 19 px, marteau ≈ 75 px.

| Arme | Zone | Dégâts | Recharge | Recul | Particularité |
|---|---|---|---|---|---|
| Épée | arc 160°, portée 80 | 25 | 0,4 s | 250 | polyvalente |
| Lance | arc 30°, portée 140 | 20 | 0,3 s | 150 | la plus rapide, longue portée |
| Marteau | cercle de rayon 60, centré à 70 px devant | 60 | 1,0 s | 600 | un goblin meurt en un coup |
| Arc | flèche, portée 500, vitesse 700 px/s | 15 | 0,5 s | 120 | touche un seul ennemi |

### Arc et projectiles

- Une flèche est un `Projectile` (rectangle 20×4) qui avance en ligne droite dans la direction du regard au moment du tir.
- Elle disparaît contre un mur (`Map::isSolidAt`, hors carte compris), après 500 px, ou au premier ennemi touché (**distance au centre de l'ennemi ≤ son rayon**, test de cercle).
- À 700 px/s et 120 FPS, une flèche avance de ~6 px par frame : pas de risque de traverser un ennemi.
- **Munitions** : `Player::m_arrows` (20 au départ) est décrémenté à chaque tir et `tryShoot` renvoie `false` à 0. `addArrows` est plafonné à la capacité du carquois (`m_maxArrows`), que `increaseMaxArrows` agrandit jusqu'à `MAX_ARROWS_CAP` (60).

### Dégâts et enchantements

**Tous les dégâts du joueur passent par `Game::dealDamage`** (coups de mêlée et flèches), ce qui garantit que les enchantements s'appliquent partout. Dans l'ordre :

1. **Coup critique** : tirage aléatoire (`std::mt19937`) ; en cas de succès, les dégâts sont doublés avant d'être appliqués.
2. `Ennemies::takeDamage` (dégâts, recul, clignotement, interruption éventuelle).
3. **Feu** : `applyBurn` — l'ennemi perd `dps × dt` de vie à chaque frame pendant 3 s. Pas de cumul : une nouvelle brûlure garde la plus forte valeur et relance la durée.
4. **Givre** : `applySlow` — l'ennemi utilise un `dt` multiplié par le facteur de ralentissement pour **tout** ce qu'il fait (déplacement, préparation, saut, récupération). Le recul et le clignotement gardent le vrai `dt`.
5. **Vampirisme** : le joueur regagne `dégâts × pourcentage` en vie.
6. **Foudre** : on cherche l'ennemi vivant le plus proche de la cible (à moins de 130 px) ; il reçoit `dégâts × fraction`, sans recul, et un éclair (`Bolt`) est affiché 0,15 s. L'éclair **n'enchaîne pas** et n'applique pas les autres enchantements, pour éviter les réactions en chaîne et les boucles.

- Les chiffres (dégâts de brûlure, durées, pourcentages, prix) sont tous dans `Enchantment.hpp`, qui sert aussi à générer les textes de la boutique : modifier une valeur met l'effet **et** l'affichage à jour.
- Les niveaux hors limites sont ramenés dans `[0, 3]` (`clampLevel`).
- Priorité des couleurs d'un ennemi : clignotement de coup, rouge (préparation), jaune (araignée vulnérable), orange (brûlure), bleu (gel), teinte normale.
- Un ennemi tué par la brûlure laisse son or comme les autres : le test de mort est fait après la mise à jour de tous les ennemis.

### Esquive

- **Maj gauche** (ou bouton 1) : roulade de 0,18 s à 650 px/s dans la direction de marche (vers l'avant si le joueur est immobile), recharge de 0,8 s.
- Pendant la roulade le joueur est **invincible** (`takeDamage` est ignoré) et ne peut ni attaquer ni tirer. Le sprite devient semi-transparent.
- Après un coup reçu : 0,6 s d'invincibilité, le sprite clignote.

### Ennemis : machine à états

Chaque ennemi a un `State` et un minuteur. Tous partagent la même classe, seules les **stats** (`Ennemies::statsFor`) et le déroulement changent.

```
              joueur à portée de déclenchement
   Chase ──────────────────────────────────────> Windup
     ^                                              │ fin de la préparation
     │                                              ├──(goblin, orc)────> frappe instantanée ──> Recover
     │                                              └──(araignée)───────> Leap (saut) ─────────> Recover
     └──────────────────── fin de la récupération ──────────────────────────────────────────────────┘
```

| | Goblin | Araignée | Orc |
|---|---|---|---|
| PV / vitesse / dégâts | 30 / 120 / 10 | 20 / 170 / 12 | 150 / 70 / 25 |
| Déclenche à | 45 px | 190 px | 75 px |
| Portée du coup | 55 px | 30 px (contact pendant le saut) | 95 px (zone) |
| Préparation / récupération | 0,4 s / 0,6 s | 0,5 s / 0,9 s | 0,8 s / 1,1 s |
| Taille (échelle) / demi-hitbox | 1 / 14 | 0,8 / 11 | 1,7 / 24 |
| Recul subi | 100 % | 100 % | 20 % |
| Un coup interrompt la préparation | oui | oui | **non** |
| Or laissé | 5 | 8 | 25 |

- **Signaux visuels** : rouge = attaque imminente (esquive ou frappe pour interrompre) ; jaune = araignée vulnérable après son saut (elle subit +50 % de dégâts) ; semi-transparent = vient d'être touché.
- **Araignée** : au début du saut, la direction est **figée** sur la position du joueur à cet instant. Elle parcourt 700 × 0,3 = 210 px et ne touche qu'une fois par saut. Se déplacer ou rouler sur le côté suffit à l'éviter.
- **Contre** : un coup reçu pendant la préparation (ou le saut) renvoie l'ennemi en `Chase` avec 0,15 s d'étourdissement, sauf pour l'orc qui n'est pas interruptible.
- Le comportement (`switch`) ne s'exécute que si l'ennemi n'est pas étourdi, mais le recul s'applique toujours.
- La **couleur** est décidée à un seul endroit en fin d'`update`, pour que plusieurs effets ne se marchent pas dessus (`setColor` *multiplie* la couleur de la texture : on peut assombrir ou teinter, pas éclaircir).
- L'araignée et l'orc réutilisent la texture du goblin (teinte et échelle) en attendant leurs sprites.
- Limite : pas de collision entre ennemis, ils peuvent se superposer.

### Placement des ennemis et du marchand

`Game::findFreePosition(distMin, distMax, demiTaille)` parcourt le centre de toutes les tuiles, **garde celles où une hitbox de cette taille ne touche aucun mur** et dont la distance au joueur est dans l'intervalle, puis en tire une au hasard. Si rien ne convient, elle assouplit les contraintes (distance quelconque, puis hitbox minuscule) avant de renvoyer la position du joueur en dernier recours. Les ennemis n'apparaissent donc jamais dans un mur, quelle que soit la carte.

### Or

- Un ennemi mort laisse une pièce de sa valeur (voir tableau). Les pièces à moins de 90 px sont **attirées** vers le joueur (320 px/s) et ramassées à moins de 20 px.
- L'or sert uniquement chez le marchand (voir plus haut).

### États du jeu

| État | Simulation | Entrées |
|---|---|---|
| MainMenu | non (la carte seule est dessinée derrière) | navigation de menu |
| Playing | oui | tout |
| Paused | non (monde figé + voile sombre) | navigation de menu |
| Shop | non | choisir / acheter / fermer |
| Options, Controls | non | navigation de menu, saisie d'une touche |
| GameOver | non | navigation de menu |
| Editor | non (l'éditeur a sa propre caméra) | souris et clavier de l'éditeur |
| Cinematic | non (la cinématique se déroule seule) | passer (Entrée, Espace, Échap, clic) |

Aiguillage dans `processEvents`, dans cet ordre : fermeture de la fenêtre → perte de focus → éditeur → cinématique → **attente d'une touche à assigner** (prioritaire, elle capte le prochain appui) → états de menu (`translateInput` puis `handleMenuInput`) → boutique → jeu.

- `restart()` réinitialise le joueur (`Player::reset()` remet aussi les armes, l'arc, la vie max et l'or à leurs valeurs de départ), vide les listes et relance la première pause. On **ne copie pas un `Player`** pour le réinitialiser : son `sf::Sprite` garde un pointeur vers la texture de l'objet d'origine.
- **Changer de mode d'affichage** : `RenderWindow::create` est appelé *après* la boucle d'événements (`m_recreateWindow`), jamais pendant la lecture de la file. La caméra est ensuite redimensionnée (`Camera::setSize`).
- La fenêtre en mode fenêtré n'est **pas redimensionnable** (`Titlebar | Close`) : l'interface est calculée à partir de la taille de la fenêtre, et une vue étirée la déformerait. En plein écran, la zone de monde visible dépend de la résolution de l'écran (même zoom, plus de pixels = plus de carte visible).

### Souris

- Les coordonnées d'un événement souris sont en pixels de la fenêtre ; elles sont converties avec `mapPixelToCoords(position, getDefaultView())` pour être dans le même repère que l'interface (qui est dessinée avec la vue par défaut).
- **Menus** : `menuLayout()` donne la position, la taille de texte et l'espacement du menu de l'état courant. `drawMenu` (affichage) et `menuItemAt` (détection du clic) utilisent **la même mise en page**, ce qui garantit que la zone cliquable correspond à ce qui est dessiné. La zone d'une entrée est un rectangle de 700 px de large, un peu plus haut que le texte, et l'entrée sélectionnée est mise en valeur par un bandeau.
- **Boutique** : `shopRowRect`, `shopTabRect` et `shopCloseRect` définissent les zones cliquables et servent aussi à dessiner. Survol d'une ligne = sélection, clic = achat, clic sur un onglet = changement d'onglet, clic sur « Fermer » ou clic droit = fermeture.
- Pendant la saisie d'une touche (options), un clic annule la saisie.
- **Verrou d'attaque** : la souris sert aussi à attaquer (clic gauche) et à tirer (clic droit). Sans précaution, cliquer sur « Reprendre » ou « Fermer » donnerait un coup involontaire dès le retour au jeu, et pourrait frapper le marchand (donc lancer la vague). À la première image qui suit un menu ou la boutique, `Game` pose donc `m_inputLock` : les attaques sont ignorées tant que les touches d'attaque et de tir, les boutons de souris et les boutons de manette concernés restent enfoncés. Le joueur peut se déplacer normalement pendant ce temps.

### Marchand frappable

`Game::playerAttack` utilise une seule fonction de test de zone (`inZone`, arc ou cercle selon l'arme) pour **les ennemis et le marchand**. Si le marchand est présent (phase de pause) et se trouve dans la zone, `hitMerchant` appelle `startWave` : la vague commence tout de suite, le marchand disparaît, et un message temporaire (`m_notice`, 2,5 s) s'affiche. Les flèches font de même quand elles passent à moins de 20 px de lui. Les enchantements ne s'appliquent pas au marchand.

### Touches configurables

- `Settings` associe chaque `Action` à un `Scancode` (position physique de la touche, donc indépendant de la disposition AZERTY ou QWERTY). Défauts : W A S D (Z Q S D en AZERTY), Espace, E, Maj gauche, F.
- `Settings::isPressed(action)` remplace les appels directs à `isKeyPressed` dans `Player`.
- Le **nom affiché** d'une touche vient de `Keyboard::getDescription` (nom localisé par le système), converti en UTF-8 ; il alimente les menus, l'invite du marchand et le rappel des commandes en bas de l'écran.
- `rebind` échange deux touches en cas de conflit. `Scan::Unknown` est ignoré.
- **Sauvegarde** dans `settings.json` (nlohmann/json), par exemple :

```json
{
    "fullscreen": false,
    "zoom": 2.0,
    "keys": { "MoveUp": 22, "MoveDown": 18, "Attack": 57, "Interact": 5 }
}
```

  Les valeurs sont les numéros de `Scancode`. À la lecture, un fichier illisible est ignoré (valeurs par défaut), un numéro de touche hors limites est ignoré, et le zoom est ramené entre 1 et 3.

### Entrées

- **Lecture en continu** (`isKeyPressed`, `isButtonPressed`, `getAxisPosition`) pour ce qui se maintient : déplacement, attaque, arc, esquive.
- **Événements** (`pollEvent`) pour ce qui doit se déclencher **une seule fois par appui** : changer d'arme, pause, navigation dans les menus et la boutique, achat, choix d'une touche.
- `Scancode` (position physique) pour les actions, les touches 1 2 3 et la navigation de menu : ça marche sur AZERTY sans configuration. `Key` pour les touches spéciales (flèches, Entrée, Espace, Échap).
- Zone morte des sticks : 0,2 pour le déplacement, 0,3 pour la visée. Les stick et boutons varient selon la manette ; les axes de visée sont regroupés dans `Player.cpp` (`Axis::Z` et `Axis::R`).

### Texte et police

Le jeu cherche une police dans l'ordre : `assets/fonts/font.ttf`, `C:/Windows/Fonts/arial.ttf`, puis une police DejaVu sous Linux. **Sans police, aucun texte ne s'affiche, la boutique ne s'ouvre pas et les menus sont désactivés** : le jeu démarre alors directement en partie (un message est écrit dans la console). Les textes UTF-8 passent par `sf::String::fromUtf8` pour que les accents s'affichent bien.

### Niveaux et fichier `.level.json`

Un **niveau** = une carte Tiled `assets/maps/<nom>.tmj` + un fichier optionnel `assets/maps/<nom>.level.json`. `Game::loadLevel(nom)` charge la carte, lit le `.level.json` (absent : valeurs par défaut), applique les données (`applyLevelData`), vide les ennemis, flèches et pièces (l'or resté par terre est ramassé avant, pour ne rien perdre) et prévient l'éditeur. Le village est `MAIN_LEVEL` (`"test"`, constante de `Game.hpp`).

```json
{
  "version": 1,
  "playerStart": [400, 300],
  "music": "",
  "tiles":     [ { "x": 3, "y": 4, "solid": true } ],
  "props":     [ { "def": "house", "x": 300, "y": 200 } ],
  "colliders": [ { "x": 10, "y": 20, "w": 30, "h": 40 } ],
  "spawns":    [ { "x": 50, "y": 60 } ],
  "doors":     [ { "x": 192, "y": 256, "w": 64, "h": 32, "target": "interior_1", "ax": -1, "ay": -1 } ],
  "triggers":  [ { "x": 0, "y": 0, "w": 64, "h": 64, "cinematic": "demo", "once": true } ],
  "models":    [ { "model": "crystal", "x": 100, "y": 100, "radius": 40, "spin": 45, "tilt": 40, "color": [200, 200, 255] } ]
}
```

- `tiles` ne contient que les cases qui **diffèrent de la carte Tiled** (une modification qui rétablit la valeur d'origine est retirée de la liste).
- Dans une porte, `ax` / `ay` = position d'arrivée dans le niveau cible ; `-1` = utiliser le point de départ de ce niveau. `target` vaut `"@back"` pour revenir au niveau précédent.
- Lecture **tolérante** : une entrée mal formée est ignorée sans empêcher de lire les autres ; un fichier illisible laisse les valeurs par défaut. La lecture se fait dans un objet neuf, qui remplace le niveau seulement s'il est valide.
- Écriture : `FileUtil::writeAtomic` (fichier `.tmp`, copie `.bak`, remplacement).

### Collisions des décors

`Map` possède, en plus de ses cases solides, une liste de rectangles bloquants (`m_colliders`) : les murs invisibles et la zone de collision de chaque décor posé (`PropLibrary::worldCollider` = position du décor + rectangle relatif × échelle). `applyLevelData` la reconstruit à chaque modification.

- `isSolidRect` teste d'abord les 4 coins de la hitbox contre les cases (comme avant), puis **le rectangle entier contre chaque zone bloquante** (intersection de rectangles). Tester seulement les coins laisserait passer un petit obstacle entièrement contenu dans la hitbox.
- `isSolidAt` (flèches) teste aussi les zones.
- Joueur, ennemis, flèches, placement des ennemis et du marchand utilisent ces mêmes fonctions : **aucun code de ces classes n'a changé** pour gérer les décors.
- Vérifié par des tests : chevauchement, hitbox collée à un décor (pas bloquée), petit obstacle dans la hitbox, glissement le long d'un mur.

### Éditeur : fonctionnement interne

- `Editor` ne dessine pas le monde : `Game` dessine carte, décors et modèles avec la vue de l'éditeur (`applyView`), puis l'éditeur ajoute ses aides (`drawWorldOverlay`) et son panneau (`drawUi`, vue par défaut).
- Il agit sur les **mêmes objets que le jeu** (`LevelData`, `Map`, `PropLibrary`), par référence, donc les modifications sont visibles et jouables immédiatement (F1 pour essayer, F1 pour revenir). `Game` fournit des fonctions de rappel (`onChanged`, `onSave`, `onSwitchLevel`, `onNewInterior`, `onExit`, `onTestCinematic`) : l'éditeur ne connaît ni les niveaux ni les fichiers.
- **Annuler** : avant chaque action, une copie complète de `LevelData` est empilée (60 maximum). Annuler remet la copie et recalcule les cases et collisions.
- **Peinture de cases** : une modification est ajoutée ou retirée dans `LevelData::tiles` selon qu'elle diffère ou non de `Map::isBaseSolid`.
- Le panneau est reconstruit à chaque image (`layoutUi`) à partir de l'état : la même fonction fournit les boutons pour l'affichage et pour la détection des clics.
- Lettres des raccourcis (Ctrl+S, Ctrl+Z, G, R) lues par `code` (la lettre inscrite sur la touche, donc correct en AZERTY) ; chiffres des outils lus par `scancode` (rangée du haut, sans Maj).

### Portes et changements de niveau

- Une porte est une zone ; `doorAt` renvoie celle qui contient le joueur. La touche Interaction essaie d'abord `tryEnterDoor`, puis la boutique.
- Le changement passe par une **transition** : fondu au noir (0,25 s), exécution de l'action (chargement du niveau, repositionnement du joueur), fondu retour. Le jeu est figé pendant la transition.
- `m_levelStack` mémorise les niveaux traversés avec la position de retour (juste sous la porte d'origine). Elle est **non vide quand le joueur est dans une maison** : cela suspend `updateWaves`, masque le marchand (`merchantPresent`) et affiche « À l'intérieur » à la place du compteur de vague.

### Déclencheurs

Chaque image, `checkTriggers` compare les zones où se trouve le joueur à celles de l'image précédente : une cinématique part quand le joueur **entre** dans une zone, jamais tant qu'il y reste. Les déclencheurs « une seule fois » sont mémorisés (`niveau#numéro`) jusqu'à la prochaine partie.

### Moteur de cinématiques

`Cinematic` est de la **logique pure** (aucun dessin, aucun son), donc testable. À chaque `update(dt)` elle avance dans la liste d'étapes : les étapes instantanées s'enchaînent dans la même image, une étape qui dure consomme le temps. Elle expose son état (opacité du fondu, bandes noires, caméra, tremblement, texte visible) et une file d'événements (sons, musique) que `Game` lit avec `takeEvents`. `Game::updateCinematic` applique la caméra (`Camera::setSize` pour le zoom), joue les sons, et rétablit la caméra normale à la fin. Le texte machine à écrire est découpé en lignes **avant** d'être révélé, pour que les mots ne sautent pas de ligne pendant la frappe ; la découpe et le comptage respectent les caractères UTF-8.

### Rendu 3D logiciel

Pour chaque triangle : rotation autour de l'axe vertical du modèle (rotation sur lui-même), puis rotation d'inclinaison autour de l'axe horizontal (la caméra), projection orthographique (x, y), profondeur = z moyen. Les triangles sont triés du plus loin au plus proche (algorithme du peintre). L'éclairage est diffus : `0,35 + 0,65 × max(0, normale · lumière)`, avec une normale toujours orientée vers la caméra (le sens des faces dans le fichier n'est pas supposé fiable). Tout est envoyé dans un seul `sf::VertexArray` par modèle. Limite de l'algorithme du peintre : des modèles concaves très complexes peuvent avoir de rares défauts d'ordre.

### Audio

`AudioManager` garde un cache de `sf::SoundBuffer` (un fichier est lu une seule fois) et une liste de `sf::Sound` en cours (32 au maximum ; au-delà, les nouveaux sons sont ignorés), nettoyée à chaque image. La musique est un `sf::Music` en streaming, bouclé ; demander la musique déjà en cours ne la relance pas. La musique voulue est décidée à chaque image par `Game::updateMusic` selon l'état (menus et pause : `village`, vague en cours : `battle`, musique de niveau, cinématique : laissée à la cinématique).

### Où régler l'équilibrage

| Quoi | Où |
|---|---|
| armes de mêlée et arc (valeurs de départ) | `defaultWeapons()` et `defaultBow()` dans `Player.cpp` |
| effet des améliorations | `UPGRADE_DAMAGE_FACTOR` et `UPGRADE_COOLDOWN_FACTOR` dans `Player.cpp` |
| roulade, invincibilité, vie max | constantes de `Player.hpp` |
| stats des ennemis | `Ennemies::statsFor` dans `Ennemies.cpp` |
| composition des vagues | `Game::startWave` |
| pauses, délais d'apparition, soin | constantes de `Game.hpp` |
| prix de la boutique (équipement, flèches) | `Game::itemCost` |
| enchantements : effets, durées, prix | `Enchantment.hpp` |
| flèches : départ, capacité maximale | `START_ARROWS` et `MAX_ARROWS_CAP` dans `Player.hpp`, `BREAK_ARROWS` dans `Game.hpp` |
| zoom de la caméra, plein écran, volumes | menu Options (sauvegardés dans `settings.json`) ; valeurs par défaut dans `Settings.hpp` |
| décors : collision, échelle, premier plan | éditeur (Décors), enregistré dans `assets/props/props.json` |
| niveau du village, musiques par défaut | `MAIN_LEVEL` dans `Game.hpp`, `Game::updateMusic` |
| touches par défaut | `Settings::resetKeys` dans `Settings.cpp` |

### Particularités de SFML 3 rencontrées

- `pollEvent()` renvoie un `std::optional` ; on récupère les données avec `event->getIf<sf::Event::1. marchand entre les vagues : achat et amélioration des armes (l'or est déjà collecté)
2. menu principal, options, configuration des touches
3. points d'apparition multiples placés dans Tiled (couche d'objets)
4. collision entre ennemis (séparation) et soins / bonus au sol
5. mode éditeur: debugX>()`.
- Un `sf::Sprite` **doit avoir une texture dès sa construction** et en garde un **pointeur** : la texture doit vivre au moins aussi longtemps que lui (et ne pas être copiée). Les textures sont donc partagées par référence.
- `sf::Font` se charge avec `openFromFile`, alors que `sf::Texture` utilise `loadFromFile`.
- `Vector2::normalized()` et `angle()` sont invalides sur un vecteur nul : chaque appel est protégé par un test de longueur.
- Les angles sont des `sf::Angle` (`sf::degrees(...)`), les rectangles ont `position` et `size`.
- La composante alpha d'une `sf::Color` est un entier de 0 à 255 (`std::uint8_t`).
- Les initialisations `{a, b}` n'acceptent pas les conversions implicites int → float : écrire `800.f`.

### Limites connues

- pas de collision entre ennemis ; poursuite directe (un ennemi peut rester coincé derrière un mur, un A* est prévu)
- une seule couche de tuiles est dessinée (la dernière couche non `collision` du `.tmj`)
- le texte, les menus, la boutique et l'éditeur dépendent d'une police
- l'éditeur ne permet pas de définir la musique d'un niveau (champ `music` à écrire à la main) ni la position d'arrivée d'une porte (champs `ax` / `ay`)
- l'annulation ne couvre pas les réglages des définitions de décors
- les décors sont triés en profondeur par rapport au joueur seulement, pas par rapport aux ennemis
- les modèles 3D : pas de textures ni de couleurs d'`.obj`, rendu logiciel adapté aux modèles légers
- pas de fenêtre de sélection de fichier : les images, modèles et cinématiques se déposent dans leur dossier
- le marchand peut être frappé par accident en passant près de lui avec l'arme en main
- la manette ne permet pas de choisir les touches clavier ni de piloter l'éditeur ; la molette ne fait pas défiler les menus
- l'effet d'attaque est un aplat blanc, sans animation ; les coups critiques n'ont pas de retour visuel
- les flèches ne se ramassent pas une fois tirées
- seules les options sont sauvegardées (pas de sauvegarde de partie)
- les stats sont dans le code (pas encore dans des fichiers JSON)
- les sons et musiques fournis sont synthétisés et provisoires ; l'araignée, l'orc et le marchand n'ont pas encore de sprite

---

## Compilation

### Prérequis

- CMake
- un compilateur C++17 : MinGW (MSYS2 UCRT64) avec Ninja, ou Visual Studio Build Tools
- Git (SFML et nlohmann/json sont téléchargés automatiquement par CMake)
- connexion internet au premier build (plus long qu'avant : SFML compile aussi son module audio)
- sous Linux : les bibliothèques de développement OpenAL, X11, OpenGL, udev et FreeType (sous Windows, tout est inclus)

### Commandes

```powershell
cmake -B build -G Ninja
cmake --build build
.\build\MonJeu.exe
```

Ou lancer `run.ps1` (configure, compile et lance le jeu). Dans VS Code, **Ctrl+Shift+B** exécute la tâche « Build and Run ».

**Version finale sans éditeur** : `cmake -B build -G Ninja -DENABLE_EDITOR=OFF` retire l'éditeur (plus d'entrée dans le menu principal, F1 sans effet). Le reste du jeu, y compris la lecture des niveaux créés avec l'éditeur, fonctionne identiquement.

Ajouter un nouveau fichier `.cpp` : l'ajouter à la liste `add_executable` du `CMakeLists.txt`, puis relancer la configuration.

### Problèmes courants

- **Projet déplacé** : supprimer le dossier `build/` (le cache CMake mémorise l'ancien chemin).
- **Changement de générateur** : supprimer `build/` également.
- **Erreur `Compatibility with CMake < 3.5`** (CMake 4.x) : le `CMakeLists.txt` contient `set(CMAKE_POLICY_VERSION_MINIMUM 3.5)`.
- Les chemins des assets sont relatifs au dossier de lancement : lancer le jeu depuis la racine du projet.
- Ne jamais versionner `build/` (l'ajouter au `.gitignore`).

---

## État d'avancement

### Fait
- [x] fenêtre, boucle de jeu, `deltaTime`
- [x] classes `Game`, `Player`, `Camera` (avec zoom), `Map`
- [x] chargement d'une carte Tiled avec tileset à textures
- [x] collisions joueur/décor (couche `collision`, déplacement axe par axe)
- [x] sprite du joueur, orientation, clavier et manette (stick droit pour viser)
- [x] armes de mêlée : épée, lance, marteau, changement d'arme, effet visuel de l'attaque
- [x] vie du joueur, invincibilité brève, barre de vie
- [x] ressenti des coups : clignotement, repoussement, étourdissement
- [x] arc et projectiles (flèches)
- [x] ennemis à comportements différents : goblin, araignée (saut), orc (frappe en zone)
- [x] vagues avec pause entre deux, soin entre les vagues
- [x] or : drop des ennemis, ramassage avec aimant, compteur
- [x] esquive du joueur (roulade avec invincibilité)
- [x] états du jeu : pause (Échap), game over avec rejouer
- [x] marchand entre les vagues : améliorations des armes et de l'arc, potion, vie maximale, flèches, carquois
- [x] flèches en nombre limité (réapprovisionnées à chaque vague)
- [x] enchantements (Feu, Givre, Foudre, Vampirisme, Coup critique), dans un onglet de la boutique
- [x] ennemis et marchand placés automatiquement sur des cases libres
- [x] interface en jeu : vie, armes, or, vague (texte si une police est trouvée)
- [x] menu principal, pause, game over avec menus, utilisables à la souris
- [x] boutique cliquable (lignes, onglets, bouton Fermer)
- [x] frapper le marchand lance la vague suivante immédiatement
- [x] options : plein écran, zoom, volumes ; touches du clavier configurables ; sauvegarde dans `settings.json`
- [x] éditeur de niveau : cases solides, décors, murs invisibles, apparitions, portes, déclencheurs, modèles 3D, départ ; annulation ; sauvegarde atomique avec `.bak` ; sauvegarde automatique
- [x] décors en images posés par-dessus le terrain, avec collision propre et tri en profondeur
- [x] système de maisons : portes, intérieurs créés depuis un modèle, transitions en fondu, retour devant la porte
- [x] modèles 3D (.obj) affichés dans le monde
- [x] cinématiques en JSON (fondu, caméra, texte, son, tremblement, bandes noires), introduction et déclencheurs de zone
- [x] sons et musiques (effets, boucle de musique contextuelle, volumes)

### En cours
- [ ] carte (`niveau1.tmj`) et tileset
- [ ] sprites de l'araignée et de l'orc (placeholders : le goblin teinté et redimensionné)

### À faire (dans cet ordre)
1. stats (armes, ennemis, vagues) dans des fichiers JSON avec rechargement à chaud, et affichage de debug (hitboxes, FPS) dans l'éditeur
2. maisons : intérieurs meublés avec des personnages à qui parler (dialogues, réutilisant le moteur de cinématiques)
3. collision entre ennemis (séparation) et soins / bonus au sol
4. animations et sprites directionnels (vue 3/4, hitbox aux pieds), sprites de l'araignée, de l'orc et du marchand
5. sorts utilisant les modèles 3D (projectile magique vu du dessus)
6. pathfinding (A*) pour éviter que les ennemis se coincent derrière les murs
7. village à défendre (barre de vie du village, ennemis qui le ciblent)
8. choix des touches de la manette, molette dans les menus, éditeur à la manette
9. sauvegarde de partie

> Toutes les stats (armes, arc, ennemis, vagues) sont aujourd'hui dans le code. Les passer dans des fichiers JSON avec rechargement à chaud rendra l'équilibrage beaucoup plus rapide.

---

## Notes de conception

- **Vue 3/4** envisagée : personnages vus de face ou de profil, sprites par direction et animations. `m_facing` reste le cœur du système (il choisit le sprite et oriente les armes). La rotation du sprite actuelle est provisoire.
- Le jeu doit d'abord être amusant avec des formes simples, les animations viennent ensuite.
- Les textures sont chargées **une seule fois** et partagées par référence, car un `sf::Sprite` garde un pointeur vers sa texture.