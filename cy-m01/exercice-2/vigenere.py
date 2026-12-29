NB_LETTRES = 26

def _est_lettre(caractere):
    return "A" <= caractere <= "Z" or "a" <= caractere <= "z"

def _numero(lettre):
    return ord(lettre.upper()) - ord("A")

def _verifier_mot_cle(mot_cle):
    if not isinstance(mot_cle, str): raise TypeError("str")
    if mot_cle == "": raise ValueError("empty")
    if any(not _est_lettre(c) for c in mot_cle): raise ValueError("alpha")
    if mot_cle.upper() == "A" * len(mot_cle): raise ValueError("trivial")

def _decaler(texte, mot_cle, sens):
    if not isinstance(texte, str): raise TypeError("str")
    if sens not in (1, -1): raise ValueError("sens")
    _verifier_mot_cle(mot_cle)
    dec = [_numero(c) for c in mot_cle]
    out, pos = [], 0
    for c in texte:
        if not _est_lettre(c): out.append(c); continue
        base = ord("A") if c.isupper() else ord("a")
        out.append(chr(base + (ord(c) - base + sens * dec[pos % len(dec)]) % NB_LETTRES))
        pos += 1
    return "".join(out)

def proteger(texte, mot_cle): return _decaler(texte, mot_cle, 1)
def deproteger(texte, mot_cle): return _decaler(texte, mot_cle, -1)
