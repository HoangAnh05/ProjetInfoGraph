# Meduse Runner 2049

Animation 3D en temps réel réalisée par Anh et Matthis en C++ avec OpenGL. Elle suit Ryan et Joy à travers trois scènes dans un décor industriel sous-marin.

## Lancer l’animation

Les commandes ci-dessous ont été testées sur **Ubuntu 24.04, x86 64 bits**, avec GCC et CMake 3.28. Il faut une session graphique et un pilote compatible avec **OpenGL 4.0 ou une version ultérieure**. Le dépôt contient SFML 2.6.2 pour cette plateforme, ainsi que les modèles 3D, les textures et les shaders.

Installez les outils de compilation et les dépendances graphiques sur Ubuntu.

```bash
sudo apt update
sudo apt install build-essential cmake libglew-dev libgl-dev libglu1-mesa-dev \
  libfreetype6 libx11-6 libxcursor1 libxrandr2 libudev1
```

Ouvrez un terminal à la racine du projet, dans le dossier qui contient ce README. Compilez d’abord la bibliothèque graphique, puis compilez et lancez la cible `testing`.

```bash
cmake -S sfmlGraphicsPipeline -B sfmlGraphicsPipeline/build
cmake --build sfmlGraphicsPipeline/build --parallel 6
cmake -S sampleProject -B sampleProject/build
cmake --build sampleProject/build --target testing --parallel 6
./sampleProject/build/testing
```

L’animation démarre automatiquement. Les scènes **Bridge**, **Neon Encounter** et **Shooting** s’enchaînent en environ une minute, hors temps de chargement. Un écran noir marque chaque changement de scène. À la fin, le dernier plan reste affiché. Appuyez sur **F4** pour mettre en pause ou reprendre, ou fermez et relancez le programme pour revoir l’animation depuis le début.

Vous pouvez aussi regarder directement la [vidéo de l’animation](meduseRunner2049_matthis_anh.mp4).

## Organisation du projet

- Le point d’entrée de l’animation et la gestion des transitions se trouvent dans [sampleProject/testing.cpp](sampleProject/testing.cpp).
- La mise en place des scènes, la génération du décor et l’animation des tentacules se trouvent dans [sampleProject/scenes/](sampleProject/scenes/).
- Les exercices de TP `practical1.cpp` à `practical7.cpp` se trouvent dans [sampleProject/](sampleProject/).
- Les modèles des personnages, du pont et du mobilier, ainsi que leurs textures, sont dans [sfmlGraphicsPipeline/meshes/](sfmlGraphicsPipeline/meshes/).
- Les shaders pour la lumière, l’eau, l’écran de télévision et les particules sont dans [sfmlGraphicsPipeline/shaders/](sfmlGraphicsPipeline/shaders/).

## Préparer la remise du projet

Remettez le dépôt complet ou une archive contenant les dossiers `sampleProject/` et `sfmlGraphicsPipeline/`. Un clone Git ou une archive `.tar.gz` préserve les liens symboliques des bibliothèques Linux fournies. L’exécutable `testing` charge les ressources depuis le dossier source enregistré à la compilation. Après extraction ou déplacement du projet, relancez la configuration et la compilation.

Les dossiers `build/` générés par les commandes ci-dessus sont ignorés par Git. Vous pouvez les exclure de la remise. Le modèle d’origine du bras de Joy et son archive ZIP sont dans `sfmlGraphicsPipeline/meshes/arm-hand-sculpting/source/`. L’animation charge directement `sfmlGraphicsPipeline/meshes/arm-hand-sculpting/joy_arm.obj`.
