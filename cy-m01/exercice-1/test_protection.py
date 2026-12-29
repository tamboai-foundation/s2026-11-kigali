import unittest

from protection import deproteger, proteger


class ProtectionTests(unittest.TestCase):
    # Vérifie l'exemple de référence de l'algorithme.
    def test_exemple_bonjour_avec_yaounde(self):
        self.assertEqual(proteger("BONJOUR", "YAOUNDE"), "AKJFKSP")
        self.assertEqual(deproteger("AKJFKSP", "YAOUNDE"), "BONJOUR")

    # Vérifie la conservation de la casse et l'insensibilité à la casse du mot-clé.
    def test_casse_du_texte_et_du_mot_cle(self):
        self.assertEqual(proteger("Bonjour", "YAOUNDE"), "Akjfksp")
        self.assertEqual(proteger("Bonjour", "yaounde"), "Akjfksp")

    # Vérifie que les espaces, chiffres, signes et accents restent inchangés.
    def test_espaces_chiffres_ponctuation_et_accents_sont_recopies(self):
        texte = "Été 2026, Zèbre!"
        texte_protege = proteger(texte, "YAOUNDE")

        self.assertEqual(deproteger(texte_protege, "YAOUNDE"), texte)
        self.assertIn("É", texte_protege)
        self.assertIn(" 2026, ", texte_protege)
        self.assertIn("è", texte_protege)
        self.assertTrue(texte_protege.endswith("!"))

    # Un mot-clé vide est interdit.
    def test_mot_cle_vide_invalide(self):
        with self.assertRaises(ValueError):
            proteger("BONJOUR", "")

    # Un mot-clé contenant un espace est interdit.
    def test_mot_cle_avec_espace_invalide(self):
        with self.assertRaises(ValueError):
            proteger("BONJOUR", "A B")

    # Les lettres accentuées ne sont pas acceptées dans le mot-clé.
    def test_mot_cle_avec_accent_invalide(self):
        with self.assertRaises(ValueError):
            proteger("BONJOUR", "É")

    # Les chiffres ne sont pas acceptés dans le mot-clé.
    def test_mot_cle_avec_chiffre_invalide(self):
        with self.assertRaises(ValueError):
            proteger("BONJOUR", "A1")

    # Les valeurs qui ne sont pas des chaînes doivent provoquer TypeError.
    def test_mot_cle_non_texte(self):
        with self.assertRaises(TypeError):
            proteger("BONJOUR", 5)
        with self.assertRaises(TypeError):
            proteger("BONJOUR", None)

    # Un mot-clé qui ne modifie pas l'alphabet est refusé.
    def test_mot_cle_sans_effet_invalide(self):
        with self.assertRaises(ValueError):
            proteger("BONJOUR", "ABCD")

    # Vérifie le retour au texte original avec plusieurs clés différentes.
    def test_aller_retour_avec_plusieurs_mots_cles(self):
        texte = "Étudier à Kigali, puis dire BONJOUR !"

        for mot_cle in ("YAOUNDE", "KIGALI", "SECRET", "Cameroun"):
            with self.subTest(mot_cle=mot_cle):
                self.assertEqual(
                    deproteger(proteger(texte, mot_cle), mot_cle),
                    texte,
                )


if __name__ == "__main__":
    unittest.main()
