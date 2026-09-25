"(" @punctuation.bracket
"{" @punctuation.bracket
((close) @punctuation.bracket
  (#any-of? @punctuation.bracket ")" "}"))
"[" @punctuation.bracket
"]" @punctuation.bracket
(raw_content) @string
