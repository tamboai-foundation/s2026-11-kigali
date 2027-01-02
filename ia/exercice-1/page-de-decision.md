# Page de décision : F1-22, le clavier de la messagerie

Lot 1, conception. Cette page est écrite avant le code : elle fixe les choix que le code et les tests vont suivre.

## 1. Ce que doit faire le clavier
- S'entraîner sur au moins 200 phrases écrites par l'équipe.
- Après un mot, proposer les 3 mots qui suivent le plus souvent, avec leur fréquence.
- Continuer à apprendre à chaque message envoyé, sans tout relire depuis le début.

## 2. L'idée choisie : compter quel mot vient après quel mot
Le clavier garde un tableau : pour chaque mot, combien de fois chaque autre mot est venu juste après lui. On appelle cela un modèle « à un mot de contexte ». Il ne regarde que le mot précédent, ce qui colle à la consigne : « le clavier prend le mot précédent et regarde ce qui vient après le plus souvent ».

Pourquoi ce choix : il est simple, on peut le refaire à la main, et chaque proposition s'explique par un comptage.

## 3. Comment on découpe un message en mots
Règles choisies :
- Tout est mis en minuscules : `Salut` et `salut` sont le même mot.
- Les lettres accentuées sont gardées : `à`, `reçu`.
- Les apostrophes et les traits d'union restent dans le mot : `j'arrive`, `c'est`, `laisse-moi` sont chacun un seul mot.
- Les chiffres sont des mots : `5` est un mot.
- La ponctuation (`?`, `!`, `.`, `,`) est ignorée : elle ne fait pas partie des mots.
- Au début de chaque message, on ajoute un mot spécial `<début>`, pour que le clavier puisse aussi proposer le premier mot d'une phrase.

Exemples :
- `Tu as push ?` donne `tu`, `as`, `push`.
- `J'arrive dans 5 min` donne `j'arrive`, `dans`, `5`, `min`.
- `Laisse-moi deux minutes !` donne `laisse-moi`, `deux`, `minutes`.

On n'apprend pas de mot de fin de phrase : le clavier propose le mot suivant, il ne décide pas quand le message s'arrête.

## 4. Fréquences et départage
- **Fréquence d'une suite** = combien de fois ce mot est venu après, divisé par le nombre total de suites de ce mot, en pourcentage. Ainsi, **toutes les suites d'un mot font toujours 100 % au total** (premier test de la consigne).
- **Arrondis** : avec trois suites à égalité, chacune vaut 33,33… %, et les valeurs affichées arrondies peuvent faire 99,99 %. Le calcul garde les valeurs non arrondies (l'arrondi ne sert qu'à l'affichage), et le test « 100 % » accepte un très petit écart (`assertAlmostEqual` en Python).
- **Les 3 propositions** sont les 3 suites les plus fréquentes. Leur total peut être inférieur à 100 % s'il y a d'autres suites.
- **En cas d'égalité**, on classe par ordre alphabétique. Sans cette règle, le résultat pourrait changer d'un lancement à l'autre et les tests ne seraient pas stables.

## 5. Exemple réel, avec le corpus de Brayan (20 phrases)

| Après le mot | Suites et fréquences |
|---|---|
| `<début>` | `je` 20 %, `on` 15 %, `tu` 10 %, puis beaucoup de mots à 5 % |
| `je` | `fais` 25 %, `suis` 25 %, `te` 25 %, `vérifie` 25 % |
| `le` | `commit` 25 %, `lien` 25 %, `point` 25 %, `retour` 25 % |

Après `je`, les quatre suites sont à égalité : les 3 propositions sont `fais`, `suis`, `te` (ordre alphabétique), et `vérifie` n'est pas affiché.

## 6. Apprendre à chaque message
Quand un message est envoyé, on ne recompte que les paires de mots de ce message, et on les ajoute au tableau. On ne relit pas les messages précédents.

Exemple : on envoie `je suis prêt`. La suite `suis` après `je` passe à 2 fois sur 5 : `suis` 40 %, `fais` 20 %, `te` 20 %, `vérifie` 20 %. Les propositions après `je` deviennent `suis`, `fais`, `te` : **un nouveau message a changé les propositions** (troisième test de la consigne).

## 7. Cas limites
- **Mot jamais vu** (par exemple `zzz`) : le clavier ne plante pas et ne propose rien (liste vide). C'est le deuxième test de la consigne.
- **Mot écrit avec une majuscule** : il est passé en minuscules avant la recherche.
- **Texte vide** : le clavier propose les premiers mots de phrase (il utilise `<début>`).
- **Moins de 3 suites connues** : il propose ce qu'il a, sans en inventer.

- **Corpus de moins de 200 phrases** : le code fonctionne quand même, il apprend les phrases disponibles et affiche un avertissement avec le nombre de phrases. Il ne bloque pas, car on doit pouvoir le tester avant que le corpus soit complet. Les 200 phrases restent obligatoires pour le rendu final.
- **Corpus vide** : le clavier ne plante pas et ne propose rien.

## 8. Tests prévus
Les trois tests de la consigne :
1. Pour plusieurs mots, les fréquences de toutes leurs suites font 100 % au total (à un très petit écart d'arrondi près).
2. Un mot jamais vu ne fait pas planter le clavier et donne une liste vide.
3. Après l'envoi d'un nouveau message, les propositions changent.

Tests en plus :
- le découpage des exemples de la section 3 ;
- le départage par ordre alphabétique ;
- l'exemple `je suis prêt` de la section 6 ;
- le texte vide ;
- un corpus de moins de 200 phrases : avertissement, mais pas d'erreur.

## 9. Limites
- Le clavier ne voit qu'**un seul mot de contexte** : après `je`, il ne sait pas s'il s'agit de `je suis` ou de `je fais`, car il ne regarde pas ce qui précède.
- Avec peu de phrases (20 chez une seule personne), beaucoup de mots ont une seule suite et beaucoup d'égalités. Avec les 200 phrases de l'équipe, les fréquences deviennent plus utiles.
- Une faute de frappe est apprise comme un mot à part entière.
- Il propose des mots déjà vus : il ne peut pas inventer un mot nouveau.

## 10. Découpage du travail
- Lot 1, conception : cette page.
- Lot 2, code du clavier.
- Lot 3, tests.
- Lot 4, README.
- Corpus : chacun écrit ses phrases, puis elles sont réunies dans un fichier du dépôt.
