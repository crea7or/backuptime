#pragma once

#include <string>
#include <vector>

// The .gitignore rules of one source folder tree, used to leave ignored files out of
// copy, sync and archive actions. Follows git's pattern syntax: '#' comments, '!'
// negation, trailing '/' for folders only, '/' anchoring, '*', '?', '[...]' classes
// (with [:alpha:] style names) and '**'. Matching ignores case, as Windows does.
// Paths are relative to the tree's root and may use '\' or '/'.
class GitIgnore
{
public:
  GitIgnore();
  ~GitIgnore();

  // Adds the rules of the .gitignore file found in `directory` ("" for the root).
  // FALSE for text that is not UTF-8 or too large; no rules are added then.
  bool AddRules( const std::wstring& directory, const std::string& utf8 );

  // Reads <root>\<directory>\.gitignore when it exists. FALSE, with a reason in
  // `error`, when it exists but cannot be read or parsed.
  bool LoadDirectory( const std::wstring& root, const std::wstring& directory, std::wstring* error );

  // Whether an entry is ignored, assuming none of its parent folders is. This is the
  // check for tree walks that do not enter ignored folders.
  bool IsIgnoredEntry( const std::wstring& relativePath, bool directory ) const;

  // Whether an entry is ignored, itself or through one of its parent folders.
  bool IsIgnored( const std::wstring& relativePath, bool directory ) const;

  bool IsEmpty() const
  {
    return rules.empty();
  }

  size_t GetRuleCount() const
  {
    return rules.size();
  }

  // `path` relative to `root`; FALSE when it is not inside it. Ignores case.
  static bool RelativePath( const std::wstring& root, const std::wstring& path, std::wstring* relative );

private:

  struct Token
  {
    enum Kind
    {
      kLiteral,     // one character
      kAny,         // '?'
      kClass,       // '[...]'
      kStar,        // '*' within one name
      kAnyFolders,  // "**/": zero or more whole folders
      kAnyRest      // trailing "**": everything below
    };
    Kind kind;
    wchar_t character;  // kLiteral, already folded
    size_t classIndex;  // kClass
  };

  struct CharacterClass
  {
    bool negate = false;
    std::wstring singles;                          // folded
    std::vector<std::pair<wchar_t, wchar_t>> ranges;
    std::vector<std::wstring> names;               // alpha, digit, ...
    bool Matches( wchar_t value ) const;
  };

  struct Rule
  {
    std::wstring directory;  // folded, '/' separated, "" for the root
    std::vector<Token> tokens;
    std::wstring literal;    // set when the pattern has no wildcards
    std::wstring suffix;     // set for "*literal" patterns
    std::wstring required;   // longest run of plain characters; a name without it cannot match
    bool isLiteral = false;
    bool isSuffix = false;
    bool negate = false;
    bool directoryOnly = false;
    bool anchored = false;
  };

  static bool Compile( const std::wstring& pattern, Rule* rule, std::vector<CharacterClass>* classes );
  bool Matches( const Rule& rule, const wchar_t* name, size_t size ) const;

  std::vector<Rule> rules;
  std::vector<CharacterClass> classes;
  size_t loadedBytes;
};
