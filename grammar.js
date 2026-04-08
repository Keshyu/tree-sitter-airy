/**
 * @file Airy grammar for tree-sitter
 * @author Keshyu
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: "airy",

  rules: {
    source_file: $ => "hello",
  }
});
