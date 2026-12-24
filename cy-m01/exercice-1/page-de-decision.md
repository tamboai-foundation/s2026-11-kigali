# Page de décision : protection d'un texte alphabétique

Lot 1, Conception (Mbialeu Tiako, Sandratra Rabenanahary)

## Deux méthodes proposées (différentes du simple décalage)

| | Méthode A : substitution par mot-clé | Méthode B : inversion de l'alphabet |
|---|---|---|
| Principe | On construit un alphabet mélangé à partir d'un mot-clé secret | A devient Z, B devient Y, C devient X, etc. |
| Exemple BONJOUR | AKJFKSP (avec le mot-clé YAOUNDE) | YLMQLFI |
| Règle d'or | Respectée | Respectée |
| Point faible | Dépend d'un mot-clé à garder secret | Aucun secret : qui connaît la méthode déprotège |

Une troisième piste, l'échange de lettres par paires (A↔B, C↔D, etc.), donne APMIPVQ pour BONJOUR. Elle a le même défaut que la méthode B : pas de clé.

## Méthode choisie : A, substitution par mot-clé

C'est la seule des méthodes proposées qui a une clé secrète. Connaître la méthode ne suffit donc pas à lire un texte protégé.

## Construction de l'alphabet protégé (mot-clé YAOUNDE)

1. On écrit le mot-clé en majuscules : `YAOUNDE`.
2. On supprime les lettres répétées, en gardant la première apparition (aucune ici).
3. On ajoute à la suite les lettres restantes de l'alphabet, dans l'ordre.

```
Origine : A B C D E F G H I J K L M N O P Q R S T U V W X Y Z
Protégé : Y A O U N D E B C F G H I J K L M P Q R S T V W X Z
```

Donc A devient Y, B devient A, C devient O, D devient U, E devient N, etc.

## Vérification de la règle d'or, faite sur papier

L'alphabet protégé contient 26 lettres, toutes différentes : chaque lettre de A à Z y apparaît une seule fois. Deux lettres d'origine ne donnent donc jamais la même lettre protégée, et on peut toujours revenir au texte d'origine.

## Exemple fait à la main : BONJOUR devient AKJFKSP

B devient A, O devient K, N devient J, J devient F, O devient K, U devient S, R devient P.

Pour déprotéger, on lit le tableau dans l'autre sens : A devient B, K devient O, J devient N, F devient J, K devient O, S devient U, P devient R, ce qui redonne BONJOUR.

## Règles sur les espaces, les majuscules et les accents

- **Espaces, chiffres, ponctuation** : recopiés tels quels.
- **Majuscules et minuscules** : la casse est conservée. « Bonjour » devient « Akjfksp ». Le texte déprotégé est donc identique à l'original.
- **Accents** (é, è, à, etc.) : recopiés tels quels, sans être protégés. Aucune lettre protégée n'est un accent, donc il n'y a pas de confusion au retour. Limite connue : les lettres accentuées restent lisibles.
- **Mot-clé valide** : uniquement des lettres, sans accent. Il est mis en majuscules avant usage. Un mot-clé vide est refusé.

NB : Un mot clé avec espace, chiffre ou accent est refusé avec une erreur

## Point faible connu

Si le mot-clé est court, les dernières lettres de l'alphabet restent parfois inchangées. Avec YAOUNDE, seul Z reste Z. Un mot-clé plus long est préférable.
L'analyse de fréquence : une lettre donne toujours la même lettre, donc on peut deviner le E.

## Critère pour le Lot 2 (Code)

`deproteger(proteger(x)) == x` pour toute entrée valide.
