import unittest
from vigenere import _decaler, deproteger, proteger

class TestVigenere(unittest.TestCase):
    def test_exemples_conception(self):
        self.assertEqual(proteger("BONJOUR", "CLE"), "DZRLZYT")
        self.assertEqual(proteger("AAAA", "CLE"), "CLEC")
    def test_aller_retour(self):
        msg = "Bonjour, ça va ? 2026 !"
        self.assertEqual(deproteger(proteger(msg, "CLE"), "CLE"), msg)
    def test_accents(self):
        self.assertEqual(proteger("AéA", "BC"), "BéC")
    def test_erreurs(self):
        for a, b in [(123, "CLE"), ("ABC", 123)]:
            with self.assertRaises(TypeError): proteger(a, b)
        for a, b in [("ABC", ""), ("ABC", "CLÉ"), ("ABC", "AAA")]:
            with self.assertRaises(ValueError): proteger(a, b)
        with self.assertRaises(ValueError): _decaler("ABC", "CLE", 0)

if __name__ == "__main__":
    unittest.main()
