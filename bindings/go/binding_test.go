package tree_sitter_airy_test

import (
	"testing"

	tree_sitter "github.com/tree-sitter/go-tree-sitter"
	tree_sitter_airy "github.com/keshyu/tree-sitter-airy/bindings/go"
)

func TestCanLoadGrammar(t *testing.T) {
	language := tree_sitter.NewLanguage(tree_sitter_airy.Language())
	if language == nil {
		t.Errorf("Error loading Airy grammar")
	}
}
