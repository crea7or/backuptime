#include "stdafx.h"

#include "gitignore.h"
#include "logging.h"

#include <algorithm>

namespace
{
const size_t kMaxFileBytes = 1024 * 1024;
const size_t kMaxTotalBytes = 8 * 1024 * 1024;
const size_t kMaxPattern = 4096;

std::wstring Slashes( std::wstring path )
{
  std::replace( path.begin(), path.end(), L'\\', L'/' );
  return path;
}

std::wstring Fold( std::wstring text )
{
  if ( !text.empty())
  {
    CharLowerBuffW( &text[ 0 ], DWORD( text.size()));
  }
  return text;
}

wchar_t Fold( wchar_t value )
{
  CharLowerBuffW( &value, 1 );
  return value;
}

wchar_t Upper( wchar_t value )
{
  CharUpperBuffW( &value, 1 );
  return value;
}

bool NamedClass( const std::wstring& name, wchar_t value )
{
  const bool digit = value >= L'0' && value <= L'9';
  const bool letter = ( value >= L'a' && value <= L'z' ) || ( value >= L'A' && value <= L'Z' );
  if ( name == L"digit" )
    return digit;
  if ( name == L"alpha" || name == L"lower" || name == L"upper" )  // case is ignored
    return letter;
  if ( name == L"alnum" )
    return letter || digit;
  if ( name == L"xdigit" )
    return digit || ( value >= L'a' && value <= L'f' ) || ( value >= L'A' && value <= L'F' );
  if ( name == L"blank" )
    return value == L' ' || value == L'\t';
  if ( name == L"space" )
    return value == L' ' || ( value >= L'\t' && value <= L'\r' );
  if ( name == L"cntrl" )
    return value < 32 || value == 127;
  if ( name == L"print" )
    return value >= 32 && value < 127;
  if ( name == L"graph" )
    return value > 32 && value < 127;
  if ( name == L"punct" )
    return value > 32 && value < 127 && !letter && !digit;
  return false;
}

bool KnownClassName( const std::wstring& name )
{
  static const wchar_t* const names[] = { L"alnum", L"alpha", L"blank", L"cntrl", L"digit", L"graph",
                                          L"lower", L"print", L"punct", L"space", L"upper", L"xdigit" };
  for ( const wchar_t* known : names )
  {
    if ( name == known )
    {
      return true;
    }
  }
  return false;
}
}  // namespace

GitIgnore::GitIgnore() : loadedBytes( 0 )
{}

GitIgnore::~GitIgnore()
{}

bool GitIgnore::CharacterClass::Matches( wchar_t value ) const
{
  // `value` is folded; ranges are compared in both cases
  const wchar_t upper = Upper( value );
  bool found = singles.find( value ) != std::wstring::npos;
  for ( size_t i = 0; !found && i < ranges.size(); ++i )
  {
    found = ( value >= ranges[ i ].first && value <= ranges[ i ].second ) || ( upper >= ranges[ i ].first && upper <= ranges[ i ].second );
  }
  for ( size_t i = 0; !found && i < names.size(); ++i )
  {
    found = NamedClass( names[ i ], value );
  }
  return found != negate;
}

