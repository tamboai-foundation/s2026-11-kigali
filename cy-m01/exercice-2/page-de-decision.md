# Page de décision : exercice 2, une méthode paramétrable

## 1. Ce qu'on cherche
Une méthode qui reste la même, mais dont le résultat change selon des paramètres, et qui donne bien plus que les 25 possibilités du simple décalage.

## 2. Les méthodes comparées

| | Décalage (référence) | Chiffre affine | Chiffre de Vigenère |
|---|---|---|---|
| Idée | Chaque lettre avance de `k` places | Chaque lettre devient `(a × lettre + b) mod 26` | Chaque lettre avance du numéro de la lettre correspondante du mot-clé, qui revient en boucle |
| Paramètres | un nombre `k` | deux nombres `a` et `b` | un mot-clé |
| Nombre de possibilités | 25 | 311 (12 valeurs de `a` × 26 valeurs de `b`, sans le cas qui ne change rien) | 26 puissance n pour un mot-clé de n lettres : 17 576 avec 3 lettres, plus de 11 millions avec 5 lettres |
| Difficulté pour déprotéger | facile | demande l'inverse modulaire de `a` ; `a` doit être premier avec 26 | facile : on soustrait au lieu d'additionner |
| Faiblesse | une même lettre donne toujours la même lettre protégée | la même | une même lettre ne donne pas toujours la même lettre protégée |

## 3. Méthode choisie : le chiffre de Vigenère
Raisons du choix :
- Elle répond à la limite de l'exercice 1 : avec un alphabet protégé fixe, une lettre donne toujours la même lettre protégée, et l'analyse de fréquence retrouve l'alphabet. Avec Vigenère, une même lettre change selon sa place dans le texte.
- Elle est simple à expliquer et à programmer : on additionne pour protéger, on soustrait pour déprotéger.
- Le nombre de possibilités grandit très vite avec la longueur du mot-clé.

## 4. Principe
Chaque lettre a un numéro : A=0, B=1, ..., Z=25. La k-ième lettre du texte est décalée du numéro de la k-ième lettre du mot-clé. Quand le mot-clé est fini, on le reprend au début. Pour déprotéger, on décale dans l'autre sens.

## 5. Exemple fait à la main avec le mot-clé CLE (C=2, L=11, E=4)

| Lettre du texte | B | O | N | J | O | U | R |
|---|---|---|---|---|---|---|---|
| Numéro | 1 | 14 | 13 | 9 | 14 | 20 | 17 |
| Décalage (mot-clé) | 2 (C) | 11 (L) | 4 (E) | 2 (C) | 11 (L) | 4 (E) | 2 (C) |
| Nouveau numéro | 3 | 25 | 17 | 11 | 25 | 24 | 19 |
| Lettre protégée | D | Z | R | L | Z | Y | T |

`BONJOUR` devient `DZRLZYT`.

Avec le même mot-clé, `AAAA` devient `CLEC` : la même lettre `A` donne `C`, `L`, `E`, puis `C` de nouveau, car le mot-clé revient en boucle.

Pour déprotéger `DZRLZYT`, on soustrait les mêmes décalages : D (3) moins 2 donne 1 (B), Z (25) moins 11 donne 14 (O), et ainsi de suite jusqu'à `BONJOUR`.

## 6. Règle d'or
La règle d'or dit qu'une lettre protégée ne doit renvoyer qu'à une seule lettre d'origine.

À une place donnée du texte, le décalage est fixe. Ajouter un nombre modulo 26 ne fait jamais tomber deux lettres différentes sur la même lettre : 26 lettres d'origine donnent 26 lettres protégées toutes différentes. On sait donc toujours revenir en arrière, à condition de connaître la place de la lettre et le mot-clé.

Remarque : d'une place à l'autre, une même lettre protégée peut venir de deux lettres d'origine différentes. Par exemple, avec le mot-clé `B` la lettre `B` devient `C`, et avec le mot-clé `C` la lettre `A` devient aussi `C`. C'est voulu : c'est justement ce qui rend Vigenère plus difficile à casser, et ce n'est pas un problème tant que le mot-clé est connu pour déprotéger.

## 7. Règles choisies
- La casse est conservée.
- Les espaces, chiffres, ponctuation et accents sont recopiés tels quels, et ils ne font pas avancer le mot-clé : seules les lettres `A-Z` et `a-z` le font.
- Un mot-clé qui n'est pas un texte est refusé (`TypeError`).
- Un mot-clé vide, ou avec un espace, un chiffre ou un accent, est refusé (`ValueError`).
- Un mot-clé fait seulement de `A` est refusé (`ValueError`), car `A` ne décale de rien : rien ne serait protégé.

## 8. Point faible
Si le mot-clé est court et le texte long, le mot-clé se répète souvent. Un mot-clé d'une seule lettre revient même à un simple décalage (25 possibilités). Cette répétition peut être détectée (examen de Kasiski, voir le README). Plus le mot-clé est long, plus la méthode est solide.
