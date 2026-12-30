"""Protection d'un texte par le chiffre de Vigenère (méthode paramétrable).

La méthode est fixe ; le paramètre qui la fait varier est le mot-clé.

Principe : chaque lettre a un numéro (A=0, B=1, ... Z=25). La k-ième lettre
du texte est décalée du numéro de la k-ième lettre du mot-clé, et le mot-clé
revient en boucle quand il est fini. Pour déprotéger, on décale dans l'autre
sens.

Exemple avec le mot-clé CLE (C=2, L=11, E=4) :
    BONJOUR devient DZRLZYT
    AAAA    devient CLEC   (une même lettre ne donne pas toujours la même)
"""

NB_LETTRES = 26


def _verifier_mot_cle(mot_cle):
    """Refuse un mot-clé qui n'est pas un texte, vide, mal écrit ou sans effet."""
    if not isinstance(mot_cle, str):
        raise TypeError("Le mot-clé doit être un texte (str).")
    if mot_cle == "":
        raise ValueError("Le mot-clé ne doit pas être vide.")
    for caractere in mot_cle:
        if not _est_lettre(caractere):
            raise ValueError(
                "Le mot-clé ne doit contenir que des lettres sans accent "
                "(pas d'espace, de chiffre ni d'accent)."
            )
    if mot_cle.upper() == "A" * len(mot_cle):
        raise ValueError(
            "Ce mot-clé ne protège rien : il ne ferait aucun décalage."
        )


def _est_lettre(caractere):
    """Vrai pour les lettres A-Z et a-z seulement (les accents sont exclus)."""
    return "A" <= caractere <= "Z" or "a" <= caractere <= "z"


def _numero(lettre):
    """Numéro d'une lettre dans l'alphabet : A=0, B=1, ... Z=25."""
    return ord(lettre.upper()) - ord("A")


def _decaler(texte, mot_cle, sens):
    """Décale chaque lettre du texte selon le mot-clé.

    sens = +1 pour protéger, -1 pour déprotéger.
    Seules les lettres font avancer le mot-clé : les espaces, chiffres,
    ponctuation et accents sont recopiés tels quels. La casse est conservée.
    """
    if not isinstance(texte, str):
        raise TypeError("Le texte doit être un texte (str).")
    if sens not in (1, -1):
        raise ValueError(
            "Le sens doit valoir 1 (pour protéger) ou -1 (pour déprotéger)."
        )
    _verifier_mot_cle(mot_cle)

    decalages = [_numero(lettre) for lettre in mot_cle]
    resultat = []
    position = 0  # nombre de lettres déjà traitées dans le texte
    for caractere in texte:
        if not _est_lettre(caractere):
            resultat.append(caractere)
            continue
        decalage = decalages[position % len(decalages)]
        base = ord("A") if caractere.isupper() else ord("a")
        nouveau = (ord(caractere) - base + sens * decalage) % NB_LETTRES
        resultat.append(chr(base + nouveau))
        position += 1
    return "".join(resultat)


def proteger(texte, mot_cle):
    """Protège le texte avec le mot-clé."""
    return _decaler(texte, mot_cle, +1)


def deproteger(texte, mot_cle):
    """Retrouve le texte d'origine : on décale dans l'autre sens."""
    return _decaler(texte, mot_cle, -1)
