# CERICompiler

CERICompiler est un petit compilateur écrit en C++ qui permet de traduire un sous-ensemble du langage Pascal en code assembleur AT&T pour une architecture x86_64.

Le but de ce projet est de comprendre plus concrètement comment fonctionne un compilateur, depuis l’analyse lexicale jusqu’à la génération de code assembleur exécutable.

---

## Présentation du projet

Ce compilateur prend en entrée un programme écrit dans un langage proche de Pascal, puis le transforme en fichier assembleur `.s`.
Ce fichier peut ensuite être compilé avec `gcc` pour obtenir un programme exécutable.

Le projet s’appuie sur :

* **C++** pour l’analyse syntaxique et la génération de code
* **Flex++** pour l’analyse lexicale

---

## Structure du projet

```text
.
├── compilateur.cpp        # Code principal du compilateur
├── tokeniser.l            # Règles du lexeur Flex
├── tokeniser.cpp          # Fichier généré par flex++
├── tokeniser.h            # Définition des tokens
├── makefile               # Compilation du projet et lancement des tests
├── test.p                 # Test simple d’opérations arithmétiques
├── display_test.p         # Test de l’instruction DISPLAY
├── while_test.p           # Test de la boucle WHILE
├── for_test.p             # Test de la boucle FOR
├── case_test.p            # Test de l’instruction CASE
└── README.md              # Documentation du projet
```

---

## Compilation du projet

Pour compiler le compilateur, il faut utiliser les commandes suivantes :

```bash
make clean
make
```

Cela génère l’exécutable :

```bash
./compilateur
```

---

## Lancer les tests

Plusieurs fichiers de test sont déjà présents dans le projet pour vérifier que les principales fonctionnalités marchent bien.

### Test simple

```bash
make test
```

### Test de DISPLAY

```bash
make display
```

### Test de WHILE

```bash
make while
```

### Test de FOR

```bash
make for
```

### Test de CASE

```bash
make case
```

Chaque commande :

1. génère le fichier assembleur à partir du fichier `.p`
2. compile ce fichier assembleur
3. exécute le programme obtenu

---

## Utilisation du compilateur

Pour compiler manuellement un fichier Pascal et l’exécuter :

```bash
./compilateur < mon_programme.p > sortie.s
gcc -no-pie sortie.s -o mon_programme
./mon_programme
```

---

## Fonctionnalités prises en charge

Le compilateur gère actuellement plusieurs éléments importants du langage :

### Types supportés

* `INTEGER`
* `BOOLEAN`
* `DOUBLE`
* `CHAR`

### Expressions

* addition `+`
* soustraction `-`
* multiplication `*`
* division `/`
* modulo `%`
* opérateurs logiques `||` et `&&`
* comparaisons `==`, `!=`, `<`, `>`, `<=`, `>=`

### Instructions

* affectation de variables
* `DISPLAY`
* `IF ... THEN ... [ELSE ...]`
* `WHILE ... DO ...`
* `FOR ... TO ... DO ...`
* `FOR ... DOWNTO ... DO ...`
* `CASE ... OF ... [ELSE ...] END`
* blocs `BEGIN ... END`

### Déclarations

* déclaration de variables avec `VAR`

Exemple :

```pascal
VAR x, y : INTEGER.
```

---

## Objectif du projet

À travers ce projet, l’objectif était de mieux comprendre les différentes étapes de compilation :

* la reconnaissance des mots du langage
* l’analyse des expressions et des instructions
* la vérification de certains types
* la génération de code assembleur

C’est un projet qui m’a permis de voir plus concrètement le lien entre un langage de haut niveau et le code machine exécuté par l’ordinateur.

---

## Remarques

Les tests principaux du projet fonctionnent et montrent que le compilateur peut correctement :

* traduire plusieurs programmes simples
* générer de l’assembleur valide
* produire un exécutable fonctionnel

Ce projet reste bien sûr un compilateur simplifié, mais il permet déjà de manipuler plusieurs concepts importants vus en cours.

---

## Auteur

Fait par **ELINA BAZZAZ ABKENAR**, le **30/05/2025**
