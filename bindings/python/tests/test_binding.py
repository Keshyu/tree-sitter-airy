from unittest import TestCase

import tree_sitter
import tree_sitter_airy


class TestLanguage(TestCase):
    def test_can_load_grammar(self):
        try:
            tree_sitter.Language(tree_sitter_airy.language())
        except Exception:
            self.fail("Error loading Airy grammar")