bool GitIgnore::Compile( const std::wstring& pattern, Rule* rule, std::vector<CharacterClass>* classes )
{
  const size_t size = pattern.size();
  for ( size_t i = 0; i < size; )
  {
    Token token = { Token::kLiteral, 0, 0 };
    const wchar_t current = pattern[ i ];
    if ( current == L'\\' )
    {
      if ( i + 1 >= size )
      {
        return false;  // a trailing backslash never matches in git
      }
      token.character = Fold( pattern[ i + 1 ] );
      i += 2;
    }
    else if ( current == L'*' )
    {
      size_t end = i;
      while ( end < size && pattern[ end ] == L'*' )
      {
        ++end;
      }
      const bool startsName = i == 0 || pattern[ i - 1 ] == L'/';
      if ( end - i >= 2 && startsName && end == size )
      {
        token.kind = Token::kAnyRest;
        i = end;
      }
      else if ( end - i >= 2 && startsName && pattern[ end ] == L'/' )
      {
        token.kind = Token::kAnyFolders;
        i = end + 1;  // the folder separator belongs to the token
      }
      else
      {
        token.kind = Token::kStar;  // "**" inside a name works like '*'
        i = end;
      }
    }
    else if ( current == L'?' )
    {
      token.kind = Token::kAny;
      ++i;
    }
    else if ( current == L'[' )
    {
      CharacterClass characterClass;
      size_t j = i + 1;
      if ( j < size && ( pattern[ j ] == L'!' || pattern[ j ] == L'^' ))
      {
        characterClass.negate = true;
        ++j;
      }
      bool first = true;
      bool closed = false;
      while ( j < size )
      {
        if ( pattern[ j ] == L']' && !first )
        {
          closed = true;
          ++j;
          break;
        }
        first = false;
        if ( pattern.compare( j, 2, L"[:" ) == 0 )
        {
          const size_t end = pattern.find( L":]", j + 2 );
          if ( end == std::wstring::npos )
          {
            return false;
          }
          const std::wstring name = pattern.substr( j + 2, end - j - 2 );
          if ( !KnownClassName( name ))
          {
            return false;
          }
          characterClass.names.push_back( name );
          j = end + 2;
          continue;
        }
        wchar_t begin = pattern[ j++ ];
        if ( begin == L'\\' && j < size )
        {
          begin = pattern[ j++ ];
        }
        if ( j + 1 < size && pattern[ j ] == L'-' && pattern[ j + 1 ] != L']' )
        {
          ++j;
          wchar_t end = pattern[ j++ ];
          if ( end == L'\\' && j < size )
          {
            end = pattern[ j++ ];
          }
          characterClass.ranges.push_back( std::make_pair( begin, end ));
        }
        else
        {
          characterClass.singles += Fold( begin );
        }
      }
      if ( !closed )
      {
        return false;  // git: an unclosed '[' makes the pattern match nothing
      }
      token.kind = Token::kClass;
      token.classIndex = classes->size();
      classes->push_back( characterClass );
      i = j;
    }
    else
    {
      token.character = Fold( current );
      ++i;
    }
    rule->tokens.push_back( token );
  }

  std::wstring run;
  for ( const Token& token : rule->tokens )
  {
    if ( token.kind == Token::kLiteral )
    {
      run += token.character;
    }
    else
    {
      run.clear();
    }
    if ( run.size() > rule->required.size())
    {
      rule->required = run;
    }
  }

  // most rules are plain names or "*.ext"; those skip the general matcher
  rule->isLiteral = true;
  for ( const Token& token : rule->tokens )
  {
    rule->isLiteral = rule->isLiteral && token.kind == Token::kLiteral;
  }
  if ( rule->isLiteral )
  {
    for ( const Token& token : rule->tokens )
    {
      rule->literal += token.character;
    }
  }
  else if ( !rule->tokens.empty() && rule->tokens[ 0 ].kind == Token::kStar )
  {
    rule->isSuffix = true;
    for ( size_t k = 1; k < rule->tokens.size(); ++k )
    {
      const Token& token = rule->tokens[ k ];
      rule->isSuffix = rule->isSuffix && token.kind == Token::kLiteral && token.character != L'/';
      rule->suffix += token.character;
    }
  }
  return true;
}

