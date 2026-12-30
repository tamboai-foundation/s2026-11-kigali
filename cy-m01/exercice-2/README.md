# Exercice 2 — Méthode paramétrable : le chiffre de Vigenère

## 1. Objectif
Protéger et déprotéger un texte avec une méthode qui reste fixe, mais dont le résultat change selon un paramètre : le mot-clé. Cela donne bien plus que les 25 possibilités du simple décalage.

## 2. Principe
Chaque lettre a un numéro : `A`=0, `B`=1, ..., `Z`=25. La k-ième lettre du texte est décalée du numéro de la k-ième lettre du mot-clé. Quand le mot-clé est fini, on le reprend au début.
- `proteger(texte, mot_cle)` décale vers l'avant.
- `deproteger(texte, mot_cle)` décale dans l'autre sens et retrouve le texte d'origine.

Seules les lettres `A-Z` et `a-z` font avancer le mot-clé. La casse est conservée. Les espaces, chiffres, ponctuation et accents sont recopiés tels quels.

## 3. Exemple avec `CLE`
Le mot-clé `CLE` donne les décalages 2 (`C`), 11 (`L`) et 4 (`E`).

| Texte | B | O | N | J | O | U | R |
|---|---|---|---|---|---|---|---|
| Décalage | 2 | 11 | 4 | 2 | 11 | 4 | 2 |
| Résultat | D | Z | R | L | Z | Y | T |

`BONJOUR` donne `DZRLZYT`.

Avec le même mot-clé, `AAAA` donne `CLEC` : une même lettre ne donne pas toujours la même lettre protégée.

## 4. Utilisation
```python
from vigenere import deproteger, proteger

protege = proteger("BONJOUR", "CLE")
clair = deproteger(protege, "CLE")
```

Ici, `protege` vaut `"DZRLZYT"` et `clair` vaut de nouveau `"BONJOUR"`.

Ce qui est refusé avec une erreur :
- un mot-clé qui n'est pas un texte (`TypeError`) ;
- un mot-clé vide, ou avec un espace, un chiffre ou un accent (`ValueError`) ;
- un mot-clé fait seulement de `A`, comme `AAA` : il ne décalerait rien (`ValueError`) ;
- un texte qui n'est pas un texte (`TypeError`).

## 5. Lancer les tests
Depuis le dossier `cy-m01/exercice-2`, lancer :

```bash
python3 -m unittest -v
```

Chaque test affiche `ok` quand il réussit. Les tests vérifient les exemples (`DZRLZYT`, `CLEC`, un exemple classique), l'aller-retour `deproteger(proteger(x)) == x`, la conservation de la casse et des caractères hors lettres, et tous les cas refusés.

## 6. Limites
- **Mot-clé court sur texte long** : le mot-clé se répète, et cette répétition laisse des traces. Avec un mot-clé d'une seule lettre, on retombe sur un simple décalage (25 possibilités). Plus le mot-clé est long, plus la méthode est solide.
- **Examen de Kasiski** : quand un même groupe de lettres se retrouve à des endroits du texte dont la distance est un multiple de la longueur du mot-clé, il est protégé de la même façon. Par exemple, avec `CLE`, `BONBONBON` donne `DZRDZRDZR` : le groupe `DZR` revient toutes les 3 lettres. En mesurant les distances entre les groupes qui se répètent, on devine la longueur du mot-clé, puis on traite chaque « colonne » comme un simple décalage, qu'on casse par l'analyse de fréquence.
- **Accents** : les lettres accentuées ne sont pas protégées et restent lisibles.
