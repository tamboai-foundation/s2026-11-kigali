# Exercice 1 — Protection par alphabet protégé

## 1. Objectif
Protéger et déprotéger un texte alphabétique par substitution monoalphabétique à partir d'un mot-clé, en conservant la casse et les caractères hors `A-Z`.

## 2. Principe
À partir d'un mot-clé, `construire_alphabet_protege(mot_cle)` construit un alphabet protégé de 26 lettres sans doublons (mot-clé en majuscules suivi des lettres restantes de `A-Z`). `proteger()` applique la substitution via `str.maketrans` et `translate`, et `deproteger()` fait la correspondance inverse.

## 3. Exemple avec `YAOUNDE`
- Alphabet normal : `ABCDEFGHIJKLMNOPQRSTUVWXYZ`
- Alphabet protégé : `YAOUNDEBCFGHIJKLMPQRSTVWXZ`
- `BONJOUR` donne `AKJFKSP`

## 4. Utilisation
```python
from protection import deproteger, proteger

chiffre = proteger("BONJOUR", "YAOUNDE")
clair = deproteger(chiffre, "YAOUNDE")