bool GitIgnore::AddRules( const std::wstring& directory, const std::string& utf8 )
{
  if ( utf8.size() > kMaxFileBytes || loadedBytes + utf8.size() > kMaxTotalBytes || utf8.find( '\0' ) != std::string::npos )
  {
    return false;
  }
  std::wstring text;
  if ( !utf8.empty())
  {
    const int count = MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), int( utf8.size()), NULL, 0 );
    if ( count == 0 )
    {
      return false;
    }
    text.resize( count );
    MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, utf8.data(), int( utf8.size()), &text[ 0 ], count );
  }
  if ( !text.empty() && text[ 0 ] == 0xFEFF )
  {
    text.erase( 0, 1 );
  }

  std::wstring base = Fold( Slashes( directory ));
  while ( !base.empty() && base.back() == L'/' )
  {
    base.pop_back();
  }

  std::vector<Rule> added;
  size_t start = 0;
  while ( start < text.size())
  {
    const size_t end = text.find( L'\n', start );
    std::wstring line = text.substr( start, end == std::wstring::npos ? std::wstring::npos : end - start );
    start = end == std::wstring::npos ? text.size() : end + 1;
    if ( !line.empty() && line.back() == L'\r' )
    {
      line.pop_back();
    }
    // trailing spaces are dropped unless escaped with a backslash
    while ( !line.empty() && line.back() == L' ' )
    {
      size_t escapes = 0;
      for ( size_t i = line.size() - 1; i > 0 && line[ i - 1 ] == L'\\'; --i )
      {
        ++escapes;
      }
      if ( escapes % 2 )
      {
        break;
      }
      line.pop_back();
    }
    if ( line.empty() || line[ 0 ] == L'#' )
    {
      continue;
    }
    if ( line.size() > kMaxPattern )
    {
      return false;
    }
    Rule rule;
    rule.directory = base;
    rule.negate = line[ 0 ] == L'!';
    if ( rule.negate )
    {
      line.erase( 0, 1 );
    }
    if ( !line.empty() && line.back() == L'/' )
    {
      rule.directoryOnly = true;
      line.pop_back();
    }
    // a slash at the start or in the middle ties the pattern to this folder
    rule.anchored = line.find( L'/' ) != std::wstring::npos;
    if ( !line.empty() && line[ 0 ] == L'/' )
    {
      line.erase( 0, 1 );
    }
    if ( line.empty())
    {
      continue;
    }
    if ( Compile( line, &rule, &classes ))
    {
      added.push_back( rule );
    }
    // a malformed pattern matches nothing in git; it is left out the same way
  }

  loadedBytes += utf8.size();
  rules.insert( rules.end(), added.begin(), added.end());
  // deeper .gitignore files win over their parents; within one file the later rule wins
  std::stable_sort( rules.begin(), rules.end(), []( const Rule& a, const Rule& b )
  {
    return a.directory.size() < b.directory.size();
  } );
  return true;
}

bool GitIgnore::LoadDirectory( const std::wstring& root, const std::wstring& directory, std::wstring* error )
{
  std::wstring path = root;
  if ( !path.empty() && path.back() != L'\\' && path.back() != L'/' )
  {
    path += L'\\';
  }
  if ( !directory.empty())
  {
    path += directory + L'\\';
  }
  path += L".gitignore";

  const DWORD attributes = GetFileAttributes( path.c_str());
  if ( attributes == INVALID_FILE_ATTRIBUTES || ( attributes & FILE_ATTRIBUTE_DIRECTORY ))
  {
    const DWORD code = GetLastError();
    if ( attributes != INVALID_FILE_ATTRIBUTES || code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND )
    {
      return true;  // no rules here
    }
  }
  // others may keep editing the file (git checkout) while the backup runs
  HANDLE file = CreateFile( path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                            FILE_FLAG_SEQUENTIAL_SCAN, NULL );
  if ( file == INVALID_HANDLE_VALUE )
  {
    if ( error != NULL )
    {
      *error = path + L" cannot be opened: " + Logging::LastWindowsError().GetString();
    }
    return false;
  }
  LARGE_INTEGER size = {};
  std::string contents;
  bool result = GetFileSizeEx( file, &size ) != FALSE && size.QuadPart <= LONGLONG( kMaxFileBytes );
  if ( result )
  {
    contents.resize( size_t( size.QuadPart ));
    DWORD read = 0;
    result = contents.empty() || ( ReadFile( file, &contents[ 0 ], DWORD( contents.size()), &read, NULL ) && read == contents.size());
  }
  CloseHandle( file );
  if ( !result )
  {
    if ( error != NULL )
    {
      *error = path + L" cannot be read or is larger than 1 MB";
    }
    return false;
  }
  if ( !AddRules( directory, contents ))
  {
    if ( error != NULL )
    {
      *error = path + L" is not UTF-8 text, contains a NUL character or the rules exceed 8 MB";
    }
    return false;
  }
  return true;
}

