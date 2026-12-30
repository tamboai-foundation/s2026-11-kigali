"""Tests de vigenere.py (lancer avec : python3 -m unittest -v)."""

import unittest

from vigenere import _decaler, deproteger, proteger


class TestResultatsConnus(unittest.TestCase):
    def test_exemple_de_la_conception(self):
        self.assertEqual(proteger("BONJOUR", "CLE"), "DZRLZYT")

    def test_une_meme_lettre_ne_donne_pas_toujours_la_meme(self):
        self.assertEqual(proteger("AAAA", "CLE"), "CLEC")

    def test_exemple_classique(self):
        self.assertEqual(proteger("ATTACKATDAWN", "LEMON"), "LXFOPVEFRNHR")

    def test_deproteger_exemple(self):
        self.assertEqual(deproteger("DZRLZYT", "CLE"), "BONJOUR")

    def test_mot_cle_en_minuscules_donne_le_meme_resultat(self):
        self.assertEqual(proteger("BONJOUR", "cle"), proteger("BONJOUR", "CLE"))

    def test_deux_mots_cles_differents_donnent_des_resultats_differents(self):
        self.assertNotEqual(proteger("BONJOUR", "CLE"), proteger("BONJOUR", "CLA"))


class TestAllerRetour(unittest.TestCase):
    TEXTES = [
        "BONJOUR",
        "Bonjour le monde !",
        "Été 2026 : à l'école, ça va ? Zèbre",
        "",
        "   ",
        "123 456",
        "abcxyzABCXYZ",
    ]
    MOTS_CLES = ["CLE", "kigali", "Z", "YAOUNDE", "B", "ZZZZZZZZ"]

    def test_deproteger_de_proteger_redonne_le_texte(self):
        for texte in self.TEXTES:
            for mot_cle in self.MOTS_CLES:
                with self.subTest(texte=texte, mot_cle=mot_cle):
                    self.assertEqual(deproteger(proteger(texte, mot_cle), mot_cle), texte)


class TestCaracteresNonAlphabetiques(unittest.TestCase):
    def test_la_casse_est_conservee(self):
        self.assertEqual(proteger("Bonjour", "CLE"), "Dzrlzyt")

    def test_espaces_chiffres_ponctuation_sont_recopies(self):
        self.assertEqual(proteger("1 2, 3 !", "CLE"), "1 2, 3 !")

    def test_les_accents_sont_recopies(self):
        self.assertEqual(proteger("é à ç", "CLE"), "é à ç")

    def test_seules_les_lettres_font_avancer_le_mot_cle(self):
        self.assertEqual(proteger("A A A A", "CLE"), "C L E C")
        self.assertEqual(proteger("A, 1 A é A", "CLE"), "C, 1 L é E")


class TestMotCleRefuse(unittest.TestCase):
    def test_mot_cle_vide(self):
        for fonction in (proteger, deproteger):
            with self.assertRaises(ValueError) as erreur:
                fonction("x", "")
            self.assertIn("vide", str(erreur.exception))

    def test_mot_cle_qui_n_est_pas_un_texte(self):
        for mauvais in (None, 42, 3.5, ["A"], b"CLE"):
            for fonction in (proteger, deproteger):
                with self.subTest(mot_cle=mauvais):
                    with self.assertRaises(TypeError) as erreur:
                        fonction("x", mauvais)
                    self.assertNotIn("vide", str(erreur.exception))

    def test_mot_cle_avec_espace_chiffre_ou_accent(self):
        for mauvais in ("CL E", " ", "CLE1", "ÉCOLE", "mot-clé", "C'L"):
            for fonction in (proteger, deproteger):
                with self.subTest(mot_cle=mauvais):
                    with self.assertRaises(ValueError):
                        fonction("x", mauvais)

    def test_mot_cle_qui_ne_protege_rien(self):
        for inutile in ("A", "AAA", "aaaa"):
            for fonction in (proteger, deproteger):
                with self.subTest(mot_cle=inutile):
                    with self.assertRaises(ValueError) as erreur:
                        fonction("x", inutile)
                    self.assertIn("ne protège rien", str(erreur.exception))

    def test_un_mot_cle_avec_un_seul_a_parmi_d_autres_lettres_est_accepte(self):
        self.assertEqual(proteger("AB", "AB"), "AC")


class TestTexteRefuse(unittest.TestCase):
    def test_texte_qui_n_est_pas_un_texte(self):
        for mauvais in (None, 42, ["A"]):
            with self.subTest(texte=mauvais):
                with self.assertRaises(TypeError):
                    proteger(mauvais, "CLE")


class TestSensRefuse(unittest.TestCase):
    def test_sens_autre_que_1_ou_moins_1(self):
        for mauvais in (0, 2, -2):
            with self.subTest(sens=mauvais):
                with self.assertRaises(ValueError):
                    _decaler("ABC", "CLE", mauvais)


if __name__ == "__main__":
    unittest.main()
