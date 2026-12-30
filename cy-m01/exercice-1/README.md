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
```

Ici, `chiffre` vaut `"AKJFKSP"` et `clair` vaut de nouveau `"BONJOUR"`.

Ce qui est conservé tel quel : la casse (`Bonjour` donne `Akjfksp`), les espaces, les chiffres, la ponctuation et les accents.

Ce qui est refusé avec une erreur :
- un mot-clé qui n'est pas un texte (`TypeError`) ;
- un mot-clé vide, ou avec un espace, un chiffre ou un accent (`ValueError`) ;
- un mot-clé qui ne protège rien, comme `ABCD` (`ValueError`).

## 5. Lancer les tests
Depuis le dossier `cy-m01/exercice-1`, lancer :

```bash
python3 -m unittest -v
```

Chaque test affiche `ok` quand il réussit. Si un test échoue, Python montre la ligne et la valeur attendue.

## 6. Pourquoi la règle d'or est respectée
La règle d'or dit qu'une lettre protégée ne doit renvoyer qu'à une seule lettre d'origine. Sinon, on ne pourrait pas revenir au texte de départ.

Elle est respectée parce que l'alphabet protégé contient 26 lettres toutes différentes :
- on écrit d'abord les lettres du mot-clé, en ne gardant qu'une fois chaque lettre ;
- on ajoute ensuite les lettres de l'alphabet qui n'ont pas encore été utilisées ;
- chaque lettre de `A` à `Z` apparaît donc une seule fois : 26 lettres, toutes différentes.

Comme il n'y a aucun doublon, deux lettres d'origine ne donnent jamais la même lettre protégée, et `deproteger(proteger(x))` redonne toujours `x`.

## 7. Limites
- **Analyse de fréquence** : une même lettre donne toujours la même lettre protégée (`O` donne toujours `K` avec `YAOUNDE`). Dans un long texte, on compte les lettres les plus fréquentes (en français, `E` est la plus fréquente) et on devine peu à peu l'alphabet protégé, sans connaître le mot-clé. Garder les espaces aide encore à deviner, car on voit la taille des mots.
- **Z reste Z avec `YAOUNDE`** : `Z` est la dernière lettre ajoutée, elle retombe donc à sa place d'origine. Cela ne casse pas le retour au texte, mais une lettre qui ne change pas donne une petite information. Un mot-clé plus long, ou qui contient une lettre de la fin de l'alphabet, réduit ce problème.
- **Accents** : les lettres accentuées ne sont pas protégées et restent lisibles.