bool GitIgnore::Matches( const Rule& rule, const wchar_t* name, size_t size ) const
{
  if ( rule.isLiteral )
  {
    return size == rule.literal.size() && wmemcmp( name, rule.literal.data(), size ) == 0;
  }
  if ( rule.isSuffix )
  {
    // '*' does not cross a folder separator
    const size_t prefix = size - rule.suffix.size();
    return size >= rule.suffix.size() && wmemcmp( name + prefix, rule.suffix.data(), rule.suffix.size()) == 0 &&
           std::find( name, name + prefix, L'/' ) == name + prefix;
  }
  if ( !rule.required.empty() &&
       std::search( name, name + size, rule.required.begin(), rule.required.end()) == name + size )
  {
    return false;
  }

  // Matches the tokens from the last one back: matched[j] tells whether the tokens
  // from the current one on match name[j..]. Linear in tokens times name length,
  // no backtracking, and the buffers are reused between calls.
  thread_local std::vector<char> next, current, folders;
  next.assign( size + 1, 0 );
  next[ size ] = 1;
  current.resize( size + 1 );
  folders.resize( size + 1 );
  for ( size_t t = rule.tokens.size(); t-- > 0; )
  {
    const Token& token = rule.tokens[ t ];
    switch ( token.kind )
    {
      case Token::kAnyRest:
        std::fill( current.begin(), current.end(), next[ size ] );
        break;
      case Token::kStar:
        current[ size ] = next[ size ];
        for ( size_t j = size; j-- > 0; )
        {
          current[ j ] = next[ j ] || ( name[ j ] != L'/' && current[ j + 1 ] );
        }
        break;
      case Token::kAnyFolders:
        // zero folders, or one folder name up to its '/' and then the same again
        folders[ size ] = 0;
        current[ size ] = next[ size ];
        for ( size_t j = size; j-- > 0; )
        {
          folders[ j ] = name[ j ] == L'/' ? current[ j + 1 ] : folders[ j + 1 ];
          current[ j ] = next[ j ] || folders[ j ];
        }
        break;
      default:
        current[ size ] = 0;
        for ( size_t j = 0; j < size; ++j )
        {
          bool accepts;
          if ( token.kind == Token::kLiteral )
          {
            accepts = name[ j ] == token.character;
          }
          else if ( token.kind == Token::kAny )
          {
            accepts = name[ j ] != L'/';
          }
          else
          {
            accepts = name[ j ] != L'/' && classes[ token.classIndex ].Matches( name[ j ] );
          }
          current[ j ] = accepts && next[ j + 1 ];
        }
        break;
    }
    next.swap( current );
  }
  return next[ 0 ] != 0;
}

bool GitIgnore::IsIgnoredEntry( const std::wstring& relativePath, bool directory ) const
{
  const std::wstring path = Fold( Slashes( relativePath ));
  // the last matching rule decides
  for ( size_t index = rules.size(); index-- > 0; )
  {
    const Rule& rule = rules[ index ];
    if ( rule.directoryOnly && !directory )
    {
      continue;
    }
    size_t offset = 0;
    if ( !rule.directory.empty())
    {
      if ( path.size() <= rule.directory.size() || path[ rule.directory.size() ] != L'/' ||
           path.compare( 0, rule.directory.size(), rule.directory ) != 0 )
      {
        continue;
      }
      offset = rule.directory.size() + 1;
    }
    if ( !rule.anchored )
    {
      const size_t slash = path.rfind( L'/' );
      if ( slash != std::wstring::npos && slash + 1 > offset )
      {
        offset = slash + 1;
      }
    }
    if ( Matches( rule, path.data() + offset, path.size() - offset ))
    {
      return !rule.negate;
    }
  }
  return false;
}

bool GitIgnore::IsIgnored( const std::wstring& relativePath, bool directory ) const
{
  if ( rules.empty())
  {
    return false;
  }
  const std::wstring path = Slashes( relativePath );
  // an ignored folder hides everything below it; a '!' rule cannot bring it back
  for ( size_t slash = path.find( L'/' ); slash != std::wstring::npos; slash = path.find( L'/', slash + 1 ))
  {
    if ( IsIgnoredEntry( path.substr( 0, slash ), true ))
    {
      return true;
    }
  }
  return IsIgnoredEntry( path, directory );
}

bool GitIgnore::RelativePath( const std::wstring& root, const std::wstring& path, std::wstring* relative )
{
  // Both sides without trailing separators: a drive root arrives as "E:\" from one
  // caller and "E:" or "E:\\" from another, and must still equal itself.
  std::wstring prefix = Fold( Slashes( root ));
  std::wstring folded = Fold( Slashes( path ));
  while ( prefix.size() > 1 && prefix.back() == L'/' )
  {
    prefix.pop_back();
  }
  while ( folded.size() > 1 && folded.back() == L'/' )
  {
    folded.pop_back();
  }
  if ( prefix.empty())
  {
    return false;
  }
  if ( folded == prefix )
  {
    relative->clear();
    return true;
  }
  if ( prefix.back() != L'/' )
  {
    prefix += L'/';
  }
  if ( folded.size() <= prefix.size() || folded.compare( 0, prefix.size(), prefix ) != 0 )
  {
    return false;
  }
  *relative = path.substr( prefix.size());
  return true;
}
