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
    '(', '{', $.close,
    '[', $.raw_content, ']',
    $.error_sentinel,
  ],
  supertypes: $ => [$.expression],

  rules: {
    source_file: $ => repeat($.expression),
    expression: $ => choice($.call_phrase, $.data_phrase, $.word, $.raw),
    call_phrase: $ => seq('(', repeat($.expression), $.close),
    data_phrase: $ => seq('{', repeat($.expression), $.close),
    word: $ => /[^\s(){}\[\]]+/,
    raw: $ => seq('[', $.raw_content, ']'),
  },
});
