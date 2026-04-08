import XCTest
import SwiftTreeSitter
import TreeSitterAiry

final class TreeSitterAiryTests: XCTestCase {
    func testCanLoadGrammar() throws {
        let parser = Parser()
        let language = Language(language: tree_sitter_airy())
        XCTAssertNoThrow(try parser.setLanguage(language),
                         "Error loading Airy grammar")
    }
}
