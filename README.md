# Firmware du clavier matrx v3

Le firmware ([QMK](https://qmk.fm) + [Vial](https://get.vial.today)) d'un clavier fait à la main : 75 touches, un bouton rotatif, 18 LEDs sur le bord et un petit écran.

*QMK/Vial firmware of a handmade keyboard: 75 keys, a knob, 18 edge LEDs and a small screen, with a dog living in it on one of the two versions.*

![Le chien](chien.gif)

## Deux versions

| Version | Disposition | Écran | Fichier à flasher |
|---|---|---|---|
| `vial`, par défaut | BÉPO | volume, CPU, RAM, heure, batterie | `matrx3-vial.uf2` |
| `azerty` | AZERTY Mac | un chien, les limites Claude, l'état Discord | `matrx3-azerty.uf2` |

Chacune a son dossier dans `matrx3/keymaps/`, et on peut changer l'une sans toucher à l'autre. Le reste de `matrx3/` est commun, sauf `pet/`, le chien, qui ne sert qu'à `azerty`.

Les fichiers prêts à flasher sont dans les [releases](https://github.com/mnapoli/matrx-firmware/releases/latest). Le programme qui donne au clavier l'heure et le reste est dans [matrx-screen](https://github.com/mnapoli/matrx-screen).

**Pour modifier le clavier avec Claude Code** : lui demander ce qu'on veut, avec le lien de cette page. **Claude** : lis [CLAUDE.md](CLAUDE.md) en entier avant de commencer.

## L'écran de la version par défaut

Dans `matrx3/screen.c` :

- si le programme Mac tourne ([matrx-screen](https://github.com/mnapoli/matrx-screen)) : CPU, RAM, heure ou batterie, au choix avec **Fn + bouton rotatif**. Le choix est gardé en mémoire ;
- sinon : le nom du clavier ;
- en haut à droite : « Fn » et « MAJ » quand ils sont actifs ;
- quand le volume change : le volume, pendant 1,5 s. Sans le programme Mac, le clavier ne connaît pas le volume et compte les crans du bouton.

Image à l'envers : passer à `QP_ROTATION_270` avec les décalages (40, 52). Police : Manrope (licence OFL). Pour refaire les polices : instancier `tools/manrope-latin-wght-normal.woff2` en TTF (graisses 500 et 600) avec fonttools, puis `qmk painter-make-font-image -s <taille> -u "éÉ"` et `qmk painter-convert-font-image -f mono16 -u "éÉ"`.

## Flasher

1. Faire apparaître la clé USB `RPI-RP2` : Fn + Échap, ou brancher en gardant Échap appuyée, ou appuyer deux fois vite sur RESET (au dos). Carte vierge : il suffit de la brancher. En dernier recours, garder BOOT (au dos) appuyé en branchant : ça marche même avec un firmware cassé.
2. Glisser le fichier `.uf2` voulu sur la clé. La carte redémarre seule.

Flasher une nouvelle version efface les changements faits dans Vial.

## Les touches de la version par défaut (BÉPO)

Dans `matrx3/keymaps/vial/keymap.c` :

- ç : Alt + c (avec Shift : Ç), l'ancienne touche ç ne fait rien. La touche vierge à droite du pouce retour arrière = Ctrl + Espace (Raycast) ;
- Auto Shift (touche gardée appuyée = majuscule), les deux Shift ensemble = Caps Word ;
- pouces : espace gardé = Alt gauche, retour arrière gardé = Alt droite ;
- Fn : la touche vierge à droite de Ctrl, gardée appuyée (appui court : Exposé). Fn + bouton rotatif = vue de l'écran, + Échap = flasher, + F11/F12 = luminosité, + Tab = Exposé, + espace = lecture, + retour arrière = muet, + flèches = volume et piste, + Shift gauche = Auto Shift oui/non.

## Les touches de la version AZERTY Mac

Dans `matrx3/keymaps/azerty/keymap.c`. Sur le Mac : disposition « Français » (pas « Français - PC »), et clavier de type **ANSI**, ce que macOS prend si on ne choisit rien. Si l'assistant s'ouvre, appuyer sur les touches qu'il demande (w à droite de Maj gauche). En ISO, @ et < sont inversés.

- rangée F : les fonctions Mac gravées sur les touches ; Fn + F1 à F12 = les vraies touches F ;
- Fn + @ = ` (avec Shift : £), Fn + Shift gauche = verrouillage des majuscules, Fn + flèches = début, fin, page haut, page bas. F5 et F6 seules ne font rien ;
- Fn gardée + bouton rotatif : choisir quoi faire avec le chien (croquette, jouer, câlin ou annuler). Relâcher Fn le fait ;
- pas d'Auto Shift ni de touches à double fonction, pas de Fn + Échap pour flasher (passer par RESET ou Échap au branchement).

## Le chien

Dans la version AZERTY, l'écran montre un berger australien sable merle (`matrx3/pet/`) :

- il gagne une croquette toutes les 300 frappes (9 au plus). Ventre et moral ne baissent que quand on tape, et il ne meurt jamais. Il grandit au 4e et au 15e jour d'utilisation. Son état est gardé en mémoire, même après un flash ;
- un changement de volume s'affiche en plein écran ;
- il dort après 5 minutes sans frappe (1 minute la nuit) ;
- avec le programme Mac : heure, limites Claude, état vocal Discord. Micro ouvert : LED vertes, plus fortes quand on parle, et le chien aboie toutes les 5 secondes ; micro coupé : rouges, et le chien a un os dans la gueule ; casque coupé : bleues ; hors salon : le jaune qui pulse ;
- il réserve quelques surprises certains jours. Il faut le programme Mac, le clavier seul ne connaît pas la date.

`pet.c` ne dépend pas de QMK : `python3 tools/sim.py image.png claude-adult-typing claude-open:5:900` le dessine sur l'ordinateur. Dessins : `tools/sprites.py`, polices : `tools/fonts.py`.

Le clavier peut garder un prénom, pour ses messages. Pour l'écrire : créer `matrx3/keymaps/azerty/owner.h` (ignoré par git) avec `#define PET_OWNER "Prénom"`, compiler et flasher une fois. Il reste ensuite dans la mémoire du clavier, même avec les versions suivantes.

## Changer les touches

https://vial.rocks dans Chrome, ou l'app Vial. Pour déverrouiller (testeur de touches compris) : garder Échap + Entrée appuyées.

## LED

L'effet est dans `matrx3/rgb_matrix_kb.inc` (durée du cycle et point bas). Vial ne le connaît pas : si on y choisit un autre effet, il faut reflasher une nouvelle version pour le retrouver.

## Recompiler

    brew install qmk/qmk/qmk    # installe aussi le compilateur, arm-none-eabi-gcc@8
    git clone https://github.com/vial-kb/vial-qmk ~/dev/keyboards/vial-qmk
    cd ~/dev/keyboards/vial-qmk && git checkout dd43959ae5c08d8a28d38a1acf7b04e86b14a344
    git submodule update --init --depth 1 lib/chibios lib/chibios-contrib lib/pico-sdk lib/printf

Puis, depuis ce dépôt :

    ./build.sh           # version par défaut
    ./build.sh azerty

Le `arm-none-eabi-gcc` tout court de Homebrew ne marche pas : il n'a pas la bibliothèque C. GitHub compile aussi les deux versions à chaque push (onglet Actions).

## Défaut du proto A : poussoir du bouton rotatif

Le poussoir (COL0 → D101 → ROW5) tombe sur la même position de matrice que ⌘ (SW66, COL0/ROW5) : appuyer sur le bouton envoie ⌘, et le firmware ne peut pas les distinguer.

Réparation : au dos, couper la piste COL0 qui part de la patte S1 d'ENC1 (168,9 ; 40,6), puis relier cette patte par un fil à la pastille COL8 de SW7 (187,7 ; 32,1). Le poussoir arrive alors en ligne 5, colonne 8, que le firmware connaît déjà (coupure du son). À corriger dans le schéma pour la carte suivante.

## Licence

GPL 2 ou plus récente, comme QMK : voir [LICENSE](LICENSE). Police Manrope : licence OFL, voir `matrx3/fonts/MANROPE-LICENSE.txt`.
