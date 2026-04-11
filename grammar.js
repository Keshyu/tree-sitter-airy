/**
 * @file Airy grammar for tree-sitter
 * @author Keshyu
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: "airy",

  word: $ => $.word,
  externals: $ => [
    '(',
    ')',
    '[',
    $.raw_content,
    ']',
    $.error_sentinel,
  ],
  supertypes: $ => [$.expression],

  rules: {
    source_file: $ => repeat($.expression),
    expression: $ => choice(
      $.phrase,
      $.word,
      $.raw,
    ),
    phrase: $ => seq(
      '(',
      repeat($.expression),
      ')',
    ),
    word: $ => /[^\s()\[\]]+/,
    raw: $ => seq('[', $.raw_content, ']'),
  },
});
