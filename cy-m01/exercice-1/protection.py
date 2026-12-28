"""Protection d'un texte alphabétique par substitution à partir d'un mot-clé.

Principe : on construit un alphabet protégé à partir d'un mot-clé secret,
puis chaque lettre du texte est remplacée par la lettre qui est à la même
place dans l'alphabet protégé.

Exemple avec le mot-clé YAOUNDE :
    alphabet normal  : ABCDEFGHIJKLMNOPQRSTUVWXYZ
    alphabet protégé : YAOUNDEBCFGHIJKLMPQRSTVWXZ
    BONJOUR devient AKJFKSP
"""

ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"


def _verifier_mot_cle(mot_cle):
    """Refuse un mot-clé qui n'est pas un texte, vide, ou avec autre chose que A-Z."""
    if not isinstance(mot_cle, str):
        raise TypeError("Le mot-clé doit être un texte (str).")
    if mot_cle == "":
        raise ValueError("Le mot-clé ne doit pas être vide.")
    for caractere in mot_cle:
        if caractere not in ALPHABET and caractere not in ALPHABET.lower():
            raise ValueError(
                "Le mot-clé ne doit contenir que des lettres sans accent "
                "(pas d'espace, de chiffre ni d'accent)."
            )


def construire_alphabet_protege(mot_cle):
    """Retourne l'alphabet protégé (26 lettres toutes différentes).

    On écrit le mot-clé en majuscules, puis le reste de l'alphabet.
    On ne garde une lettre que la première fois qu'on la voit : cela
    supprime les doublons du mot-clé et ajoute les lettres qui manquent.

    Si l'alphabet obtenu est identique à l'alphabet normal (par exemple avec
    le mot-clé ABCD), rien ne serait protégé : on refuse ce mot-clé.
    """
    _verifier_mot_cle(mot_cle)
    alphabet_protege = ""
    for lettre in mot_cle.upper() + ALPHABET:
        if lettre not in alphabet_protege:
            alphabet_protege += lettre
    if alphabet_protege == ALPHABET:
        raise ValueError(
            "Ce mot-clé ne protège rien : l'alphabet protégé serait "
            "identique à l'alphabet normal."
        )
    return alphabet_protege


def _substituer(texte, alphabet_depart, alphabet_arrivee):
    """Remplace chaque lettre de alphabet_depart par celle d'alphabet_arrivee.

    Les minuscules suivent la même règle que les majuscules.
    Tout le reste (espaces, chiffres, ponctuation, accents) est recopié tel quel.
    """
    table = str.maketrans(
        alphabet_depart + alphabet_depart.lower(),
        alphabet_arrivee + alphabet_arrivee.lower(),
    )
    return texte.translate(table)


def proteger(texte, mot_cle):
    """Protège le texte avec le mot-clé."""
    alphabet_protege = construire_alphabet_protege(mot_cle)
    return _substituer(texte, ALPHABET, alphabet_protege)


def deproteger(texte, mot_cle):
    """Retrouve le texte d'origine : on lit la correspondance à l'envers."""
    alphabet_protege = construire_alphabet_protege(mot_cle)
    return _substituer(texte, alphabet_protege, ALPHABET)