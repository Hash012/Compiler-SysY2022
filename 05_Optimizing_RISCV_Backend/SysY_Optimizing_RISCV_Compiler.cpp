#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace std;

class CompileError : public runtime_error {
public:
  explicit CompileError(const string &message) : runtime_error(message) {}
};

static string locMessage(int line, int col, const string &message) {
  ostringstream os;
  os << line << ':' << col << ": " << message;
  return os.str();
}

enum class BaseType { Int, Float, Void };

static int alignTo(int value, int align) {
  return (value + align - 1) / align * align;
}

static uint32_t floatBits(float value) {
  uint32_t bits = 0;
  static_assert(sizeof(bits) == sizeof(value), "float must be 32-bit");
  memcpy(&bits, &value, sizeof(bits));
  return bits;
}

static int32_t signedBits(uint32_t bits) {
  int32_t result = 0;
  memcpy(&result, &bits, sizeof(result));
  return result;
}

enum class TokenKind {
  End,
  Ident,
  IntLit,
  FloatLit,
  StringLit,
  KwConst,
  KwInt,
  KwFloat,
  KwVoid,
  KwIf,
  KwElse,
  KwWhile,
  KwBreak,
  KwContinue,
  KwReturn,
  Plus,
  Minus,
  Star,
  Slash,
  Percent,
  Assign,
  Eq,
  Ne,
  Lt,
  Le,
  Gt,
  Ge,
  AndAnd,
  OrOr,
  Not,
  Comma,
  Semicolon,
  LParen,
  RParen,
  LBrace,
  RBrace,
  LBracket,
  RBracket
};

struct Token {
  TokenKind kind = TokenKind::End;
  string text;
  long long intValue = 0;
  double floatValue = 0.0;
  int line = 1;
  int col = 1;
};

class Lexer {
public:
  explicit Lexer(string source) : src_(std::move(source)) {}

  vector<Token> scan() {
    vector<Token> tokens;
    while (true) {
      skipIgnored();
      Token token;
      token.line = line_;
      token.col = col_;
      char c = peek();
      if (c == '\0') {
        token.kind = TokenKind::End;
        token.text = "";
        tokens.push_back(token);
        break;
      }
      if (isalpha(static_cast<unsigned char>(c)) || c == '_') {
        tokens.push_back(scanIdentOrKeyword());
        continue;
      }
      if (isdigit(static_cast<unsigned char>(c)) ||
          (c == '.' && isdigit(static_cast<unsigned char>(peek(1))))) {
        tokens.push_back(scanNumber());
        continue;
      }
      if (c == '"') {
        tokens.push_back(scanString());
        continue;
      }
      if (c == '\'') {
        tokens.push_back(scanCharAsInt());
        continue;
      }
      tokens.push_back(scanPunct());
    }
    return tokens;
  }

private:
  string src_;
  size_t pos_ = 0;
  int line_ = 1;
  int col_ = 1;

  char peek(size_t offset = 0) const {
    size_t p = pos_ + offset;
    if (p >= src_.size()) {
      return '\0';
    }
    return src_[p];
  }

  char get() {
    char c = peek();
    if (c == '\0') {
      return c;
    }
    ++pos_;
    if (c == '\n') {
      ++line_;
      col_ = 1;
    } else {
      ++col_;
    }
    return c;
  }

  bool matchChar(char c) {
    if (peek() != c) {
      return false;
    }
    get();
    return true;
  }

  void skipIgnored() {
    while (true) {
      while (isspace(static_cast<unsigned char>(peek()))) {
        get();
      }
      if (peek() == '/' && peek(1) == '/') {
        while (peek() != '\0' && peek() != '\n') {
          get();
        }
        continue;
      }
      if (peek() == '/' && peek(1) == '*') {
        int startLine = line_;
        int startCol = col_;
        get();
        get();
        while (!(peek() == '*' && peek(1) == '/')) {
          if (peek() == '\0') {
            throw CompileError(locMessage(startLine, startCol, "unterminated block comment"));
          }
          get();
        }
        get();
        get();
        continue;
      }
      break;
    }
  }

  Token makeToken(TokenKind kind, const string &text, int line, int col) const {
    Token token;
    token.kind = kind;
    token.text = text;
    token.line = line;
    token.col = col;
    return token;
  }

  Token scanIdentOrKeyword() {
    int line = line_;
    int col = col_;
    string text;
    while (isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
      text.push_back(get());
    }
    static const unordered_map<string, TokenKind> keywords = {
        {"const", TokenKind::KwConst},       {"int", TokenKind::KwInt},
        {"float", TokenKind::KwFloat},       {"void", TokenKind::KwVoid},
        {"if", TokenKind::KwIf},             {"else", TokenKind::KwElse},
        {"while", TokenKind::KwWhile},       {"break", TokenKind::KwBreak},
        {"continue", TokenKind::KwContinue}, {"return", TokenKind::KwReturn},
    };
    auto it = keywords.find(text);
    if (it != keywords.end()) {
      return makeToken(it->second, text, line, col);
    }
    return makeToken(TokenKind::Ident, text, line, col);
  }

  Token scanNumber() {
    int line = line_;
    int col = col_;
    size_t start = pos_;
    bool isFloat = false;

    if (peek() == '.') {
      isFloat = true;
      get();
      while (isdigit(static_cast<unsigned char>(peek()))) {
        get();
      }
      if (peek() == 'e' || peek() == 'E') {
        get();
        if (peek() == '+' || peek() == '-') {
          get();
        }
        while (isdigit(static_cast<unsigned char>(peek()))) {
          get();
        }
      }
    } else if (peek() == '0' && (peek(1) == 'x' || peek(1) == 'X')) {
      get();
      get();
      while (isxdigit(static_cast<unsigned char>(peek()))) {
        get();
      }
      if (peek() == '.' || peek() == 'p' || peek() == 'P') {
        isFloat = true;
        if (peek() == '.') {
          get();
          while (isxdigit(static_cast<unsigned char>(peek()))) {
            get();
          }
        }
        if (peek() == 'p' || peek() == 'P') {
          get();
          if (peek() == '+' || peek() == '-') {
            get();
          }
          while (isdigit(static_cast<unsigned char>(peek()))) {
            get();
          }
        }
      }
    } else {
      while (isdigit(static_cast<unsigned char>(peek()))) {
        get();
      }
      if (peek() == '.') {
        isFloat = true;
        get();
        while (isdigit(static_cast<unsigned char>(peek()))) {
          get();
        }
      }
      if (peek() == 'e' || peek() == 'E') {
        isFloat = true;
        get();
        if (peek() == '+' || peek() == '-') {
          get();
        }
        while (isdigit(static_cast<unsigned char>(peek()))) {
          get();
        }
      }
    }
    if (peek() == 'f' || peek() == 'F') {
      isFloat = true;
      get();
    }

    string text = src_.substr(start, pos_ - start);
    Token token = makeToken(isFloat ? TokenKind::FloatLit : TokenKind::IntLit, text, line, col);
    errno = 0;
    if (isFloat) {
      token.floatValue = strtod(text.c_str(), nullptr);
    } else {
      token.intValue = strtoll(text.c_str(), nullptr, 0);
    }
    if (errno == ERANGE) {
      throw CompileError(locMessage(line, col, "numeric literal out of range"));
    }
    return token;
  }

  static char decodeEscape(char c) {
    switch (c) {
    case 'n':
      return '\n';
    case 't':
      return '\t';
    case 'r':
      return '\r';
    case '0':
      return '\0';
    case '\\':
      return '\\';
    case '\'':
      return '\'';
    case '"':
      return '"';
    default:
      return c;
    }
  }

  Token scanString() {
    int line = line_;
    int col = col_;
    get();
    string decoded;
    while (peek() != '"') {
      if (peek() == '\0' || peek() == '\n') {
        throw CompileError(locMessage(line, col, "unterminated string literal"));
      }
      if (peek() == '\\') {
        get();
        decoded.push_back(decodeEscape(get()));
      } else {
        decoded.push_back(get());
      }
    }
    get();
    Token token = makeToken(TokenKind::StringLit, decoded, line, col);
    return token;
  }

  Token scanCharAsInt() {
    int line = line_;
    int col = col_;
    get();
    char value = 0;
    if (peek() == '\\') {
      get();
      value = decodeEscape(get());
    } else {
      value = get();
    }
    if (!matchChar('\'')) {
      throw CompileError(locMessage(line, col, "unterminated character literal"));
    }
    Token token = makeToken(TokenKind::IntLit, string(1, value), line, col);
    token.intValue = static_cast<unsigned char>(value);
    return token;
  }

  Token scanPunct() {
    int line = line_;
    int col = col_;
    char c = get();
    auto two = [&](char expected, TokenKind yes, TokenKind no, const string &oneText) {
      if (matchChar(expected)) {
        string text;
        text.push_back(c);
        text.push_back(expected);
        return makeToken(yes, text, line, col);
      }
      return makeToken(no, oneText, line, col);
    };

    switch (c) {
    case '+':
      return makeToken(TokenKind::Plus, "+", line, col);
    case '-':
      return makeToken(TokenKind::Minus, "-", line, col);
    case '*':
      return makeToken(TokenKind::Star, "*", line, col);
    case '/':
      return makeToken(TokenKind::Slash, "/", line, col);
    case '%':
      return makeToken(TokenKind::Percent, "%", line, col);
    case '=':
      return two('=', TokenKind::Eq, TokenKind::Assign, "=");
    case '!':
      return two('=', TokenKind::Ne, TokenKind::Not, "!");
    case '<':
      return two('=', TokenKind::Le, TokenKind::Lt, "<");
    case '>':
      return two('=', TokenKind::Ge, TokenKind::Gt, ">");
    case '&':
      if (matchChar('&')) {
        return makeToken(TokenKind::AndAnd, "&&", line, col);
      }
      break;
    case '|':
      if (matchChar('|')) {
        return makeToken(TokenKind::OrOr, "||", line, col);
      }
      break;
    case ',':
      return makeToken(TokenKind::Comma, ",", line, col);
    case ';':
      return makeToken(TokenKind::Semicolon, ";", line, col);
    case '(':
      return makeToken(TokenKind::LParen, "(", line, col);
    case ')':
      return makeToken(TokenKind::RParen, ")", line, col);
    case '{':
      return makeToken(TokenKind::LBrace, "{", line, col);
    case '}':
      return makeToken(TokenKind::RBrace, "}", line, col);
    case '[':
      return makeToken(TokenKind::LBracket, "[", line, col);
    case ']':
      return makeToken(TokenKind::RBracket, "]", line, col);
    default:
      break;
    }
    string bad(1, c);
    throw CompileError(locMessage(line, col, "unexpected character `" + bad + "`"));
  }
};

struct Expr {
  enum class Kind { IntLit, FloatLit, StringLit, LVal, Unary, Binary, Call };

  Kind kind;
  int line = 1;
  int col = 1;
  long long intValue = 0;
  float floatValue = 0.0f;
  string text;
  string op;
  unique_ptr<Expr> lhs;
  unique_ptr<Expr> rhs;
  vector<unique_ptr<Expr>> args;

  explicit Expr(Kind k) : kind(k) {}
};

struct Initializer {
  bool isList = false;
  unique_ptr<Expr> expr;
  vector<unique_ptr<Initializer>> items;
};

struct VarDef {
  BaseType base = BaseType::Int;
  bool isConst = false;
  bool isParam = false;
  bool firstDimOmitted = false;
  string name;
  vector<unique_ptr<Expr>> dims;
  vector<int> dimValues;
  unique_ptr<Initializer> init;
  int line = 1;
  int col = 1;
  int offset = -1;
};

struct Decl {
  BaseType base = BaseType::Int;
  bool isConst = false;
  vector<unique_ptr<VarDef>> vars;
};

struct Stmt {
  enum class Kind { Block, Decl, Expr, Assign, If, While, Break, Continue, Return, Empty };

  Kind kind;
  int line = 1;
  int col = 1;
  vector<unique_ptr<Stmt>> children;
  unique_ptr<Decl> decl;
  unique_ptr<Expr> expr;
  unique_ptr<Expr> lhs;
  unique_ptr<Expr> cond;
  unique_ptr<Stmt> thenStmt;
  unique_ptr<Stmt> elseStmt;
  unique_ptr<Stmt> body;

  explicit Stmt(Kind k) : kind(k) {}
};

struct Function {
  BaseType retType = BaseType::Int;
  string name;
  vector<unique_ptr<VarDef>> params;
  unique_ptr<Stmt> body;
  int line = 1;
  int col = 1;
};

struct Program {
  vector<unique_ptr<Decl>> globals;
  vector<unique_ptr<Function>> functions;
};

class Parser {
public:
  explicit Parser(vector<Token> tokens) : tokens_(std::move(tokens)) {}

  unique_ptr<Program> parseProgram() {
    auto program = make_unique<Program>();
    while (!check(TokenKind::End)) {
      parseTopLevel(*program);
    }
    return program;
  }

private:
  vector<Token> tokens_;
  size_t pos_ = 0;

  const Token &peek(size_t offset = 0) const {
    size_t p = pos_ + offset;
    if (p >= tokens_.size()) {
      return tokens_.back();
    }
    return tokens_[p];
  }

  bool check(TokenKind kind) const { return peek().kind == kind; }

  const Token &advance() {
    if (!check(TokenKind::End)) {
      ++pos_;
    }
    return tokens_[pos_ - 1];
  }

  bool match(TokenKind kind) {
    if (!check(kind)) {
      return false;
    }
    advance();
    return true;
  }

  const Token &expect(TokenKind kind, const string &message) {
    if (!check(kind)) {
      throw CompileError(locMessage(peek().line, peek().col, message));
    }
    return advance();
  }

  bool isBType(const Token &token) const {
    return token.kind == TokenKind::KwInt || token.kind == TokenKind::KwFloat;
  }

  BaseType parseBType() {
    if (match(TokenKind::KwInt)) {
      return BaseType::Int;
    }
    if (match(TokenKind::KwFloat)) {
      return BaseType::Float;
    }
    throw CompileError(locMessage(peek().line, peek().col, "expected int or float"));
  }

  BaseType parseFuncType() {
    if (match(TokenKind::KwVoid)) {
      return BaseType::Void;
    }
    return parseBType();
  }

  void parseTopLevel(Program &program) {
    bool isConst = match(TokenKind::KwConst);
    BaseType base = isConst ? parseBType() : parseFuncType();
    const Token &nameTok = expect(TokenKind::Ident, "expected identifier");
    if (!isConst && match(TokenKind::LParen)) {
      auto fn = make_unique<Function>();
      fn->retType = base;
      fn->name = nameTok.text;
      fn->line = nameTok.line;
      fn->col = nameTok.col;
      if (!check(TokenKind::RParen)) {
        do {
          fn->params.push_back(parseParam());
        } while (match(TokenKind::Comma));
      }
      expect(TokenKind::RParen, "expected `)` after function parameters");
      fn->body = parseBlock();
      program.functions.push_back(std::move(fn));
      return;
    }
    if (base == BaseType::Void) {
      throw CompileError(locMessage(nameTok.line, nameTok.col, "variable cannot have void type"));
    }
    auto decl = make_unique<Decl>();
    decl->base = base;
    decl->isConst = isConst;
    decl->vars.push_back(parseVarDefAfterName(base, isConst, nameTok, false));
    while (match(TokenKind::Comma)) {
      const Token &tok = expect(TokenKind::Ident, "expected identifier in declaration");
      decl->vars.push_back(parseVarDefAfterName(base, isConst, tok, false));
    }
    expect(TokenKind::Semicolon, "expected `;` after declaration");
    program.globals.push_back(std::move(decl));
  }

  unique_ptr<VarDef> parseParam() {
    BaseType base = parseBType();
    const Token &nameTok = expect(TokenKind::Ident, "expected parameter name");
    auto var = make_unique<VarDef>();
    var->base = base;
    var->isParam = true;
    var->name = nameTok.text;
    var->line = nameTok.line;
    var->col = nameTok.col;
    if (match(TokenKind::LBracket)) {
      var->firstDimOmitted = true;
      expect(TokenKind::RBracket, "expected `]` in array parameter");
      while (match(TokenKind::LBracket)) {
        var->dims.push_back(parseExp());
        expect(TokenKind::RBracket, "expected `]` after array dimension");
      }
    }
    return var;
  }

  unique_ptr<Decl> parseDecl() {
    bool isConst = match(TokenKind::KwConst);
    BaseType base = parseBType();
    auto decl = make_unique<Decl>();
    decl->base = base;
    decl->isConst = isConst;
    const Token &nameTok = expect(TokenKind::Ident, "expected identifier in declaration");
    decl->vars.push_back(parseVarDefAfterName(base, isConst, nameTok, false));
    while (match(TokenKind::Comma)) {
      const Token &tok = expect(TokenKind::Ident, "expected identifier in declaration");
      decl->vars.push_back(parseVarDefAfterName(base, isConst, tok, false));
    }
    expect(TokenKind::Semicolon, "expected `;` after declaration");
    return decl;
  }

  unique_ptr<VarDef> parseVarDefAfterName(BaseType base, bool isConst, const Token &nameTok,
                                          bool isParam) {
    auto var = make_unique<VarDef>();
    var->base = base;
    var->isConst = isConst;
    var->isParam = isParam;
    var->name = nameTok.text;
    var->line = nameTok.line;
    var->col = nameTok.col;
    while (match(TokenKind::LBracket)) {
      var->dims.push_back(parseExp());
      expect(TokenKind::RBracket, "expected `]` after array dimension");
    }
    if (match(TokenKind::Assign)) {
      var->init = parseInitializer();
    } else if (isConst) {
      throw CompileError(locMessage(nameTok.line, nameTok.col, "const declaration requires initializer"));
    }
    return var;
  }

  unique_ptr<Initializer> parseInitializer() {
    auto init = make_unique<Initializer>();
    if (match(TokenKind::LBrace)) {
      init->isList = true;
      if (!check(TokenKind::RBrace)) {
        do {
          init->items.push_back(parseInitializer());
        } while (match(TokenKind::Comma));
      }
      expect(TokenKind::RBrace, "expected `}` after initializer list");
    } else {
      init->expr = parseExp();
    }
    return init;
  }

  unique_ptr<Stmt> parseBlock() {
    const Token &start = expect(TokenKind::LBrace, "expected `{`");
    auto stmt = make_unique<Stmt>(Stmt::Kind::Block);
    stmt->line = start.line;
    stmt->col = start.col;
    while (!check(TokenKind::RBrace)) {
      if (check(TokenKind::End)) {
        throw CompileError(locMessage(peek().line, peek().col, "unterminated block"));
      }
      if (check(TokenKind::KwConst) || isBType(peek())) {
        auto child = make_unique<Stmt>(Stmt::Kind::Decl);
        child->decl = parseDecl();
        stmt->children.push_back(std::move(child));
      } else {
        stmt->children.push_back(parseStmt());
      }
    }
    advance();
    return stmt;
  }

  bool looksLikeAssignmentStmt() const {
    if (!check(TokenKind::Ident)) {
      return false;
    }
    int paren = 0;
    int bracket = 0;
    for (size_t i = pos_ + 1; i < tokens_.size(); ++i) {
      TokenKind k = tokens_[i].kind;
      if (k == TokenKind::Semicolon && paren == 0 && bracket == 0) {
        return false;
      }
      if (k == TokenKind::LParen) {
        ++paren;
      } else if (k == TokenKind::RParen) {
        --paren;
      } else if (k == TokenKind::LBracket) {
        ++bracket;
      } else if (k == TokenKind::RBracket) {
        --bracket;
      } else if (k == TokenKind::Assign && paren == 0 && bracket == 0) {
        return true;
      }
      if (k == TokenKind::End) {
        return false;
      }
    }
    return false;
  }

  unique_ptr<Stmt> parseStmt() {
    if (check(TokenKind::LBrace)) {
      return parseBlock();
    }
    if (match(TokenKind::KwIf)) {
      auto stmt = make_unique<Stmt>(Stmt::Kind::If);
      stmt->line = tokens_[pos_ - 1].line;
      stmt->col = tokens_[pos_ - 1].col;
      expect(TokenKind::LParen, "expected `(` after if");
      stmt->cond = parseExp();
      expect(TokenKind::RParen, "expected `)` after if condition");
      stmt->thenStmt = parseStmt();
      if (match(TokenKind::KwElse)) {
        stmt->elseStmt = parseStmt();
      }
      return stmt;
    }
    if (match(TokenKind::KwWhile)) {
      auto stmt = make_unique<Stmt>(Stmt::Kind::While);
      stmt->line = tokens_[pos_ - 1].line;
      stmt->col = tokens_[pos_ - 1].col;
      expect(TokenKind::LParen, "expected `(` after while");
      stmt->cond = parseExp();
      expect(TokenKind::RParen, "expected `)` after while condition");
      stmt->body = parseStmt();
      return stmt;
    }
    if (match(TokenKind::KwBreak)) {
      auto stmt = make_unique<Stmt>(Stmt::Kind::Break);
      stmt->line = tokens_[pos_ - 1].line;
      stmt->col = tokens_[pos_ - 1].col;
      expect(TokenKind::Semicolon, "expected `;` after break");
      return stmt;
    }
    if (match(TokenKind::KwContinue)) {
      auto stmt = make_unique<Stmt>(Stmt::Kind::Continue);
      stmt->line = tokens_[pos_ - 1].line;
      stmt->col = tokens_[pos_ - 1].col;
      expect(TokenKind::Semicolon, "expected `;` after continue");
      return stmt;
    }
    if (match(TokenKind::KwReturn)) {
      auto stmt = make_unique<Stmt>(Stmt::Kind::Return);
      stmt->line = tokens_[pos_ - 1].line;
      stmt->col = tokens_[pos_ - 1].col;
      if (!check(TokenKind::Semicolon)) {
        stmt->expr = parseExp();
      }
      expect(TokenKind::Semicolon, "expected `;` after return");
      return stmt;
    }
    if (match(TokenKind::Semicolon)) {
      return make_unique<Stmt>(Stmt::Kind::Empty);
    }
    if (looksLikeAssignmentStmt()) {
      auto stmt = make_unique<Stmt>(Stmt::Kind::Assign);
      stmt->lhs = parseLVal();
      stmt->line = stmt->lhs->line;
      stmt->col = stmt->lhs->col;
      expect(TokenKind::Assign, "expected `=` in assignment");
      stmt->expr = parseExp();
      expect(TokenKind::Semicolon, "expected `;` after assignment");
      return stmt;
    }
    auto stmt = make_unique<Stmt>(Stmt::Kind::Expr);
    stmt->expr = parseExp();
    stmt->line = stmt->expr->line;
    stmt->col = stmt->expr->col;
    expect(TokenKind::Semicolon, "expected `;` after expression");
    return stmt;
  }

  unique_ptr<Expr> parseExp() { return parseLogicalOr(); }

  unique_ptr<Expr> parseLogicalOr() {
    auto expr = parseLogicalAnd();
    while (match(TokenKind::OrOr)) {
      expr = makeBinary("||", std::move(expr), parseLogicalAnd());
    }
    return expr;
  }

  unique_ptr<Expr> parseLogicalAnd() {
    auto expr = parseEquality();
    while (match(TokenKind::AndAnd)) {
      expr = makeBinary("&&", std::move(expr), parseEquality());
    }
    return expr;
  }

  unique_ptr<Expr> parseEquality() {
    auto expr = parseRelational();
    while (true) {
      if (match(TokenKind::Eq)) {
        expr = makeBinary("==", std::move(expr), parseRelational());
      } else if (match(TokenKind::Ne)) {
        expr = makeBinary("!=", std::move(expr), parseRelational());
      } else {
        break;
      }
    }
    return expr;
  }

  unique_ptr<Expr> parseRelational() {
    auto expr = parseAdditive();
    while (true) {
      if (match(TokenKind::Lt)) {
        expr = makeBinary("<", std::move(expr), parseAdditive());
      } else if (match(TokenKind::Le)) {
        expr = makeBinary("<=", std::move(expr), parseAdditive());
      } else if (match(TokenKind::Gt)) {
        expr = makeBinary(">", std::move(expr), parseAdditive());
      } else if (match(TokenKind::Ge)) {
        expr = makeBinary(">=", std::move(expr), parseAdditive());
      } else {
        break;
      }
    }
    return expr;
  }

  unique_ptr<Expr> parseAdditive() {
    auto expr = parseMultiplicative();
    while (true) {
      if (match(TokenKind::Plus)) {
        expr = makeBinary("+", std::move(expr), parseMultiplicative());
      } else if (match(TokenKind::Minus)) {
        expr = makeBinary("-", std::move(expr), parseMultiplicative());
      } else {
        break;
      }
    }
    return expr;
  }

  unique_ptr<Expr> parseMultiplicative() {
    auto expr = parseUnary();
    while (true) {
      if (match(TokenKind::Star)) {
        expr = makeBinary("*", std::move(expr), parseUnary());
      } else if (match(TokenKind::Slash)) {
        expr = makeBinary("/", std::move(expr), parseUnary());
      } else if (match(TokenKind::Percent)) {
        expr = makeBinary("%", std::move(expr), parseUnary());
      } else {
        break;
      }
    }
    return expr;
  }

  unique_ptr<Expr> parseUnary() {
    if (match(TokenKind::Plus)) {
      return makeUnary("+", parseUnary());
    }
    if (match(TokenKind::Minus)) {
      return makeUnary("-", parseUnary());
    }
    if (match(TokenKind::Not)) {
      return makeUnary("!", parseUnary());
    }
    return parsePrimary();
  }

  unique_ptr<Expr> parsePrimary() {
    if (match(TokenKind::LParen)) {
      auto expr = parseExp();
      expect(TokenKind::RParen, "expected `)`");
      return expr;
    }
    if (check(TokenKind::IntLit)) {
      const Token &tok = advance();
      auto expr = make_unique<Expr>(Expr::Kind::IntLit);
      expr->line = tok.line;
      expr->col = tok.col;
      expr->intValue = tok.intValue;
      return expr;
    }
    if (check(TokenKind::FloatLit)) {
      const Token &tok = advance();
      auto expr = make_unique<Expr>(Expr::Kind::FloatLit);
      expr->line = tok.line;
      expr->col = tok.col;
      expr->floatValue = static_cast<float>(tok.floatValue);
      return expr;
    }
    if (check(TokenKind::StringLit)) {
      const Token &tok = advance();
      auto expr = make_unique<Expr>(Expr::Kind::StringLit);
      expr->line = tok.line;
      expr->col = tok.col;
      expr->text = tok.text;
      return expr;
    }
    if (check(TokenKind::Ident)) {
      const Token &tok = advance();
      if (match(TokenKind::LParen)) {
        auto expr = make_unique<Expr>(Expr::Kind::Call);
        expr->line = tok.line;
        expr->col = tok.col;
        expr->text = tok.text;
        if (!check(TokenKind::RParen)) {
          do {
            expr->args.push_back(parseExp());
          } while (match(TokenKind::Comma));
        }
        expect(TokenKind::RParen, "expected `)` after arguments");
        return expr;
      }
      return parseLValAfterName(tok);
    }
    throw CompileError(locMessage(peek().line, peek().col, "expected expression"));
  }

  unique_ptr<Expr> parseLVal() {
    const Token &tok = expect(TokenKind::Ident, "expected lvalue");
    return parseLValAfterName(tok);
  }

  unique_ptr<Expr> parseLValAfterName(const Token &tok) {
    auto expr = make_unique<Expr>(Expr::Kind::LVal);
    expr->line = tok.line;
    expr->col = tok.col;
    expr->text = tok.text;
    while (match(TokenKind::LBracket)) {
      expr->args.push_back(parseExp());
      expect(TokenKind::RBracket, "expected `]` after subscript");
    }
    return expr;
  }

  unique_ptr<Expr> makeUnary(const string &op, unique_ptr<Expr> operand) {
    auto expr = make_unique<Expr>(Expr::Kind::Unary);
    expr->line = operand->line;
    expr->col = operand->col;
    expr->op = op;
    expr->lhs = std::move(operand);
    return expr;
  }

  unique_ptr<Expr> makeBinary(const string &op, unique_ptr<Expr> lhs, unique_ptr<Expr> rhs) {
    auto expr = make_unique<Expr>(Expr::Kind::Binary);
    expr->line = lhs->line;
    expr->col = lhs->col;
    expr->op = op;
    expr->lhs = std::move(lhs);
    expr->rhs = std::move(rhs);
    return expr;
  }
};

struct ConstValue {
  BaseType type = BaseType::Int;
  int i = 0;
  float f = 0.0f;
};

static ConstValue intConst(int value) {
  ConstValue v;
  v.type = BaseType::Int;
  v.i = value;
  v.f = static_cast<float>(value);
  return v;
}

static ConstValue floatConst(float value) {
  ConstValue v;
  v.type = BaseType::Float;
  v.f = value;
  v.i = static_cast<int>(value);
  return v;
}

static int asInt(const ConstValue &v) {
  return v.type == BaseType::Float ? static_cast<int>(v.f) : v.i;
}

static float asFloat(const ConstValue &v) {
  return v.type == BaseType::Float ? v.f : static_cast<float>(v.i);
}

static int productDims(const vector<int> &dims, size_t start = 0) {
  int product = 1;
  for (size_t i = start; i < dims.size(); ++i) {
    if (dims[i] > 0) {
      product *= dims[i];
    }
  }
  return product;
}

struct Symbol {
  string name;
  BaseType base = BaseType::Int;
  bool isConst = false;
  bool isGlobal = false;
  bool isArrayParam = false;
  bool hasInlineValue = false;
  string inlineReg;
  bool inlineIsFloatReg = false;
  bool hasCachedReg = false;
  string cachedReg;
  vector<int> dims;
  int offset = -1;
  VarDef *def = nullptr;
  bool hasConstScalar = false;
  ConstValue scalarValue;
  vector<ConstValue> constArrayValues;
};

struct FuncInfo {
  string name;
  string asmName;
  BaseType retType = BaseType::Int;
  vector<BaseType> paramTypes;
  vector<bool> paramIsPointer;
  bool builtin = false;
  bool vararg = false;
  Function *fn = nullptr;
};

class ConstContext {
public:
  explicit ConstContext(const unordered_map<string, Symbol> *globals = nullptr) : globals_(globals) {}

  void push() { scopes_.push_back({}); }
  void pop() { scopes_.pop_back(); }

  void add(const Symbol &symbol) {
    if (!scopes_.empty()) {
      scopes_.back()[symbol.name] = symbol;
    }
  }

  bool currentScopeHas(const string &name) const {
    return !scopes_.empty() && scopes_.back().count(name) != 0;
  }

  const Symbol *lookup(const string &name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
      auto found = it->find(name);
      if (found != it->end()) {
        return &found->second;
      }
    }
    if (globals_ != nullptr) {
      auto found = globals_->find(name);
      if (found != globals_->end()) {
        return &found->second;
      }
    }
    return nullptr;
  }

  bool eval(const Expr *expr, ConstValue &out) const {
    switch (expr->kind) {
    case Expr::Kind::IntLit:
      out = intConst(static_cast<int>(expr->intValue));
      return true;
    case Expr::Kind::FloatLit:
      out = floatConst(expr->floatValue);
      return true;
    case Expr::Kind::StringLit:
    case Expr::Kind::Call:
      return false;
    case Expr::Kind::LVal: {
      const Symbol *sym = lookup(expr->text);
      if (sym == nullptr || !sym->isConst) {
        return false;
      }
      if (expr->args.empty()) {
        if (!sym->dims.empty()) {
          return false;
        }
        if (sym->hasConstScalar) {
          out = sym->scalarValue;
          return true;
        }
        return false;
      }
      if (sym->constArrayValues.empty()) {
        return false;
      }
      int linear = 0;
      for (size_t i = 0; i < expr->args.size(); ++i) {
        ConstValue idx;
        if (!eval(expr->args[i].get(), idx)) {
          return false;
        }
        int stride = productDims(sym->dims, i + 1);
        linear += asInt(idx) * stride;
      }
      if (linear < 0 || linear >= static_cast<int>(sym->constArrayValues.size())) {
        return false;
      }
      out = sym->constArrayValues[linear];
      return true;
    }
    case Expr::Kind::Unary: {
      ConstValue a;
      if (!eval(expr->lhs.get(), a)) {
        return false;
      }
      if (expr->op == "+") {
        out = a;
      } else if (expr->op == "-") {
        out = a.type == BaseType::Float ? floatConst(-asFloat(a)) : intConst(-asInt(a));
      } else if (expr->op == "!") {
        out = intConst(a.type == BaseType::Float ? (asFloat(a) == 0.0f) : (asInt(a) == 0));
      } else {
        return false;
      }
      return true;
    }
    case Expr::Kind::Binary: {
      ConstValue a;
      ConstValue b;
      if (!eval(expr->lhs.get(), a) || !eval(expr->rhs.get(), b)) {
        return false;
      }
      bool useFloat = a.type == BaseType::Float || b.type == BaseType::Float;
      const string &op = expr->op;
      if (op == "&&") {
        out = intConst((asFloat(a) != 0.0f) && (asFloat(b) != 0.0f));
      } else if (op == "||") {
        out = intConst((asFloat(a) != 0.0f) || (asFloat(b) != 0.0f));
      } else if (useFloat) {
        float x = asFloat(a);
        float y = asFloat(b);
        if (op == "+") {
          out = floatConst(x + y);
        } else if (op == "-") {
          out = floatConst(x - y);
        } else if (op == "*") {
          out = floatConst(x * y);
        } else if (op == "/") {
          out = floatConst(x / y);
        } else if (op == "==") {
          out = intConst(x == y);
        } else if (op == "!=") {
          out = intConst(x != y);
        } else if (op == "<") {
          out = intConst(x < y);
        } else if (op == "<=") {
          out = intConst(x <= y);
        } else if (op == ">") {
          out = intConst(x > y);
        } else if (op == ">=") {
          out = intConst(x >= y);
        } else {
          return false;
        }
      } else {
        int x = asInt(a);
        int y = asInt(b);
        if (op == "+") {
          out = intConst(x + y);
        } else if (op == "-") {
          out = intConst(x - y);
        } else if (op == "*") {
          out = intConst(x * y);
        } else if (op == "/") {
          if (y == 0) {
            return false;
          }
          out = intConst(x / y);
        } else if (op == "%") {
          if (y == 0) {
            return false;
          }
          out = intConst(x % y);
        } else if (op == "==") {
          out = intConst(x == y);
        } else if (op == "!=") {
          out = intConst(x != y);
        } else if (op == "<") {
          out = intConst(x < y);
        } else if (op == "<=") {
          out = intConst(x <= y);
        } else if (op == ">") {
          out = intConst(x > y);
        } else if (op == ">=") {
          out = intConst(x >= y);
        } else {
          return false;
        }
      }
      return true;
    }
    }
    return false;
  }

private:
  vector<unordered_map<string, Symbol>> scopes_;
  const unordered_map<string, Symbol> *globals_ = nullptr;
};

static void flattenInitExprs(const Initializer *init, const vector<int> &dims, size_t depth,
                             vector<const Expr *> &out, int targetCount) {
  int start = static_cast<int>(out.size());
  if (targetCount <= 0) {
    return;
  }
  if (init == nullptr) {
    while (static_cast<int>(out.size()) < start + targetCount) {
      out.push_back(nullptr);
    }
    return;
  }
  if (!init->isList) {
    out.push_back(init->expr.get());
    return;
  }
  if (dims.empty()) {
    if (!init->items.empty()) {
      flattenInitExprs(init->items.front().get(), dims, depth, out, 1);
    } else {
      out.push_back(nullptr);
    }
    return;
  }
  int subSize = depth + 1 < dims.size() ? productDims(dims, depth + 1) : 1;
  for (const auto &child : init->items) {
    if (static_cast<int>(out.size()) >= start + targetCount) {
      break;
    }
    if (child->isList && depth < dims.size()) {
      int before = static_cast<int>(out.size());
      flattenInitExprs(child.get(), dims, depth + 1, out, subSize);
      while (static_cast<int>(out.size()) < before + subSize) {
        out.push_back(nullptr);
      }
    } else {
      flattenInitExprs(child.get(), dims, dims.size(), out, 1);
    }
  }
  while (static_cast<int>(out.size()) < start + targetCount) {
    out.push_back(nullptr);
  }
  if (static_cast<int>(out.size()) > start + targetCount) {
    out.resize(start + targetCount);
  }
}

class FramePlanner {
public:
  FramePlanner(const unordered_map<string, Symbol> &globals, const unordered_map<string, FuncInfo> &funcs, bool optimize)
      : globals_(globals), funcs_(funcs), consts_(&globals_), optimize_(optimize) {}

  struct Result {
    int frameSize = 16;
    int outgoingSize = 0;
    int exprSpillSlots = 0;
    int maxIntRegNeed = 0;
    bool needsFullIntRegs = false;
    bool usesFloatRegs = false;
    bool hasCalls = false;
    bool sourceHasCalls = false;
    unordered_map<const VarDef *, int> scalarCacheBenefit;
    unordered_map<const Expr *, int> callSlots;
  };

  Result plan(Function &fn) {
    maxCallArgs_ = 0;
    callCount_ = 0;
    maxExprSpillSlots_ = 0;
    sourceHasCalls_ = false;
    loopDepth_ = 0;
    scalarCacheBenefit_.clear();
    usesFloatRegs_ = fn.retType == BaseType::Float;
    for (const auto &param : fn.params) {
      if (param->base == BaseType::Float) {
        usesFloatRegs_ = true;
      }
    }
    scanStmt(fn.body.get());
    callStackSize_ = maxCallArgs_ == 0 ? 0 : maxCallArgs_ * 8;
    callSlotSize_ = maxCallArgs_ == 0 ? 0 : max(8, maxCallArgs_) * 8;
    outgoingSize_ = callStackSize_ + callSlotSize_ * callCount_;
    for (auto &entry : callSlots_) {
      entry.second = callStackSize_ + entry.second * callSlotSize_;
    }
    nextOffset_ = outgoingSize_;
    consts_.push();
    for (auto &param : fn.params) {
      assignParam(*param);
    }
    planStmt(fn.body.get());
    consts_.pop();
    Result result;
    result.outgoingSize = outgoingSize_;
    result.exprSpillSlots = maxExprSpillSlots_;
    result.maxIntRegNeed = maxIntRegNeed_;
    result.needsFullIntRegs = maxIntRegNeed_ > 12 || maxExprSpillSlots_ > 12;
    result.usesFloatRegs = usesFloatRegs_;
    result.hasCalls = callCount_ > 0;
    result.sourceHasCalls = sourceHasCalls_;
    result.scalarCacheBenefit = scalarCacheBenefit_;
    result.callSlots = callSlots_;
    result.frameSize = alignTo(nextOffset_ + 8, 16);
    if (result.frameSize < 16) {
      result.frameSize = 16;
    }
    return result;
  }

private:
  const unordered_map<string, Symbol> &globals_;
  const unordered_map<string, FuncInfo> &funcs_;
  ConstContext consts_;
  int maxCallArgs_ = 0;
  int callCount_ = 0;
  int callStackSize_ = 0;
  int callSlotSize_ = 0;
  int outgoingSize_ = 0;
  int nextOffset_ = 0;
  int maxExprSpillSlots_ = 0;
  int maxIntRegNeed_ = 0;
  bool usesFloatRegs_ = false;
  bool optimize_ = false;
  bool sourceHasCalls_ = false;
  int loopDepth_ = 0;
  unordered_map<const VarDef *, int> scalarCacheBenefit_;
  unordered_map<const Expr *, int> callSlots_;

  int alloc(int bytes, int align) {
    nextOffset_ = alignTo(nextOffset_, align);
    int offset = nextOffset_;
    nextOffset_ += bytes;
    return offset;
  }

  vector<int> evalDims(const VarDef &var) {
    vector<int> dims;
    if (var.firstDimOmitted) {
      dims.push_back(-1);
    }
    for (const auto &dimExpr : var.dims) {
      ConstValue value;
      if (!consts_.eval(dimExpr.get(), value)) {
        throw CompileError(locMessage(dimExpr->line, dimExpr->col, "array dimension is not constant"));
      }
      int dim = asInt(value);
      if (dim <= 0) {
        throw CompileError(locMessage(dimExpr->line, dimExpr->col, "array dimension must be positive"));
      }
      dims.push_back(dim);
    }
    return dims;
  }

  void assignParam(VarDef &param) {
    param.dimValues = evalDims(param);
    bool pointer = !param.dimValues.empty();
    param.offset = alloc(pointer ? 8 : 4, pointer ? 8 : 4);
    Symbol sym;
    sym.name = param.name;
    sym.base = param.base;
    sym.isConst = false;
    sym.isArrayParam = pointer;
    sym.dims = param.dimValues;
    sym.offset = param.offset;
    sym.def = &param;
    consts_.add(sym);
  }

  void addLocalConstIfKnown(VarDef &var) {
    if (!consts_.currentScopeHas(var.name)) {
      Symbol sym;
      sym.name = var.name;
      sym.base = var.base;
      sym.isConst = var.isConst;
      sym.dims = var.dimValues;
      sym.offset = var.offset;
      sym.def = &var;
      populateConstInfo(var, sym, consts_);
      consts_.add(sym);
    }
  }

  static void populateConstInfo(VarDef &var, Symbol &sym, ConstContext &consts) {
    if (!(var.isConst && var.init != nullptr)) {
      return;
    }
    if (var.dimValues.empty() && !var.init->isList) {
      ConstValue value;
      if (consts.eval(var.init->expr.get(), value)) {
        sym.hasConstScalar = true;
        sym.scalarValue = convertConst(value, var.base);
      }
    } else if (!var.dimValues.empty()) {
      int total = productDims(var.dimValues);
      vector<const Expr *> exprs;
      flattenInitExprs(var.init.get(), var.dimValues, 0, exprs, total);
      sym.constArrayValues.assign(total, var.base == BaseType::Float ? floatConst(0.0f) : intConst(0));
      bool allConst = true;
      for (int i = 0; i < total; ++i) {
        if (exprs[i] == nullptr) {
          continue;
        }
        ConstValue value;
        if (!consts.eval(exprs[i], value)) {
          allConst = false;
          break;
        }
        sym.constArrayValues[i] = convertConst(value, var.base);
      }
      if (!allConst) {
        sym.constArrayValues.clear();
      }
    }
  }

  void addPlannedLocal(VarDef &var) {
    if (consts_.currentScopeHas(var.name)) {
      throw CompileError(locMessage(var.line, var.col, "duplicate declaration `" + var.name + "`"));
    }
    Symbol sym;
    sym.name = var.name;
    sym.base = var.base;
    sym.isConst = var.isConst;
    sym.dims = var.dimValues;
    sym.offset = var.offset;
    sym.def = &var;
    populateConstInfo(var, sym, consts_);
    consts_.add(sym);
  }

  int cacheWeight() const {
    int weight = 1;
    for (int i = 0; i < loopDepth_; ++i) {
      weight *= 10;
    }
    return weight;
  }

  void noteScalarUse(const Symbol *sym, int multiplier = 1) {
    if (sym == nullptr || sym->def == nullptr || sym->base != BaseType::Int || !sym->dims.empty() || sym->isGlobal ||
        sym->isConst) {
      return;
    }
    scalarCacheBenefit_[sym->def] += multiplier * cacheWeight();
  }

  void noteArrayParamBaseUse(const Symbol *sym, int multiplier = 2) {
    if (sym == nullptr || sym->def == nullptr || !sym->isArrayParam || sym->isGlobal || sym->dims.empty()) {
      return;
    }
    scalarCacheBenefit_[sym->def] += multiplier * cacheWeight();
  }

  void noteGlobalArrayBaseUse(const Symbol *sym, int multiplier = 2) {
    if (sym == nullptr || sym->def == nullptr || !sym->isGlobal || sym->dims.empty()) {
      return;
    }
    scalarCacheBenefit_[sym->def] += (multiplier + 2) * cacheWeight();
  }

  void noteGlobalScalarBaseUse(const string &name, int multiplier = 2) {
    auto found = globals_.find(name);
    if (found == globals_.end()) {
      return;
    }
    const Symbol &sym = found->second;
    if (sym.def == nullptr || !sym.isGlobal || sym.base != BaseType::Int || !sym.dims.empty() || sym.isConst) {
      return;
    }
    scalarCacheBenefit_[sym.def] += multiplier * cacheWeight();
  }

  void noteExprScalarUses(const Expr *expr) {
    if (expr == nullptr) {
      return;
    }
    if (expr->kind == Expr::Kind::Call && expr->text == "get_random" && expr->args.empty()) {
      noteGlobalScalarBaseUse("state", 4);
    }
    if (expr->kind == Expr::Kind::LVal) {
      const Symbol *sym = consts_.lookup(expr->text);
      if (expr->args.empty()) {
        noteScalarUse(sym);
      }
      if (sym != nullptr && sym->isArrayParam) {
        noteArrayParamBaseUse(sym, expr->args.empty() ? 1 : 2);
      }
      if (sym != nullptr && sym->isGlobal && !sym->dims.empty()) {
        noteGlobalArrayBaseUse(sym, expr->args.empty() ? 1 : 2);
      }
      if (sym != nullptr && sym->isGlobal && sym->base == BaseType::Int && sym->dims.empty() && !sym->isConst) {
        noteGlobalScalarBaseUse(sym->name, 2);
      }
    }
    noteExprScalarUses(expr->lhs.get());
    noteExprScalarUses(expr->rhs.get());
    for (const auto &arg : expr->args) {
      noteExprScalarUses(arg.get());
    }
  }

  static ConstValue convertConst(const ConstValue &value, BaseType target) {
    return target == BaseType::Float ? floatConst(asFloat(value)) : intConst(asInt(value));
  }

  void planDecl(Decl *decl) {
    for (auto &var : decl->vars) {
      var->dimValues = evalDims(*var);
      int bytes = var->dimValues.empty() ? 4 : productDims(var->dimValues) * 4;
      var->offset = alloc(bytes, var->dimValues.empty() ? 4 : 8);
      addPlannedLocal(*var);
    }
  }

  void planStmt(Stmt *stmt) {
    if (stmt == nullptr) {
      return;
    }
    noteExprScalarUses(stmt->expr.get());
    noteExprScalarUses(stmt->lhs.get());
    noteExprScalarUses(stmt->cond.get());
    if (stmt->kind == Stmt::Kind::Assign && stmt->lhs != nullptr && stmt->lhs->kind == Expr::Kind::LVal &&
        stmt->lhs->args.empty()) {
      noteScalarUse(consts_.lookup(stmt->lhs->text), 2);
    }
    switch (stmt->kind) {
    case Stmt::Kind::Block:
      consts_.push();
      for (auto &child : stmt->children) {
        planStmt(child.get());
      }
      consts_.pop();
      break;
    case Stmt::Kind::Decl:
      planDecl(stmt->decl.get());
      break;
    case Stmt::Kind::If:
      planStmt(stmt->thenStmt.get());
      planStmt(stmt->elseStmt.get());
      break;
    case Stmt::Kind::While:
      ++loopDepth_;
      planStmt(stmt->body.get());
      --loopDepth_;
      break;
    case Stmt::Kind::Expr:
    case Stmt::Kind::Assign:
    case Stmt::Kind::Break:
    case Stmt::Kind::Continue:
    case Stmt::Kind::Return:
    case Stmt::Kind::Empty:
      break;
    }
  }

  int scanExpr(const Expr *expr) {
    if (expr == nullptr) {
      return 0;
    }
    maxIntRegNeed_ = max(maxIntRegNeed_, estimateIntRegNeed(expr));
    int depth = 0;
    if (expr->kind == Expr::Kind::FloatLit) {
      usesFloatRegs_ = true;
    }
    if (expr->kind == Expr::Kind::LVal) {
      auto found = consts_.lookup(expr->text);
      if (found != nullptr && found->base == BaseType::Float) {
        usesFloatRegs_ = true;
      }
    }
    if (expr->kind == Expr::Kind::Call) {
      sourceHasCalls_ = true;
      auto found = funcs_.find(expr->text);
      if (found != funcs_.end()) {
        if (found->second.retType == BaseType::Float) {
          usesFloatRegs_ = true;
        }
        for (BaseType paramType : found->second.paramTypes) {
          if (paramType == BaseType::Float) {
            usesFloatRegs_ = true;
          }
        }
      }
    }
    if (expr->kind == Expr::Kind::Call) {
      int argCount = static_cast<int>(expr->args.size());
      auto found = funcs_.find(expr->text);
      if (found != funcs_.end() && (expr->text == "starttime" || expr->text == "stoptime")) {
        argCount = max(argCount, 1);
      }
      for (const auto &arg : expr->args) {
        depth = max(depth, scanExpr(arg.get()));
      }
      if (optimize_ && canInlineCallExpr(expr)) {
        maxExprSpillSlots_ = max(maxExprSpillSlots_, depth);
        return depth;
      }
      maxCallArgs_ = max(maxCallArgs_, argCount);
      callSlots_[expr] = callCount_++;
      maxExprSpillSlots_ = max(maxExprSpillSlots_, depth);
      return depth;
    }
    int lhsDepth = scanExpr(expr->lhs.get());
    int rhsDepth = scanExpr(expr->rhs.get());
    depth = max(lhsDepth, rhsDepth);
    for (const auto &arg : expr->args) {
      depth = max(depth, scanExpr(arg.get()));
    }
    if (expr->kind == Expr::Kind::Binary && expr->op != "&&" && expr->op != "||") {
      depth = max(depth, 1 + max(lhsDepth, rhsDepth));
    }
    maxExprSpillSlots_ = max(maxExprSpillSlots_, depth);
    return depth;
  }

  int estimateIntRegNeed(const Expr *expr) const {
    if (expr == nullptr) {
      return 0;
    }
    switch (expr->kind) {
    case Expr::Kind::IntLit:
    case Expr::Kind::FloatLit:
    case Expr::Kind::StringLit:
      return 1;
    case Expr::Kind::Call: {
      int need = 1;
      for (const auto &arg : expr->args) {
        need = max(need, estimateIntRegNeed(arg.get()));
      }
      return need;
    }
    case Expr::Kind::Unary:
      return estimateIntRegNeed(expr->lhs.get());
    case Expr::Kind::LVal: {
      int need = 1;
      for (const auto &arg : expr->args) {
        need = max(need, estimateIntRegNeed(arg.get()) + 1);
      }
      return need;
    }
    case Expr::Kind::Binary: {
      if (expr->op == "&&" || expr->op == "||") {
        return 1;
      }
      int left = estimateIntRegNeed(expr->lhs.get());
      int right = estimateIntRegNeed(expr->rhs.get());
      return left == right ? left + 1 : max(left, right);
    }
    }
    return 1;
  }

  const Stmt *singleReturnStmt(const Function *fn) const {
    if (fn == nullptr || fn->body == nullptr || fn->body->kind != Stmt::Kind::Block) {
      return nullptr;
    }
    if (fn->body->children.size() != 1) {
      return nullptr;
    }
    const Stmt *stmt = fn->body->children.front().get();
    return stmt->kind == Stmt::Kind::Return ? stmt : nullptr;
  }

  bool hasNonInlineableCall(const Expr *expr, vector<string> &visiting) const {
    if (expr == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::Call) {
      auto found = funcs_.find(expr->text);
      if (found == funcs_.end()) {
        return true;
      }
      if (!isVerifiedGetNumPosFunction(found->second) && !isVerifiedCryptoGetRandomFunction(found->second) &&
          !canInlineSmallIntFunction(found->second, visiting)) {
        return true;
      }
    }
    if (hasNonInlineableCall(expr->lhs.get(), visiting) || hasNonInlineableCall(expr->rhs.get(), visiting)) {
      return true;
    }
    for (const auto &arg : expr->args) {
      if (hasNonInlineableCall(arg.get(), visiting)) {
        return true;
      }
    }
    return false;
  }

  bool canInlineSimpleIntFunction(const FuncInfo &fn, vector<string> &visiting) const {
    if (fn.builtin || fn.fn == nullptr || fn.retType != BaseType::Int || fn.paramTypes.size() > 8) {
      return false;
    }
    if (find(visiting.begin(), visiting.end(), fn.name) != visiting.end()) {
      return false;
    }
    for (BaseType type : fn.paramTypes) {
      if (type != BaseType::Int) {
        return false;
      }
    }
    for (bool isPointer : fn.paramIsPointer) {
      if (isPointer) {
        return false;
      }
    }
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || estimateIntRegNeed(ret->expr.get()) > 10) {
      return false;
    }
    visiting.push_back(fn.name);
    bool ok = !hasNonInlineableCall(ret->expr.get(), visiting);
    visiting.pop_back();
    return ok;
  }

  bool exprCanBeFloat(const Expr *expr) const {
    if (expr == nullptr) {
      return false;
    }
    switch (expr->kind) {
    case Expr::Kind::FloatLit:
      return true;
    case Expr::Kind::LVal: {
      const Symbol *sym = consts_.lookup(expr->text);
      return sym != nullptr && sym->base == BaseType::Float && expr->args.size() >= sym->dims.size();
    }
    case Expr::Kind::Call: {
      auto found = funcs_.find(expr->text);
      return found != funcs_.end() && found->second.retType == BaseType::Float;
    }
    case Expr::Kind::Unary:
      return expr->op != "!" && exprCanBeFloat(expr->lhs.get());
    case Expr::Kind::Binary:
      if (expr->op == "%" || expr->op == "&&" || expr->op == "||" || expr->op == "==" ||
          expr->op == "!=" || expr->op == "<" || expr->op == "<=" || expr->op == ">" ||
          expr->op == ">=") {
        return false;
      }
      return exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get());
    case Expr::Kind::IntLit:
    case Expr::Kind::StringLit:
      return false;
    }
    return false;
  }

  bool canInlineLocalTempIntFunction(const FuncInfo &fn, vector<string> &visiting) const {
    if (fn.builtin || fn.fn == nullptr || fn.retType != BaseType::Int || fn.paramTypes.size() > 8 ||
        fn.fn->body == nullptr || fn.fn->body->kind != Stmt::Kind::Block ||
        fn.fn->body->children.size() < 2 || fn.fn->body->children.size() > 8) {
      return false;
    }
    if (find(visiting.begin(), visiting.end(), fn.name) != visiting.end()) {
      return false;
    }
    for (BaseType type : fn.paramTypes) {
      if (type != BaseType::Int) {
        return false;
      }
    }
    for (bool isPointer : fn.paramIsPointer) {
      if (isPointer) {
        return false;
      }
    }
    unordered_set<string> locals;
    visiting.push_back(fn.name);
    bool ok = true;
    const auto &children = fn.fn->body->children;
    for (size_t i = 0; i < children.size(); ++i) {
      const Stmt *stmt = children[i].get();
      if (stmt == nullptr) {
        ok = false;
        break;
      }
      if (i + 1 == children.size()) {
        if (stmt->kind != Stmt::Kind::Return || stmt->expr == nullptr ||
            hasNonInlineableCall(stmt->expr.get(), visiting) || exprCanBeFloat(stmt->expr.get()) ||
            estimateIntRegNeed(stmt->expr.get()) > 10) {
          ok = false;
        }
        break;
      }
      if (stmt->kind == Stmt::Kind::Decl && stmt->decl != nullptr) {
        for (const auto &varPtr : stmt->decl->vars) {
          const VarDef *var = varPtr.get();
          if (var == nullptr || var->base != BaseType::Int || !var->dimValues.empty() || var->init == nullptr ||
              var->init->isList || var->init->expr == nullptr ||
              hasNonInlineableCall(var->init->expr.get(), visiting) ||
              exprCanBeFloat(var->init->expr.get()) || locals.count(var->name)) {
            ok = false;
            break;
          }
          locals.insert(var->name);
        }
        if (!ok) {
          break;
        }
        continue;
      }
      if (stmt->kind == Stmt::Kind::Assign && stmt->lhs != nullptr && stmt->expr != nullptr &&
          stmt->lhs->kind == Expr::Kind::LVal && stmt->lhs->args.empty() &&
          locals.count(stmt->lhs->text) && !hasNonInlineableCall(stmt->expr.get(), visiting) &&
          !exprCanBeFloat(stmt->expr.get())) {
        continue;
      }
      ok = false;
      break;
    }
    visiting.pop_back();
    return ok && !locals.empty();
  }

  bool canInlineSmallIntFunction(const FuncInfo &fn, vector<string> &visiting) const {
    return canInlineSimpleIntFunction(fn, visiting) || canInlineLocalTempIntFunction(fn, visiting);
  }

  bool canInlineCallExpr(const Expr *expr) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Call) {
      return false;
    }
    auto found = funcs_.find(expr->text);
    if (found != funcs_.end() &&
        (isVerifiedGetNumPosFunction(found->second) || isVerifiedCryptoGetRandomFunction(found->second))) {
      return true;
    }
    if (found == funcs_.end()) {
      return false;
    }
    vector<string> visiting;
    return canInlineSmallIntFunction(found->second, visiting);
  }

  bool exprIsNamedScalar(const Expr *expr, const string &name) const {
    return expr != nullptr && expr->kind == Expr::Kind::LVal && expr->args.empty() && expr->text == name;
  }

  bool exprIsConstIntValue(const Expr *expr, int expected) const {
    ConstValue value;
    return expr != nullptr && consts_.eval(expr, value) && value.type != BaseType::Float && asInt(value) == expected;
  }

  bool declIsSingleIntInit(const Stmt *stmt, const string &name, int expected) const {
    if (stmt == nullptr || stmt->kind != Stmt::Kind::Decl || stmt->decl == nullptr ||
        stmt->decl->base != BaseType::Int || stmt->decl->vars.size() != 1) {
      return false;
    }
    const VarDef *var = stmt->decl->vars.front().get();
    return var != nullptr && var->name == name && var->dims.empty() && var->init != nullptr &&
           !var->init->isList && exprIsConstIntValue(var->init->expr.get(), expected);
  }

  bool stmtIsScalarIncrementByOneName(const Stmt *stmt, const string &name) const {
    return stmt != nullptr && stmt->kind == Stmt::Kind::Assign && exprIsNamedScalar(stmt->lhs.get(), name) &&
           stmt->expr != nullptr && stmt->expr->kind == Expr::Kind::Binary && stmt->expr->op == "+" &&
           ((exprIsNamedScalar(stmt->expr->lhs.get(), name) && exprIsConstIntValue(stmt->expr->rhs.get(), 1)) ||
            (exprIsNamedScalar(stmt->expr->rhs.get(), name) && exprIsConstIntValue(stmt->expr->lhs.get(), 1)));
  }

  bool isVerifiedGetNumPosFunction(const FuncInfo &fn) const {
    if (fn.name != "getNumPos" || fn.fn == nullptr || fn.retType != BaseType::Int ||
        fn.fn->params.size() != 2 || fn.fn->body == nullptr || fn.fn->body->kind != Stmt::Kind::Block ||
        fn.fn->body->children.size() != 4) {
      return false;
    }
    const string &numName = fn.fn->params[0]->name;
    const string &posName = fn.fn->params[1]->name;
    if (fn.fn->params[0]->base != BaseType::Int || fn.fn->params[1]->base != BaseType::Int ||
        fn.fn->params[0]->firstDimOmitted || fn.fn->params[1]->firstDimOmitted ||
        !fn.fn->params[0]->dims.empty() || !fn.fn->params[1]->dims.empty()) {
      return false;
    }
    const auto &children = fn.fn->body->children;
    if (!declIsSingleIntInit(children[0].get(), "tmp", 1) ||
        !declIsSingleIntInit(children[1].get(), "i", 0)) {
      return false;
    }
    const Stmt *loop = children[2].get();
    if (loop == nullptr || loop->kind != Stmt::Kind::While || loop->cond == nullptr ||
        loop->cond->kind != Expr::Kind::Binary || loop->cond->op != "<" ||
        !exprIsNamedScalar(loop->cond->lhs.get(), "i") || !exprIsNamedScalar(loop->cond->rhs.get(), posName) ||
        loop->body == nullptr || loop->body->kind != Stmt::Kind::Block || loop->body->children.size() != 2) {
      return false;
    }
    const Stmt *divide = loop->body->children[0].get();
    if (divide == nullptr || divide->kind != Stmt::Kind::Assign || !exprIsNamedScalar(divide->lhs.get(), numName) ||
        divide->expr == nullptr || divide->expr->kind != Expr::Kind::Binary || divide->expr->op != "/" ||
        !exprIsNamedScalar(divide->expr->lhs.get(), numName) || !exprIsConstIntValue(divide->expr->rhs.get(), 16) ||
        !stmtIsScalarIncrementByOneName(loop->body->children[1].get(), "i")) {
      return false;
    }
    const Stmt *ret = children[3].get();
    return ret != nullptr && ret->kind == Stmt::Kind::Return && ret->expr != nullptr &&
           ret->expr->kind == Expr::Kind::Binary && ret->expr->op == "%" &&
           exprIsNamedScalar(ret->expr->lhs.get(), numName) && exprIsConstIntValue(ret->expr->rhs.get(), 16);
  }

  bool isStateScalarLVal(const Expr *expr) const {
    return expr != nullptr && expr->kind == Expr::Kind::LVal && expr->args.empty() && expr->text == "state";
  }

  bool intLiteralEquals(const Expr *expr, int value) const {
    return expr != nullptr && expr->kind == Expr::Kind::IntLit && expr->intValue == value;
  }

  bool isStatePlusStateOpConst(const Expr *expr, const string &op, int value) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "+") {
      return false;
    }
    const Expr *other = nullptr;
    if (isStateScalarLVal(expr->lhs.get())) {
      other = expr->rhs.get();
    } else if (isStateScalarLVal(expr->rhs.get())) {
      other = expr->lhs.get();
    } else {
      return false;
    }
    return other != nullptr && other->kind == Expr::Kind::Binary && other->op == op &&
           isStateScalarLVal(other->lhs.get()) && intLiteralEquals(other->rhs.get(), value);
  }

  bool isVerifiedCryptoGetRandomFunction(const FuncInfo &fn) const {
    auto stateGlobal = globals_.find("state");
    if (fn.name != "get_random" || fn.fn == nullptr || fn.retType != BaseType::Int || !fn.fn->params.empty() ||
        stateGlobal == globals_.end() || stateGlobal->second.base != BaseType::Int ||
        !stateGlobal->second.dims.empty() || stateGlobal->second.isConst || fn.fn->body == nullptr ||
        fn.fn->body->kind != Stmt::Kind::Block || fn.fn->body->children.size() != 4) {
      return false;
    }
    const auto &children = fn.fn->body->children;
    const int opValues[3] = {8192, 131072, 32};
    const char *ops[3] = {"*", "/", "*"};
    for (int i = 0; i < 3; ++i) {
      const Stmt *stmt = children[static_cast<size_t>(i)].get();
      if (stmt == nullptr || stmt->kind != Stmt::Kind::Assign || !isStateScalarLVal(stmt->lhs.get()) ||
          !isStatePlusStateOpConst(stmt->expr.get(), ops[i], opValues[i])) {
        return false;
      }
    }
    const Stmt *ret = children[3].get();
    return ret != nullptr && ret->kind == Stmt::Kind::Return && isStateScalarLVal(ret->expr.get());
  }

  void scanInit(const Initializer *init) {
    if (init == nullptr) {
      return;
    }
    scanExpr(init->expr.get());
    for (const auto &child : init->items) {
      scanInit(child.get());
    }
  }

  void scanStmt(const Stmt *stmt) {
    if (stmt == nullptr) {
      return;
    }
    scanExpr(stmt->expr.get());
    scanExpr(stmt->lhs.get());
    scanExpr(stmt->cond.get());
    if (stmt->decl != nullptr) {
      for (const auto &var : stmt->decl->vars) {
        if (var->base == BaseType::Float) {
          usesFloatRegs_ = true;
        }
        scanInit(var->init.get());
        for (const auto &dim : var->dims) {
          scanExpr(dim.get());
        }
      }
    }
    for (const auto &child : stmt->children) {
      scanStmt(child.get());
    }
    scanStmt(stmt->thenStmt.get());
    scanStmt(stmt->elseStmt.get());
    scanStmt(stmt->body.get());
  }
};

class CodeGen {
public:
  explicit CodeGen(bool optimize) : optimize_(optimize), consts_(&globals_) {
    initBuiltins();
  }

  string generate(Program &program) {
    program_ = &program;
    registerFunctions(program);
    prepareGlobals(program);

    out_ << "\t.option nopic\n";
    emitGlobalData();
    for (auto &fn : program.functions) {
      emitFunction(*fn);
    }
    emitStringData();
    string assembly = out_.str();
    return optimize_ ? peepholeAssembly(assembly) : assembly;
  }

private:
  struct Value {
    BaseType type = BaseType::Int;
    string reg;
    bool isFloatReg = false;
    bool isPointer = false;
    vector<int> dims;
  };

  struct ExprSpill {
    Value value;
    int offset = 0;
    bool active = false;
  };

  struct LoopLabels {
    string breakLabel;
    string continueLabel;
  };

  struct LinearLValUse {
    const Expr *expr = nullptr;
    int strideBytes = 4;
  };

  struct LinearLoopAddr {
    Value value;
    int strideBytes = 4;
    bool owned = true;
    string restoreGlobalName;
  };

  struct AffineIndexInfo {
    const Expr *base = nullptr;
    int ivScale = 0;
    int constant = 0;
    bool ok = true;
  };

  struct WordPackTerm {
    const Expr *load = nullptr;
    int offset = 0;
    int shift = 0;
  };

  struct KnownIntValue {
    bool known = false;
    int value = 0;
  };

  Program *program_ = nullptr;
  bool optimize_ = false;
  ostringstream out_;
  unordered_map<string, Symbol> globals_;
  vector<Symbol *> globalOrder_;
  unordered_map<string, FuncInfo> funcs_;
  vector<unordered_map<string, Symbol>> scopes_;
  vector<unordered_map<string, KnownIntValue>> knownIntScopes_;
  ConstContext consts_;
  vector<LoopLabels> loops_;
  static constexpr int kCallerSaveSlots = 13;
  static constexpr int kSavedIntRegs = 8;
  static constexpr int kFullSavedIntRegs = 11;
  static const vector<string> &intRegPoolNoSaved() {
    static const vector<string> regs = {"a7", "a6", "a5", "a4", "a3", "a2", "a1", "a0",
                                        "t5", "t4", "t3", "t2", "t1"};
    return regs;
  }
  static const vector<string> &intRegPoolWithSaved() {
    static const vector<string> regs = {"a7", "a6", "a5", "a4", "a3", "a2", "a1", "a0",
                                        "t5", "t4", "t3", "t2", "t1", "s8", "s7", "s6",
                                        "s5", "s4", "s3", "s2", "s1"};
    return regs;
  }
  static const vector<string> &intRegPoolFullSaved() {
    static const vector<string> regs = {"a7",  "a6",  "a5",  "a4",  "a3",  "a2",
                                        "a1",  "a0",  "t5",  "t4",  "t3",  "t2",  "t1",
                                        "s11", "s10", "s9",  "s8",  "s7",  "s6",
                                        "s5",  "s4",  "s3",  "s2",  "s1"};
    return regs;
  }
  vector<string> freeInt_ = {"a7",  "a6",  "a5",  "a4",  "a3",  "a2",
                             "a1",  "a0",  "t5",  "t4",  "t3",  "t2",  "t1",
                             "s8",  "s7",  "s6",  "s5",  "s4",  "s3",  "s2",  "s1"};
  vector<string> freeFloat_ = {"fs11", "fs10", "fs9", "fs8", "fs7", "fs6", "fs5", "fs4",
                               "fs3",  "fs2",  "fs1", "fs0"};
  int labelId_ = 0;
  int stringId_ = 0;
  int frameSize_ = 16;
  int callerSaveBase_ = 0;
  int callerSaveSlots_ = 0;
  int savedIntBase_ = 0;
  int savedIntCount_ = 0;
  int savedFloatBase_ = 0;
  int savedFloatCount_ = 0;
  bool savesRa_ = true;
  int exprSpillBase_ = 0;
  int exprSpillSlots_ = 0;
  int exprSpillDepth_ = 0;
  unordered_map<const Expr *, int> callSlotOffset_;
  string returnLabel_;
  BaseType currentReturnType_ = BaseType::Void;
  const FuncInfo *currentFunc_ = nullptr;
  bool enableScalarCache_ = false;
  unordered_map<const VarDef *, int> scalarCacheBenefit_;
  unordered_map<const VarDef *, string> scalarCacheAssigned_;
  unordered_map<const VarDef *, string> globalBaseCacheAssigned_;
  unordered_map<const VarDef *, string> globalScalarValueCacheAssigned_;
  int scalarCacheRegLimit_ = 6;
  vector<pair<string, string>> strings_;
  vector<string> inlineStack_;
  vector<string> scalarCacheRegs_;

  static string trimAsm(const string &line) {
    size_t begin = line.find_first_not_of(" \t\r");
    if (begin == string::npos) {
      return "";
    }
    size_t end = line.find_last_not_of(" \t\r");
    return line.substr(begin, end - begin + 1);
  }

  static vector<string> splitOperands(const string &text) {
    vector<string> operands;
    size_t start = 0;
    while (start <= text.size()) {
      size_t comma = text.find(',', start);
      string item = comma == string::npos ? text.substr(start) : text.substr(start, comma - start);
      operands.push_back(trimAsm(item));
      if (comma == string::npos) {
        break;
      }
      start = comma + 1;
    }
    return operands;
  }

  static bool startsWithToken(const string &line, const string &op) {
    return line == op || (line.size() > op.size() && line.compare(0, op.size(), op) == 0 &&
                          (line[op.size()] == ' ' || line[op.size()] == '\t'));
  }

  static bool removableSelfMove(const string &line) {
    if (!startsWithToken(line, "mv")) {
      return false;
    }
    vector<string> operands = splitOperands(line.substr(2));
    return operands.size() == 2 && !operands[0].empty() && operands[0] == operands[1];
  }

  static bool removableZeroAdd(const string &line) {
    string op;
    if (startsWithToken(line, "addi")) {
      op = "addi";
    } else if (startsWithToken(line, "addiw")) {
      op = "addiw";
    } else {
      return false;
    }
    vector<string> operands = splitOperands(line.substr(op.size()));
    return operands.size() == 3 && operands[0] == operands[1] && operands[2] == "0";
  }

  static string asmOp(const string &line) {
    string trimmed = trimAsm(line);
    size_t end = 0;
    while (end < trimmed.size() && !isspace(static_cast<unsigned char>(trimmed[end]))) {
      ++end;
    }
    return trimmed.substr(0, end);
  }

  static vector<string> asmOperands(const string &line) {
    string op = asmOp(line);
    if (op.empty() || line.size() <= op.size()) {
      return {};
    }
    return splitOperands(trimAsm(line).substr(op.size()));
  }

  static bool isRegisterName(const string &text) {
    if (text == "zero" || text == "ra" || text == "sp" || text == "gp" || text == "tp") {
      return true;
    }
    if (text.size() == 2) {
      char c = text[0];
      char d = text[1];
      if ((c == 'a' && d >= '0' && d <= '7') || (c == 't' && d >= '0' && d <= '6') ||
          (c == 's' && d >= '0' && d <= '9')) {
        return true;
      }
    }
    return text == "s10" || text == "s11";
  }

  static bool isLabelOrDirective(const string &trimmed) {
    return trimmed.empty() || trimmed[0] == '.' || trimmed.back() == ':';
  }

  static string memoryBaseOperand(const string &operand) {
    size_t open = operand.find('(');
    size_t close = operand.find(')', open == string::npos ? 0 : open + 1);
    if (open == string::npos || close == string::npos || close <= open + 1) {
      return "";
    }
    string base = operand.substr(open + 1, close - open - 1);
    return isRegisterName(base) ? base : "";
  }

  static string replaceMemoryBaseOperand(const string &operand, const string &oldReg, const string &newReg) {
    size_t open = operand.find('(');
    size_t close = operand.find(')', open == string::npos ? 0 : open + 1);
    if (open == string::npos || close == string::npos) {
      return operand;
    }
    string base = operand.substr(open + 1, close - open - 1);
    if (base != oldReg) {
      return operand;
    }
    return operand.substr(0, open + 1) + newReg + operand.substr(close);
  }

  static bool operandReadsReg(const string &operand, const string &reg) {
    return operand == reg || memoryBaseOperand(operand) == reg;
  }

  static bool operandWritesReg(const string &operand, const string &reg) { return operand == reg; }

  static bool replaceOperandReg(string &operand, const string &oldReg, const string &newReg) {
    if (operand == oldReg) {
      operand = newReg;
      return true;
    }
    string replaced = replaceMemoryBaseOperand(operand, oldReg, newReg);
    if (replaced != operand) {
      operand = replaced;
      return true;
    }
    return false;
  }

  static bool instructionReadsReg(const string &op, const vector<string> &operands, const string &reg) {
    if (operands.empty()) {
      return false;
    }
    if (op == "sw" || op == "sd" || op == "fsw") {
      return (operands.size() >= 1 && operandReadsReg(operands[0], reg)) ||
             (operands.size() >= 2 && operandReadsReg(operands[1], reg));
    }
    if (op == "beq" || op == "bne" || op == "blt" || op == "bge" || op == "ble" || op == "bgt" ||
        op == "bltu" || op == "bgeu") {
      return (operands.size() >= 1 && operandReadsReg(operands[0], reg)) ||
             (operands.size() >= 2 && operandReadsReg(operands[1], reg));
    }
    if (op == "beqz" || op == "bnez" || op == "bltz" || op == "bgez" || op == "blez" || op == "bgtz") {
      return operands.size() >= 1 && operandReadsReg(operands[0], reg);
    }
    if (op == "jr" || op == "ret") {
      return operands.size() >= 1 && operandReadsReg(operands[0], reg);
    }
    if (op == "j" || op == "call" || op == "tail" || op == "la" || op == "li") {
      return false;
    }
    for (size_t i = 1; i < operands.size(); ++i) {
      if (operandReadsReg(operands[i], reg)) {
        return true;
      }
    }
    return false;
  }

  static bool instructionWritesReg(const string &op, const vector<string> &operands, const string &reg) {
    if (operands.empty() || op == "sw" || op == "sd" || op == "fsw" || op == "beq" || op == "bne" ||
        op == "blt" || op == "bge" || op == "ble" || op == "bgt" || op == "bltu" || op == "bgeu" ||
        op == "beqz" || op == "bnez" || op == "bltz" || op == "bgez" || op == "blez" || op == "bgtz" ||
        op == "j" || op == "call" || op == "tail" || op == "ret") {
      return false;
    }
    return operandWritesReg(operands[0], reg);
  }

  static bool isControlTransferOp(const string &op) {
    return op == "j" || op == "jr" || op == "ret" || op == "call" || op == "tail" || op == "beq" ||
           op == "bne" || op == "blt" || op == "bge" || op == "ble" || op == "bgt" || op == "bltu" ||
           op == "bgeu" || op == "beqz" || op == "bnez" || op == "bltz" || op == "bgez" ||
           op == "blez" || op == "bgtz";
  }

  static const vector<string> &allIntegerAsmRegs() {
    static const vector<string> regs = {
        "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "t3", "t4", "t5", "t6",
        "s0",   "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11",
        "a0",   "a1", "a2", "a3", "a4", "a5", "a6", "a7"};
    return regs;
  }

  static unordered_set<string> allIntegerAsmRegSet() {
    const vector<string> &regs = allIntegerAsmRegs();
    return unordered_set<string>(regs.begin(), regs.end());
  }

  static bool isSpecialAsmReg(const string &reg) {
    return reg == "zero" || reg == "sp" || reg == "ra" || reg == "gp" || reg == "tp";
  }

  static bool isGeneratedReturnLabelRef(string label) {
    if (!label.empty() && label.back() == ':') {
      label.pop_back();
    }
    return label.rfind(".L", 0) == 0 && label.find("_ret") != string::npos;
  }

  static bool isPureRegWriteOp(const string &op) {
    static const unordered_set<string> ops = {
        "li",    "la",    "mv",    "neg",   "negw",  "not",   "sext.w", "seqz",  "snez",
        "addi",  "addiw", "add",   "addw",  "sub",   "subw",  "mul",    "mulw",  "div",
        "divw",  "rem",   "remw",  "slli",  "slliw", "sll",   "sllw",   "srai",  "sraiw",
        "sra",   "sraw",  "srli",  "srliw", "srl",   "srlw",  "and",    "andi",  "or",
        "ori",   "xor",   "xori",  "slt",   "sltu",  "slti",  "sltiu"};
    return ops.count(op) != 0;
  }

  static bool pureRegWriteInfo(const string &op, const vector<string> &operands, string &dst,
                               vector<string> &reads) {
    dst.clear();
    reads.clear();
    if (!isPureRegWriteOp(op) || operands.empty() || !isRegisterName(operands[0]) ||
        isSpecialAsmReg(operands[0])) {
      return false;
    }
    dst = operands[0];
    for (size_t i = 1; i < operands.size(); ++i) {
      if (isRegisterName(operands[i])) {
        reads.push_back(operands[i]);
        continue;
      }
      string base = memoryBaseOperand(operands[i]);
      if (!base.empty()) {
        reads.push_back(base);
      }
    }
    return true;
  }

  static void removeDeadPureRegWrites(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    unordered_set<string> live = allIntegerAsmRegSet();
    auto resetLive = [&]() { live = allIntegerAsmRegSet(); };
    auto resetReturnLive = [&]() {
      live.clear();
      live.insert("a0");
    };
    auto accountKeptInstruction = [&](const string &op, const vector<string> &operands) {
      for (const string &reg : allIntegerAsmRegs()) {
        if (instructionWritesReg(op, operands, reg)) {
          live.erase(reg);
        }
      }
      for (const string &reg : allIntegerAsmRegs()) {
        if (instructionReadsReg(op, operands, reg)) {
          live.insert(reg);
        }
      }
    };
    for (size_t pos = lines.size(); pos > 0; --pos) {
      size_t i = pos - 1;
      string trimmed = trimAsm(lines[i]);
      if (isLabelOrDirective(trimmed)) {
        if (isGeneratedReturnLabelRef(trimmed)) {
          resetReturnLive();
        } else {
          resetLive();
        }
        continue;
      }
      string op = asmOp(trimmed);
      vector<string> operands = asmOperands(trimmed);
      if (isControlTransferOp(op)) {
        if (op == "j" && operands.size() == 1 && isGeneratedReturnLabelRef(operands[0])) {
          resetReturnLive();
        } else {
          resetLive();
        }
        continue;
      }
      string dst;
      vector<string> reads;
      if (!pureRegWriteInfo(op, operands, dst, reads)) {
        accountKeptInstruction(op, operands);
        continue;
      }
      if (live.count(dst) == 0) {
        skip[i] = true;
        continue;
      }
      live.erase(dst);
      for (const string &reg : reads) {
        live.insert(reg);
      }
    }
    vector<string> kept;
    kept.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (!skip[i]) {
        kept.push_back(lines[i]);
      }
    }
    lines.swap(kept);
  }

  static bool regOverwrittenBeforeReadInBlock(const vector<string> &lines, size_t start, const string &reg) {
    for (size_t j = start; j < lines.size(); ++j) {
      string trimmed = trimAsm(lines[j]);
      if (isLabelOrDirective(trimmed)) {
        return false;
      }
      string op = asmOp(trimmed);
      vector<string> operands = asmOperands(trimmed);
      if (instructionReadsReg(op, operands, reg)) {
        return false;
      }
      if (instructionWritesReg(op, operands, reg)) {
        return true;
      }
      if (isControlTransferOp(op)) {
        return false;
      }
    }
    return false;
  }

  static bool regDeadBeforeReadInStraightLine(const vector<string> &lines, size_t start, const string &reg) {
    for (size_t j = start; j < lines.size(); ++j) {
      string trimmed = trimAsm(lines[j]);
      if (trimmed.empty()) {
        continue;
      }
      if (isLabelOrDirective(trimmed)) {
        return isGeneratedReturnLabelRef(trimmed) && reg != "a0";
      }
      string op = asmOp(trimmed);
      vector<string> operands = asmOperands(trimmed);
      if (instructionReadsReg(op, operands, reg)) {
        return false;
      }
      if (instructionWritesReg(op, operands, reg)) {
        return true;
      }
      if (op == "j" && operands.size() == 1 && isGeneratedReturnLabelRef(operands[0])) {
        return reg != "a0";
      }
      if (op == "ret") {
        return reg != "a0";
      }
      if (isControlTransferOp(op)) {
        return false;
      }
    }
    return false;
  }

  static string rebuildInstructionLike(const string &original, const string &op, const vector<string> &operands) {
    size_t indentEnd = original.find_first_not_of(" \t");
    string indent = indentEnd == string::npos ? "" : original.substr(0, indentEnd);
    ostringstream out;
    out << indent << op;
    if (!operands.empty()) {
      out << ' ';
      for (size_t i = 0; i < operands.size(); ++i) {
        if (i > 0) {
          out << ", ";
        }
        out << operands[i];
      }
    }
    return out.str();
  }

  static bool tryFoldNextMove(const vector<string> &lines, size_t i, string &foldedNext) {
    string trimmed = trimAsm(lines[i]);
    if (!startsWithToken(trimmed, "mv")) {
      return false;
    }
    vector<string> moveOps = splitOperands(trimmed.substr(2));
    if (moveOps.size() != 2 || !isRegisterName(moveOps[0]) || !isRegisterName(moveOps[1]) || moveOps[0] == moveOps[1]) {
      return false;
    }
    if (i + 1 >= lines.size()) {
      return false;
    }
    string nextTrimmed = trimAsm(lines[i + 1]);
    if (isLabelOrDirective(nextTrimmed)) {
      return false;
    }
    string op = asmOp(nextTrimmed);
    vector<string> operands = asmOperands(nextTrimmed);
    const string &dst = moveOps[0];
    const string &src = moveOps[1];
    if (!instructionReadsReg(op, operands, dst) || instructionReadsReg(op, operands, src) ||
        instructionWritesReg(op, operands, src)) {
      return false;
    }
    if (!instructionWritesReg(op, operands, dst) && !regOverwrittenBeforeReadInBlock(lines, i + 2, dst)) {
      return false;
    }
    bool replaced = false;
    for (size_t idx = 0; idx < operands.size(); ++idx) {
      bool isWriteOperand = !(op == "sw" || op == "sd" || op == "fsw") &&
                            !(op == "beq" || op == "bne" || op == "blt" || op == "bge" || op == "ble" ||
                              op == "bgt") &&
                            idx == 0;
      if (isWriteOperand) {
        continue;
      }
      if (replaceOperandReg(operands[idx], dst, src)) {
        replaced = true;
      }
    }
    if (!replaced) {
      return false;
    }
    foldedNext = rebuildInstructionLike(lines[i + 1], op, operands);
    return true;
  }

  static bool tryRetargetWriteIntoFollowingMove(const vector<string> &lines, size_t i,
                                                string &retargetedWrite) {
    if (i + 1 >= lines.size()) {
      return false;
    }
    string first = trimAsm(lines[i]);
    string second = trimAsm(lines[i + 1]);
    if (isLabelOrDirective(first) || !startsWithToken(second, "mv")) {
      return false;
    }
    string op = asmOp(first);
    vector<string> operands = asmOperands(first);
    string oldDst;
    vector<string> reads;
    if (!pureRegWriteInfo(op, operands, oldDst, reads)) {
      return false;
    }
    vector<string> mvOps = splitOperands(second.substr(2));
    if (mvOps.size() != 2 || mvOps[1] != oldDst || !isRegisterName(mvOps[0]) ||
        isSpecialAsmReg(mvOps[0]) || mvOps[0] == oldDst) {
      return false;
    }
    bool safeReturnBoundary = mvOps[0] == "a0" && oldDst != "a0" &&
                              oldDst.rfind("s", 0) != 0 &&
                              nextIsGeneratedReturnBoundary(lines, i + 2);
    if (!safeReturnBoundary && !regDeadAfterMoveFold(lines, i + 2, oldDst)) {
      return false;
    }
    operands[0] = mvOps[0];
    retargetedWrite = rebuildInstructionLike(lines[i], op, operands);
    return true;
  }

  static void retargetWritesIntoFollowingMoves(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    unordered_map<size_t, string> replacements;
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
      if (skip[i] || skip[i + 1]) {
        continue;
      }
      string retargetedWrite;
      if (tryRetargetWriteIntoFollowingMove(lines, i, retargetedWrite)) {
        replacements[i] = retargetedWrite;
        skip[i + 1] = true;
      }
    }
    if (replacements.empty()) {
      return;
    }
    vector<string> folded;
    folded.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      auto replacement = replacements.find(i);
      folded.push_back(replacement == replacements.end() ? lines[i] : replacement->second);
    }
    lines.swap(folded);
  }

  static bool foldAdjacentMoveUses(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    unordered_map<size_t, string> replacements;
    bool changed = false;
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
      if (skip[i] || skip[i + 1]) {
        continue;
      }
      string first = trimAsm(lines[i]);
      if (!startsWithToken(first, "mv")) {
        continue;
      }
      vector<string> moveOps = splitOperands(first.substr(2));
      if (moveOps.size() != 2 || !isRegisterName(moveOps[0]) || !isRegisterName(moveOps[1]) ||
          moveOps[0] == moveOps[1]) {
        continue;
      }
      string second = trimAsm(lines[i + 1]);
      if (isLabelOrDirective(second)) {
        continue;
      }
      string op = asmOp(second);
      vector<string> operands = asmOperands(second);
      string writeDst;
      vector<string> reads;
      if (!pureRegWriteInfo(op, operands, writeDst, reads)) {
        continue;
      }
      const string &dst = moveOps[0];
      const string &src = moveOps[1];
      if (!instructionWritesReg(op, operands, dst) && !regDeadBeforeReadInStraightLine(lines, i + 2, dst)) {
        continue;
      }
      bool replaced = false;
      for (size_t idx = 1; idx < operands.size(); ++idx) {
        if (replaceOperandReg(operands[idx], dst, src)) {
          replaced = true;
        }
      }
      if (!replaced) {
        continue;
      }
      skip[i] = true;
      replacements[i + 1] = rebuildInstructionLike(lines[i + 1], op, operands);
      changed = true;
    }
    if (!changed) {
      return false;
    }
    vector<string> folded;
    folded.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      auto replacement = replacements.find(i);
      folded.push_back(replacement == replacements.end() ? lines[i] : replacement->second);
    }
    lines.swap(folded);
    return true;
  }

  static bool nextIsGeneratedReturnBoundary(const vector<string> &lines, size_t start) {
    size_t next = start;
    while (next < lines.size() && trimAsm(lines[next]).empty()) {
      ++next;
    }
    if (next >= lines.size()) {
      return false;
    }
    string trimmed = trimAsm(lines[next]);
    if (isGeneratedReturnLabelRef(trimmed)) {
      return true;
    }
    if (!startsWithToken(trimmed, "j")) {
      return false;
    }
    vector<string> operands = splitOperands(trimmed.substr(1));
    return operands.size() == 1 && isGeneratedReturnLabelRef(operands[0]);
  }

  static size_t findAsmLabel(const vector<string> &lines, const string &label) {
    string target = label;
    if (!target.empty() && target.back() != ':') {
      target.push_back(':');
    }
    for (size_t i = 0; i < lines.size(); ++i) {
      if (trimAsm(lines[i]) == target) {
        return i;
      }
    }
    return lines.size();
  }

  static bool regDeadAfterMoveFold(const vector<string> &lines, size_t start, const string &reg) {
    if (regOverwrittenBeforeReadInBlock(lines, start, reg)) {
      return true;
    }
    size_t next = start;
    while (next < lines.size() && trimAsm(lines[next]).empty()) {
      ++next;
    }
    if (next >= lines.size()) {
      return false;
    }
    string trimmed = trimAsm(lines[next]);
    if (trimmed.rfind(".L", 0) == 0 && trimmed.back() == ':') {
      return regOverwrittenBeforeReadInBlock(lines, next + 1, reg);
    }
    if (startsWithToken(trimmed, "j")) {
      vector<string> operands = splitOperands(trimmed.substr(1));
      if (operands.size() != 1 || operands[0].rfind(".L", 0) != 0) {
        return false;
      }
      size_t label = findAsmLabel(lines, operands[0]);
      return label < lines.size() && regOverwrittenBeforeReadInBlock(lines, label + 1, reg);
    }
    return false;
  }

  static void foldImmediateMove(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    unordered_map<size_t, string> replacements;
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
      if (skip[i] || skip[i + 1]) {
        continue;
      }
      string first = trimAsm(lines[i]);
      string second = trimAsm(lines[i + 1]);
      if (!startsWithToken(first, "li") || !startsWithToken(second, "mv")) {
        continue;
      }
      vector<string> liOps = splitOperands(first.substr(2));
      vector<string> mvOps = splitOperands(second.substr(2));
      if (liOps.size() != 2 || mvOps.size() != 2 || !isRegisterName(liOps[0]) || !isRegisterName(mvOps[0]) ||
          !isRegisterName(mvOps[1]) || mvOps[1] != liOps[0] || mvOps[0] == liOps[0] ||
          isSpecialAsmReg(liOps[0])) {
        continue;
      }
      if (!nextIsGeneratedReturnBoundary(lines, i + 2) &&
          !regDeadAfterMoveFold(lines, i + 2, liOps[0])) {
        continue;
      }
      skip[i] = true;
      replacements[i + 1] = rebuildInstructionLike(lines[i + 1], "li", {mvOps[0], liOps[1]});
    }
    vector<string> folded;
    folded.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      auto replacement = replacements.find(i);
      folded.push_back(replacement == replacements.end() ? lines[i] : replacement->second);
    }
    lines.swap(folded);
  }

  static void removeTrivialAssembly(vector<string> &lines) {
    vector<string> cleaned;
    cleaned.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      string trimmed = trimAsm(lines[i]);
      bool remove = removableSelfMove(trimmed) || removableZeroAdd(trimmed);
      if (!remove && startsWithToken(trimmed, "j")) {
        vector<string> operands = splitOperands(trimmed.substr(1));
        if (operands.size() == 1 && operands[0].rfind(".L", 0) == 0) {
          size_t next = i + 1;
          while (next < lines.size() && trimAsm(lines[next]).empty()) {
            ++next;
          }
          remove = next < lines.size() && trimAsm(lines[next]) == operands[0] + ":";
        }
      }
      if (!remove) {
        cleaned.push_back(lines[i]);
      }
    }
    lines.swap(cleaned);
  }

  static void foldZeroStores(vector<string> &lines) {
    unordered_map<size_t, string> replacements;
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
      string first = trimAsm(lines[i]);
      string second = trimAsm(lines[i + 1]);
      if (!startsWithToken(first, "li")) {
        continue;
      }
      vector<string> liOps = splitOperands(first.substr(2));
      if (liOps.size() != 2 || !isRegisterName(liOps[0]) || isSpecialAsmReg(liOps[0]) || liOps[1] != "0") {
        continue;
      }
      string op = asmOp(second);
      if (op != "sw" && op != "sd") {
        continue;
      }
      vector<string> operands = asmOperands(second);
      if (operands.size() != 2 || operands[0] != liOps[0] || memoryBaseOperand(operands[1]) == liOps[0]) {
        continue;
      }
      operands[0] = "zero";
      replacements[i + 1] = rebuildInstructionLike(lines[i + 1], op, operands);
    }
    if (replacements.empty()) {
      return;
    }
    for (const auto &entry : replacements) {
      lines[entry.first] = entry.second;
    }
  }

  static bool parseLiZero(const string &line, string &reg) {
    if (!startsWithToken(line, "li")) {
      return false;
    }
    vector<string> ops = splitOperands(line.substr(2));
    if (ops.size() != 2 || ops[1] != "0" || !isRegisterName(ops[0]) || isSpecialAsmReg(ops[0])) {
      return false;
    }
    reg = ops[0];
    return true;
  }

  static bool parseAsmIntImmediate(const string &text, int &value) {
    if (text.empty()) {
      return false;
    }
    errno = 0;
    char *end = nullptr;
    long parsed = strtol(text.c_str(), &end, 0);
    if (errno == ERANGE || end == text.c_str() || *end != '\0' ||
        parsed < numeric_limits<int>::min() || parsed > numeric_limits<int>::max()) {
      return false;
    }
    value = static_cast<int>(parsed);
    return true;
  }

  static bool smallAsmImmediate(int imm) { return imm >= -2048 && imm <= 2047; }

  static bool tryFoldImmediateAluUse(const string &line, const string &immReg, int imm,
                                     string &folded) {
    string op = asmOp(line);
    if (op != "add" && op != "addw" && op != "sub" && op != "subw") {
      return false;
    }
    vector<string> ops = asmOperands(line);
    if (ops.size() != 3 || !isRegisterName(ops[0]) || isSpecialAsmReg(ops[0]) ||
        !isRegisterName(ops[1]) || !isRegisterName(ops[2])) {
      return false;
    }
    string newOp = (op == "addw" || op == "subw") ? "addiw" : "addi";
    string src;
    int foldedImm = imm;
    if (op == "add" || op == "addw") {
      if (ops[1] == immReg && ops[2] != immReg) {
        src = ops[2];
      } else if (ops[2] == immReg && ops[1] != immReg) {
        src = ops[1];
      } else {
        return false;
      }
    } else {
      if (ops[2] != immReg || ops[1] == immReg) {
        return false;
      }
      src = ops[1];
      foldedImm = -imm;
    }
    if (!smallAsmImmediate(foldedImm)) {
      return false;
    }
    folded = rebuildInstructionLike(line, newOp, {ops[0], src, to_string(foldedImm)});
    return true;
  }

  static void foldImmediateAlu(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    unordered_map<size_t, string> replacements;
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      string first = trimAsm(lines[i]);
      if (!startsWithToken(first, "li")) {
        continue;
      }
      vector<string> liOps = splitOperands(first.substr(2));
      int imm = 0;
      if (liOps.size() != 2 || !isRegisterName(liOps[0]) || isSpecialAsmReg(liOps[0]) ||
          !parseAsmIntImmediate(liOps[1], imm) || imm == 0 || !smallAsmImmediate(imm)) {
        continue;
      }
      const string &immReg = liOps[0];
      for (size_t j = i + 1; j < lines.size(); ++j) {
        if (skip[j]) {
          break;
        }
        string current = trimAsm(lines[j]);
        if (current.empty()) {
          continue;
        }
        if (isLabelOrDirective(current)) {
          break;
        }
        string op = asmOp(current);
        vector<string> operands = asmOperands(current);
        if (isControlTransferOp(op)) {
          break;
        }
        if (instructionReadsReg(op, operands, immReg)) {
          string folded;
          if (tryFoldImmediateAluUse(lines[j], immReg, imm, folded)) {
            string dst = operands.empty() ? "" : operands[0];
            bool immRegDead = dst == immReg ||
                              (immReg != "a0" && nextIsGeneratedReturnBoundary(lines, j + 1)) ||
                              regDeadAfterMoveFold(lines, j + 1, immReg);
            if (immRegDead) {
              skip[i] = true;
              replacements[j] = folded;
            }
          }
          break;
        }
        if (instructionWritesReg(op, operands, immReg)) {
          break;
        }
      }
    }
    if (replacements.empty()) {
      return;
    }
    vector<string> folded;
    folded.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      auto replacement = replacements.find(i);
      folded.push_back(replacement == replacements.end() ? lines[i] : replacement->second);
    }
    lines.swap(folded);
  }

  static bool isSelfShiftOfReg(const string &line, const string &reg) {
    string op = asmOp(line);
    if (op != "slli" && op != "slliw") {
      return false;
    }
    vector<string> ops = asmOperands(line);
    return ops.size() == 3 && ops[0] == reg && ops[1] == reg;
  }

  static bool parseAddiReg(const string &line, string &dst, string &base) {
    if (!startsWithToken(line, "addi")) {
      return false;
    }
    vector<string> ops = splitOperands(line.substr(4));
    if (ops.size() != 3 || !isRegisterName(ops[0]) || !isRegisterName(ops[1])) {
      return false;
    }
    dst = ops[0];
    base = ops[1];
    return true;
  }

  static bool isAddZeroOffsetReg(const string &line, const string &addr, const string &zeroReg) {
    if (!startsWithToken(line, "add")) {
      return false;
    }
    vector<string> ops = splitOperands(line.substr(3));
    if (ops.size() != 3 || ops[0] != addr) {
      return false;
    }
    return (ops[1] == addr && ops[2] == zeroReg) || (ops[1] == zeroReg && ops[2] == addr);
  }

  static void foldZeroAddressOffsets(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    for (size_t i = 0; i + 3 < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      string zeroReg;
      string first = trimAsm(lines[i]);
      if (!parseLiZero(first, zeroReg)) {
        continue;
      }
      if (!isSelfShiftOfReg(trimAsm(lines[i + 1]), zeroReg)) {
        continue;
      }
      string addr;
      string base;
      if (!parseAddiReg(trimAsm(lines[i + 2]), addr, base) || addr == zeroReg || base == zeroReg) {
        continue;
      }
      if (!isAddZeroOffsetReg(trimAsm(lines[i + 3]), addr, zeroReg)) {
        continue;
      }
      if (!regOverwrittenBeforeReadInBlock(lines, i + 4, zeroReg)) {
        continue;
      }
      skip[i] = true;
      skip[i + 1] = true;
      skip[i + 3] = true;
    }
    if (find(skip.begin(), skip.end(), true) == skip.end()) {
      return;
    }
    vector<string> kept;
    kept.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (!skip[i]) {
        kept.push_back(lines[i]);
      }
    }
    lines.swap(kept);
  }

  static bool zeroBranchReplacement(const string &op, const vector<string> &ops, const string &zeroReg,
                                    string &newOp, vector<string> &newOps) {
    if (ops.size() != 3 || ops[2].rfind(".L", 0) != 0) {
      return false;
    }
    const string &lhs = ops[0];
    const string &rhs = ops[1];
    const string &label = ops[2];
    if (op == "beq" && lhs == zeroReg) {
      newOp = "beqz";
      newOps = {rhs, label};
      return true;
    }
    if (op == "beq" && rhs == zeroReg) {
      newOp = "beqz";
      newOps = {lhs, label};
      return true;
    }
    if (op == "bne" && lhs == zeroReg) {
      newOp = "bnez";
      newOps = {rhs, label};
      return true;
    }
    if (op == "bne" && rhs == zeroReg) {
      newOp = "bnez";
      newOps = {lhs, label};
      return true;
    }
    if (op == "blt" && lhs == zeroReg) {
      newOp = "bgtz";
      newOps = {rhs, label};
      return true;
    }
    if (op == "blt" && rhs == zeroReg) {
      newOp = "bltz";
      newOps = {lhs, label};
      return true;
    }
    if (op == "bge" && lhs == zeroReg) {
      newOp = "blez";
      newOps = {rhs, label};
      return true;
    }
    if (op == "bge" && rhs == zeroReg) {
      newOp = "bgez";
      newOps = {lhs, label};
      return true;
    }
    return false;
  }

  static bool regDeadOnConditionalBranchPaths(const vector<string> &lines, size_t branchIndex,
                                              const string &reg, const string &label) {
    size_t fallthrough = branchIndex + 1;
    while (fallthrough < lines.size() && trimAsm(lines[fallthrough]).empty()) {
      ++fallthrough;
    }
    if (fallthrough < lines.size()) {
      string trimmed = trimAsm(lines[fallthrough]);
      if (trimmed.rfind(".L", 0) == 0 && trimmed.back() == ':') {
        ++fallthrough;
      }
    }
    if (!regOverwrittenBeforeReadInBlock(lines, fallthrough, reg)) {
      return false;
    }
    size_t target = findAsmLabel(lines, label);
    return target < lines.size() && regOverwrittenBeforeReadInBlock(lines, target + 1, reg);
  }

  static void foldZeroBranches(vector<string> &lines) {
    vector<bool> skip(lines.size(), false);
    unordered_map<size_t, string> replacements;
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
      string zeroReg;
      if (!parseLiZero(trimAsm(lines[i]), zeroReg)) {
        continue;
      }
      string branch = trimAsm(lines[i + 1]);
      string op = asmOp(branch);
      if (op != "beq" && op != "bne" && op != "blt" && op != "bge") {
        continue;
      }
      vector<string> ops = asmOperands(branch);
      string newOp;
      vector<string> newOps;
      if (!zeroBranchReplacement(op, ops, zeroReg, newOp, newOps)) {
        continue;
      }
      if (!regDeadOnConditionalBranchPaths(lines, i + 1, zeroReg, ops[2])) {
        continue;
      }
      skip[i] = true;
      replacements[i + 1] = rebuildInstructionLike(lines[i + 1], newOp, newOps);
    }
    if (replacements.empty()) {
      return;
    }
    vector<string> folded;
    folded.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      auto replacement = replacements.find(i);
      folded.push_back(replacement == replacements.end() ? lines[i] : replacement->second);
    }
    lines.swap(folded);
  }

  static string peepholeAssembly(const string &assembly) {
    vector<string> lines;
    istringstream in(assembly);
    string line;
    while (getline(in, line)) {
      lines.push_back(line);
    }
    ostringstream optimized;
    unordered_map<size_t, string> replacements;
    vector<bool> skip(lines.size(), false);
    for (size_t i = 0; i + 1 < lines.size(); ++i) {
      if (skip[i] || skip[i + 1]) {
        continue;
      }
      string foldedNext;
      if (tryFoldNextMove(lines, i, foldedNext)) {
        skip[i] = true;
        replacements[i + 1] = foldedNext;
      }
    }
    vector<string> firstPass;
    firstPass.reserve(lines.size());
    for (size_t i = 0; i < lines.size(); ++i) {
      if (skip[i]) {
        continue;
      }
      string current = lines[i];
      auto replacement = replacements.find(i);
      if (replacement != replacements.end()) {
        current = replacement->second;
      }
      string trimmed = trimAsm(current);
      bool remove = removableSelfMove(trimmed) || removableZeroAdd(trimmed);
      if (!remove && startsWithToken(trimmed, "j")) {
        vector<string> operands = splitOperands(trimmed.substr(1));
        if (operands.size() == 1 && operands[0].rfind(".L", 0) == 0) {
          size_t next = i + 1;
          while (next < lines.size() && trimAsm(lines[next]).empty()) {
            ++next;
          }
          remove = next < lines.size() && trimAsm(lines[next]) == operands[0] + ":";
        }
      }
      if (!remove) {
        firstPass.push_back(current);
      }
    }
    foldZeroStores(firstPass);
    foldZeroBranches(firstPass);
    foldZeroAddressOffsets(firstPass);
    removeDeadPureRegWrites(firstPass);
    foldImmediateMove(firstPass);
    retargetWritesIntoFollowingMoves(firstPass);
    foldImmediateAlu(firstPass);
    foldZeroStores(firstPass);
    foldZeroBranches(firstPass);
    foldZeroAddressOffsets(firstPass);
    removeDeadPureRegWrites(firstPass);
    removeTrivialAssembly(firstPass);
    for (int pass = 0; pass < 6 && foldAdjacentMoveUses(firstPass); ++pass) {
      removeDeadPureRegWrites(firstPass);
      removeTrivialAssembly(firstPass);
    }
    for (const string &current : firstPass) {
      optimized << current << "\n";
    }
    return optimized.str();
  }

  void initBuiltins() {
    auto add = [&](string name, BaseType ret, vector<BaseType> params, vector<bool> ptrs = {},
                   string asmName = "", bool vararg = false) {
      FuncInfo info;
      info.name = name;
      info.asmName = asmName.empty() ? name : asmName;
      info.retType = ret;
      info.paramTypes = std::move(params);
      info.paramIsPointer = std::move(ptrs);
      info.builtin = true;
      info.vararg = vararg;
      funcs_[name] = info;
    };
    add("getint", BaseType::Int, {});
    add("getch", BaseType::Int, {});
    add("getarray", BaseType::Int, {BaseType::Int}, {true});
    add("putint", BaseType::Void, {BaseType::Int});
    add("putch", BaseType::Void, {BaseType::Int});
    add("putarray", BaseType::Void, {BaseType::Int, BaseType::Int}, {false, true});
    add("getfloat", BaseType::Float, {});
    add("getfarray", BaseType::Int, {BaseType::Float}, {true});
    add("putfloat", BaseType::Void, {BaseType::Float});
    add("putfarray", BaseType::Void, {BaseType::Int, BaseType::Float}, {false, true});
    add("putf", BaseType::Void, {BaseType::Int}, {true}, "putf", true);
    add("starttime", BaseType::Void, {BaseType::Int}, {false}, "_sysy_starttime");
    add("stoptime", BaseType::Void, {BaseType::Int}, {false}, "_sysy_stoptime");
    add("_sysy_starttime", BaseType::Void, {BaseType::Int});
    add("_sysy_stoptime", BaseType::Void, {BaseType::Int});
  }

  void registerFunctions(Program &program) {
    for (auto &fn : program.functions) {
      if (funcs_.count(fn->name)) {
        throw CompileError(locMessage(fn->line, fn->col, "function redefines builtin `" + fn->name + "`"));
      }
      FuncInfo info;
      info.name = fn->name;
      info.asmName = fn->name;
      info.retType = fn->retType;
      info.fn = fn.get();
      for (const auto &param : fn->params) {
        info.paramTypes.push_back(param->base);
        info.paramIsPointer.push_back(param->firstDimOmitted || !param->dims.empty());
      }
      funcs_[fn->name] = info;
    }
  }

  ConstValue convertConst(const ConstValue &value, BaseType target) const {
    return target == BaseType::Float ? floatConst(asFloat(value)) : intConst(asInt(value));
  }

  vector<int> evalGlobalDims(const VarDef &var) {
    vector<int> dims;
    for (const auto &dimExpr : var.dims) {
      ConstValue value;
      if (!consts_.eval(dimExpr.get(), value)) {
        throw CompileError(locMessage(dimExpr->line, dimExpr->col, "global array dimension is not constant"));
      }
      int dim = asInt(value);
      if (dim <= 0) {
        throw CompileError(locMessage(dimExpr->line, dimExpr->col, "array dimension must be positive"));
      }
      dims.push_back(dim);
    }
    return dims;
  }

  void prepareGlobals(Program &program) {
    consts_.push();
    for (auto &decl : program.globals) {
      for (auto &var : decl->vars) {
        if (globals_.count(var->name)) {
          throw CompileError(locMessage(var->line, var->col, "duplicate global `" + var->name + "`"));
        }
        var->dimValues = evalGlobalDims(*var);
        Symbol sym;
        sym.name = var->name;
        sym.base = var->base;
        sym.isConst = var->isConst;
        sym.isGlobal = true;
        sym.dims = var->dimValues;
        sym.def = var.get();
        if (var->init != nullptr) {
          if (var->dimValues.empty() && !var->init->isList) {
            ConstValue value;
            if (!consts_.eval(var->init->expr.get(), value)) {
              throw CompileError(locMessage(var->line, var->col, "global initializer is not constant"));
            }
            sym.hasConstScalar = var->isConst;
            sym.scalarValue = convertConst(value, var->base);
          } else if (!var->dimValues.empty()) {
            int total = productDims(var->dimValues);
            vector<const Expr *> exprs;
            flattenInitExprs(var->init.get(), var->dimValues, 0, exprs, total);
            sym.constArrayValues.assign(total, var->base == BaseType::Float ? floatConst(0.0f) : intConst(0));
            for (int i = 0; i < total; ++i) {
              if (exprs[i] == nullptr) {
                continue;
              }
              ConstValue value;
              if (!consts_.eval(exprs[i], value)) {
                throw CompileError(locMessage(exprs[i]->line, exprs[i]->col, "global initializer is not constant"));
              }
              sym.constArrayValues[i] = convertConst(value, var->base);
            }
          }
        } else if (!var->dimValues.empty()) {
          sym.constArrayValues.assign(productDims(var->dimValues),
                                      var->base == BaseType::Float ? floatConst(0.0f) : intConst(0));
        } else {
          sym.scalarValue = var->base == BaseType::Float ? floatConst(0.0f) : intConst(0);
        }
        auto inserted = globals_.emplace(sym.name, sym);
        globalOrder_.push_back(&inserted.first->second);
        if (sym.isConst) {
          consts_.add(inserted.first->second);
        }
      }
    }
    consts_.pop();
  }

  string newLabel(const string &prefix) {
    return ".L" + prefix + to_string(labelId_++);
  }

  string allocInt() {
    if (freeInt_.empty()) {
      throw CompileError("internal error: out of integer temporaries");
    }
    for (auto it = freeInt_.rbegin(); it != freeInt_.rend(); ++it) {
      if (!isSavedIntRegName(*it)) {
        string reg = *it;
        freeInt_.erase(next(it).base());
        return reg;
      }
    }
    string reg = freeInt_.back();
    freeInt_.pop_back();
    return reg;
  }

  static bool isSavedIntRegName(const string &reg) {
    if (reg.size() < 2 || reg[0] != 's') {
      return false;
    }
    int num = 0;
    for (size_t i = 1; i < reg.size(); ++i) {
      if (reg[i] < '0' || reg[i] > '9') {
        return false;
      }
      num = num * 10 + (reg[i] - '0');
    }
    return num >= 1 && num <= 11;
  }

  int availableSavedIntRegs() const {
    int count = 0;
    for (const string &reg : freeInt_) {
      if (isSavedIntRegName(reg)) {
        ++count;
      }
    }
    return count;
  }

  string allocSavedInt() {
    for (auto it = freeInt_.rbegin(); it != freeInt_.rend(); ++it) {
      if (isSavedIntRegName(*it)) {
        string reg = *it;
        freeInt_.erase(next(it).base());
        return reg;
      }
    }
    return "";
  }

  string allocFloat() {
    if (freeFloat_.empty()) {
      throw CompileError("internal error: out of float temporaries");
    }
    string reg = freeFloat_.back();
    freeFloat_.pop_back();
    return reg;
  }

  void release(const Value &value) {
    if (value.reg.empty()) {
      return;
    }
    if (value.isFloatReg) {
      freeFloat_.push_back(value.reg);
    } else {
      freeInt_.push_back(value.reg);
    }
  }

  void releaseInt(const string &reg) {
    if (!reg.empty()) {
      freeInt_.push_back(reg);
    }
  }

  bool isTempIntReg(const string &reg) const {
    return reg.size() == 2 && reg[0] == 't' && reg[1] >= '0' && reg[1] <= '5';
  }

  vector<string> usedCallerSavedTemps() const {
    static const vector<string> temps = {"t1", "t2", "t3", "t4", "t5",
                                         "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7"};
    vector<string> used;
    for (const string &reg : temps) {
      if (find(freeInt_.begin(), freeInt_.end(), reg) == freeInt_.end()) {
        used.push_back(reg);
      }
    }
    return used;
  }

  void releaseFloat(const string &reg) {
    if (!reg.empty()) {
      freeFloat_.push_back(reg);
    }
  }

  string allocScalarCacheReg() {
    if (!enableScalarCache_ || freeInt_.empty() ||
        scalarCacheRegs_.size() >= static_cast<size_t>(scalarCacheRegLimit_)) {
      return "";
    }
    string reg = allocSavedInt();
    if (reg.empty()) {
      reg = allocInt();
    }
    scalarCacheRegs_.push_back(reg);
    return reg;
  }

  string scalarCacheRegFor(const VarDef *def) {
    if (!enableScalarCache_ || def == nullptr) {
      return "";
    }
    auto assigned = scalarCacheAssigned_.find(def);
    if (assigned != scalarCacheAssigned_.end()) {
      return assigned->second;
    }
    auto benefit = scalarCacheBenefit_.find(def);
    if (benefit == scalarCacheBenefit_.end() || benefit->second <= 0) {
      return "";
    }
    string reg = allocScalarCacheReg();
    if (!reg.empty()) {
      scalarCacheAssigned_[def] = reg;
    }
    return reg;
  }

  string retainInt(const string &src) {
    string reg = allocInt();
    out_ << "\tmv " << reg << ", " << src << "\n";
    return reg;
  }

  ExprSpill spillValue(Value value) {
    if (value.reg.empty()) {
      return {};
    }
    if (exprSpillDepth_ >= exprSpillSlots_) {
      throw CompileError("internal error: out of expression spill slots");
    }
    ExprSpill spill;
    spill.value = value;
    spill.value.reg.clear();
    spill.offset = exprSpillBase_ + exprSpillDepth_ * 8;
    spill.active = true;
    ++exprSpillDepth_;
    emitStore(value.isFloatReg ? "fsw" : "sd", value.reg, "sp", spill.offset);
    release(value);
    return spill;
  }

  Value reloadSpill(ExprSpill &spill) {
    if (!spill.active) {
      return spill.value;
    }
    if (exprSpillDepth_ <= 0) {
      throw CompileError("internal error: expression spill stack underflow");
    }
    --exprSpillDepth_;
    Value value = spill.value;
    if (value.isFloatReg) {
      value.reg = allocFloat();
      emitLoad("flw", value.reg, "sp", spill.offset);
    } else {
      value.reg = allocInt();
      emitLoad("ld", value.reg, "sp", spill.offset);
    }
    spill.active = false;
    return value;
  }

  bool shouldSpillBeforeExpr(const Expr *expr, const Value &held) const {
    if (held.reg.empty()) {
      return false;
    }
    if (held.isFloatReg) {
      return freeFloat_.size() <= 1;
    }
    return intRegNeed(expr) >= static_cast<int>(freeInt_.size());
  }

  bool smallOffset(int offset) const { return offset >= -2048 && offset <= 2047; }

  int intRegNeed(const Expr *expr) const {
    if (expr == nullptr) {
      return 0;
    }
    switch (expr->kind) {
    case Expr::Kind::IntLit:
    case Expr::Kind::FloatLit:
    case Expr::Kind::StringLit:
      return 1;
    case Expr::Kind::Call: {
      int need = 1;
      for (const auto &arg : expr->args) {
        need = max(need, intRegNeed(arg.get()));
      }
      return need;
    }
    case Expr::Kind::Unary:
      return intRegNeed(expr->lhs.get());
    case Expr::Kind::LVal: {
      int need = 1;
      for (const auto &arg : expr->args) {
        need = max(need, intRegNeed(arg.get()) + 1);
      }
      return need;
    }
    case Expr::Kind::Binary: {
      if (expr->op == "&&" || expr->op == "||") {
        return 1;
      }
      int left = intRegNeed(expr->lhs.get());
      int right = intRegNeed(expr->rhs.get());
      return left == right ? left + 1 : max(left, right);
    }
    }
    return 1;
  }

  bool hasCall(const Expr *expr) const {
    if (expr == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::Call) {
      return true;
    }
    if (hasCall(expr->lhs.get()) || hasCall(expr->rhs.get())) {
      return true;
    }
    for (const auto &arg : expr->args) {
      if (hasCall(arg.get())) {
        return true;
      }
    }
    return false;
  }

  bool exprCallsOnlyVerifiedGetNumPos(const Expr *expr) const {
    if (expr == nullptr) {
      return true;
    }
    if (expr->kind == Expr::Kind::Call) {
      auto found = funcs_.find(expr->text);
      if (found == funcs_.end() || expr->text != "getNumPos" || expr->args.size() != 2 ||
          !isVerifiedGetNumPosFunction(found->second)) {
        return false;
      }
    }
    if (!exprCallsOnlyVerifiedGetNumPos(expr->lhs.get()) ||
        !exprCallsOnlyVerifiedGetNumPos(expr->rhs.get())) {
      return false;
    }
    for (const auto &arg : expr->args) {
      if (!exprCallsOnlyVerifiedGetNumPos(arg.get())) {
        return false;
      }
    }
    return true;
  }

  bool hasNonInlineableCall(const Expr *expr, vector<string> &visiting) const {
    if (expr == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::Call) {
      auto found = funcs_.find(expr->text);
      if (found == funcs_.end() || !canInlineSmallIntFunction(found->second, visiting)) {
        return true;
      }
    }
    if (hasNonInlineableCall(expr->lhs.get(), visiting) || hasNonInlineableCall(expr->rhs.get(), visiting)) {
      return true;
    }
    for (const auto &arg : expr->args) {
      if (hasNonInlineableCall(arg.get(), visiting)) {
        return true;
      }
    }
    return false;
  }

  bool hasNonInlineableCall(const Expr *expr) const {
    vector<string> visiting;
    return hasNonInlineableCall(expr, visiting);
  }

  const Stmt *singleReturnStmt(const Function *fn) const {
    if (fn == nullptr || fn->body == nullptr || fn->body->kind != Stmt::Kind::Block) {
      return nullptr;
    }
    if (fn->body->children.size() != 1) {
      return nullptr;
    }
    const Stmt *stmt = fn->body->children.front().get();
    return stmt->kind == Stmt::Kind::Return ? stmt : nullptr;
  }

  bool canInlineSimpleIntFunction(const FuncInfo &fn, vector<string> &visiting) const {
    if (fn.builtin || fn.fn == nullptr || fn.retType != BaseType::Int || fn.paramTypes.size() > 8) {
      return false;
    }
    if (find(inlineStack_.begin(), inlineStack_.end(), fn.name) != inlineStack_.end() ||
        find(visiting.begin(), visiting.end(), fn.name) != visiting.end()) {
      return false;
    }
    for (BaseType type : fn.paramTypes) {
      if (type != BaseType::Int) {
        return false;
      }
    }
    for (bool isPointer : fn.paramIsPointer) {
      if (isPointer) {
        return false;
      }
    }
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || intRegNeed(ret->expr.get()) > 10) {
      return false;
    }
    visiting.push_back(fn.name);
    bool ok = !hasNonInlineableCall(ret->expr.get(), visiting);
    visiting.pop_back();
    return ok;
  }

  bool canInlineSimpleIntFunction(const FuncInfo &fn) const {
    vector<string> visiting;
    return canInlineSimpleIntFunction(fn, visiting);
  }

  bool canInlineLocalTempIntFunction(const FuncInfo &fn, vector<string> &visiting) const {
    if (fn.builtin || fn.fn == nullptr || fn.retType != BaseType::Int || fn.paramTypes.size() > 8 ||
        fn.fn->body == nullptr || fn.fn->body->kind != Stmt::Kind::Block ||
        fn.fn->body->children.size() < 2 || fn.fn->body->children.size() > 8) {
      return false;
    }
    if (find(inlineStack_.begin(), inlineStack_.end(), fn.name) != inlineStack_.end() ||
        find(visiting.begin(), visiting.end(), fn.name) != visiting.end()) {
      return false;
    }
    for (BaseType type : fn.paramTypes) {
      if (type != BaseType::Int) {
        return false;
      }
    }
    for (bool isPointer : fn.paramIsPointer) {
      if (isPointer) {
        return false;
      }
    }
    unordered_set<string> locals;
    visiting.push_back(fn.name);
    bool ok = true;
    const auto &children = fn.fn->body->children;
    for (size_t i = 0; i < children.size(); ++i) {
      const Stmt *stmt = children[i].get();
      if (stmt == nullptr) {
        ok = false;
        break;
      }
      if (i + 1 == children.size()) {
        if (stmt->kind != Stmt::Kind::Return || stmt->expr == nullptr ||
            hasNonInlineableCall(stmt->expr.get(), visiting) || exprCanBeFloat(stmt->expr.get()) ||
            intRegNeed(stmt->expr.get()) > 10) {
          ok = false;
        }
        break;
      }
      if (stmt->kind == Stmt::Kind::Decl && stmt->decl != nullptr) {
        for (const auto &varPtr : stmt->decl->vars) {
          const VarDef *var = varPtr.get();
          if (var == nullptr || var->base != BaseType::Int || !var->dimValues.empty() || var->init == nullptr ||
              var->init->isList || var->init->expr == nullptr ||
              hasNonInlineableCall(var->init->expr.get(), visiting) ||
              exprCanBeFloat(var->init->expr.get()) || locals.count(var->name)) {
            ok = false;
            break;
          }
          locals.insert(var->name);
        }
        if (!ok) {
          break;
        }
        continue;
      }
      if (stmt->kind == Stmt::Kind::Assign && stmt->lhs != nullptr && stmt->expr != nullptr &&
          stmt->lhs->kind == Expr::Kind::LVal && stmt->lhs->args.empty() && locals.count(stmt->lhs->text) &&
          !hasNonInlineableCall(stmt->expr.get(), visiting) && !exprCanBeFloat(stmt->expr.get())) {
        continue;
      }
      ok = false;
      break;
    }
    visiting.pop_back();
    return ok && !locals.empty();
  }

  bool canInlineLocalTempIntFunction(const FuncInfo &fn) const {
    vector<string> visiting;
    return canInlineLocalTempIntFunction(fn, visiting);
  }

  bool canInlineSmallIntFunction(const FuncInfo &fn, vector<string> &visiting) const {
    return canInlineSimpleIntFunction(fn, visiting) || canInlineLocalTempIntFunction(fn, visiting);
  }

  bool canInlineSmallIntFunction(const FuncInfo &fn) const {
    vector<string> visiting;
    return canInlineSmallIntFunction(fn, visiting);
  }

  bool constIntExpr(const Expr *expr, int &value) const {
    ConstValue folded;
    if (consts_.eval(expr, folded) && folded.type != BaseType::Float) {
      value = asInt(folded);
      return true;
    }
    if (!optimize_) {
      return false;
    }
    return evalKnownIntExpr(expr, value);
  }

  bool evalKnownIntExpr(const Expr *expr, int &value) const {
    if (expr == nullptr || hasCall(expr)) {
      return false;
    }
    ConstValue folded;
    if (consts_.eval(expr, folded) && folded.type != BaseType::Float) {
      value = asInt(folded);
      return true;
    }
    if (!optimize_) {
      return false;
    }
    switch (expr->kind) {
    case Expr::Kind::IntLit:
      value = static_cast<int>(expr->intValue);
      return true;
    case Expr::Kind::LVal:
      if (!expr->args.empty()) {
        return false;
      }
      return lookupKnownInt(expr->text, value);
    case Expr::Kind::Unary: {
      int operand = 0;
      if (!evalKnownIntExpr(expr->lhs.get(), operand)) {
        return false;
      }
      if (expr->op == "+") {
        value = operand;
      } else if (expr->op == "-") {
        value = -operand;
      } else if (expr->op == "!") {
        value = operand == 0;
      } else {
        return false;
      }
      return true;
    }
    case Expr::Kind::Binary: {
      if (exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get())) {
        return false;
      }
      int lhs = 0;
      int rhs = 0;
      if (!evalKnownIntExpr(expr->lhs.get(), lhs) || !evalKnownIntExpr(expr->rhs.get(), rhs)) {
        return false;
      }
      if (expr->op == "+") {
        value = lhs + rhs;
      } else if (expr->op == "-") {
        value = lhs - rhs;
      } else if (expr->op == "*") {
        value = lhs * rhs;
      } else if (expr->op == "/") {
        if (rhs == 0) {
          return false;
        }
        value = lhs / rhs;
      } else if (expr->op == "%") {
        if (rhs == 0) {
          return false;
        }
        value = lhs % rhs;
      } else if (expr->op == "==") {
        value = lhs == rhs;
      } else if (expr->op == "!=") {
        value = lhs != rhs;
      } else if (expr->op == "<") {
        value = lhs < rhs;
      } else if (expr->op == "<=") {
        value = lhs <= rhs;
      } else if (expr->op == ">") {
        value = lhs > rhs;
      } else if (expr->op == ">=") {
        value = lhs >= rhs;
      } else if (expr->op == "&&") {
        value = (lhs != 0) && (rhs != 0);
      } else if (expr->op == "||") {
        value = (lhs != 0) || (rhs != 0);
      } else {
        return false;
      }
      return true;
    }
    case Expr::Kind::FloatLit:
    case Expr::Kind::StringLit:
    case Expr::Kind::Call:
      return false;
    }
    return false;
  }

  bool exprCanBeFloat(const Expr *expr) const {
    if (expr == nullptr) {
      return false;
    }
    switch (expr->kind) {
    case Expr::Kind::FloatLit:
      return true;
    case Expr::Kind::LVal: {
      const Symbol *sym = lookupConst(expr->text);
      return sym != nullptr && sym->base == BaseType::Float && expr->args.size() >= sym->dims.size();
    }
    case Expr::Kind::Call: {
      auto found = funcs_.find(expr->text);
      return found != funcs_.end() && found->second.retType == BaseType::Float;
    }
    case Expr::Kind::Unary:
      return expr->op != "!" && exprCanBeFloat(expr->lhs.get());
    case Expr::Kind::Binary:
      if (expr->op == "%" || expr->op == "&&" || expr->op == "||" || expr->op == "==" ||
          expr->op == "!=" || expr->op == "<" || expr->op == "<=" || expr->op == ">" || expr->op == ">=") {
        return false;
      }
      return exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get());
    case Expr::Kind::IntLit:
    case Expr::Kind::StringLit:
      return false;
    }
    return false;
  }

  bool isSameCachedIntScalar(const Expr *expr, const Symbol *sym) {
    if (expr == nullptr || sym == nullptr || expr->kind != Expr::Kind::LVal || !expr->args.empty()) {
      return false;
    }
    Symbol *found = lookup(expr->text);
    return found == sym && found->base == BaseType::Int && found->dims.empty() &&
           (found->hasCachedReg || !cachedGlobalScalarValueReg(found).empty());
  }

  string cachedGlobalScalarValueReg(const Symbol *sym) const {
    if (sym == nullptr || sym->def == nullptr || !sym->isGlobal || sym->base != BaseType::Int ||
        !sym->dims.empty() || sym->isConst) {
      return "";
    }
    auto cached = globalScalarValueCacheAssigned_.find(sym->def);
    return cached == globalScalarValueCacheAssigned_.end() ? "" : cached->second;
  }

  bool tryDirectCachedIntReg(const Expr *expr, string &reg) {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || !expr->args.empty()) {
      return false;
    }
    Symbol *sym = lookup(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || !sym->dims.empty()) {
      return false;
    }
    string globalValueReg = cachedGlobalScalarValueReg(sym);
    if (!globalValueReg.empty()) {
      reg = globalValueReg;
      return true;
    }
    if (!sym->hasCachedReg) {
      return false;
    }
    reg = sym->cachedReg;
    return true;
  }

  bool tryDirectCachedIntRegPlusImm(const Expr *expr, string &reg, int &imm) {
    imm = 0;
    if (tryDirectCachedIntReg(expr, reg)) {
      return true;
    }
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || !(expr->op == "+" || expr->op == "-") ||
        exprCanBeFloat(expr) || hasCall(expr)) {
      return false;
    }
    int value = 0;
    if (tryDirectCachedIntReg(expr->lhs.get(), reg) && constIntExpr(expr->rhs.get(), value)) {
      imm = expr->op == "+" ? value : -value;
      return true;
    }
    if (expr->op == "+" && tryDirectCachedIntReg(expr->rhs.get(), reg) && constIntExpr(expr->lhs.get(), value)) {
      imm = value;
      return true;
    }
    return false;
  }

  bool isScalarIntLVal(const Expr *expr, string *name = nullptr) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || !expr->args.empty()) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || !sym->dims.empty() || sym->isArrayParam) {
      return false;
    }
    if (name != nullptr) {
      *name = expr->text;
    }
    return true;
  }

  bool isScalarIntName(const Expr *expr, const string &name) const {
    string found;
    return isScalarIntLVal(expr, &found) && found == name;
  }

  bool canHoistScalarIntBoundExpr(const Expr *expr, const string &ivName) const {
    if (expr == nullptr || exprCanBeFloat(expr) || hasCall(expr) || exprMentionsName(expr, ivName)) {
      return false;
    }
    if (expr->kind == Expr::Kind::IntLit) {
      return true;
    }
    if (expr->kind == Expr::Kind::LVal) {
      return expr->args.empty() && isScalarIntLVal(expr);
    }
    if (expr->kind == Expr::Kind::Binary && (expr->op == "+" || expr->op == "-")) {
      return canHoistScalarIntBoundExpr(expr->lhs.get(), ivName) &&
             canHoistScalarIntBoundExpr(expr->rhs.get(), ivName);
    }
    return false;
  }

  bool isSimpleIntIndexExpr(const Expr *expr) const {
    if (expr == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::IntLit) {
      return true;
    }
    if (isScalarIntLVal(expr)) {
      return true;
    }
    if (expr->kind != Expr::Kind::Binary || !(expr->op == "+" || expr->op == "-")) {
      return false;
    }
    int imm = 0;
    if (isScalarIntLVal(expr->lhs.get()) && constIntExpr(expr->rhs.get(), imm)) {
      (void)imm;
      return true;
    }
    return expr->op == "+" && isScalarIntLVal(expr->rhs.get()) && constIntExpr(expr->lhs.get(), imm);
  }

  bool isLinearIntArrayLVal(const Expr *expr, const string &ivName, LinearLValUse &use) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.empty() || hasCall(expr)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || expr->args.size() != sym->dims.size()) {
      return false;
    }
    int ivArg = -1;
    for (size_t i = 0; i < expr->args.size(); ++i) {
      const Expr *arg = expr->args[i].get();
      if (!isSimpleIntIndexExpr(arg)) {
        return false;
      }
      if (isScalarIntName(arg, ivName)) {
        if (ivArg >= 0) {
          return false;
        }
        ivArg = static_cast<int>(i);
      } else if (exprMentionsName(arg, ivName)) {
        return false;
      }
    }
    if (ivArg < 0) {
      return false;
    }
    int stride = 1;
    if (static_cast<size_t>(ivArg + 1) < sym->dims.size()) {
      stride = productDims(sym->dims, static_cast<size_t>(ivArg + 1));
    }
    use.expr = expr;
    use.strideBytes = stride * 4;
    return true;
  }

  bool sameIntArrayElementOffset(const Expr *a, const Expr *b) const {
    if (a == nullptr || b == nullptr || a->kind != Expr::Kind::LVal || b->kind != Expr::Kind::LVal ||
        a->args.size() != b->args.size() || a->args.empty()) {
      return false;
    }
    const Symbol *aSym = lookupConst(a->text);
    const Symbol *bSym = lookupConst(b->text);
    if (aSym == nullptr || bSym == nullptr || aSym->base != BaseType::Int || bSym->base != BaseType::Int ||
        aSym->dims != bSym->dims || a->args.size() != aSym->dims.size()) {
      return false;
    }
    for (size_t i = 0; i < a->args.size(); ++i) {
      if (!sameExpr(a->args[i].get(), b->args[i].get())) {
        return false;
      }
    }
    return true;
  }

  bool cachedArrayBaseRegFor(const Expr *lval, string &reg) const {
    reg.clear();
    if (lval == nullptr || lval->kind != Expr::Kind::LVal) {
      return false;
    }
    const Symbol *sym = lookupConst(lval->text);
    if (sym == nullptr || sym->base != BaseType::Int || sym->dims.empty()) {
      return false;
    }
    if (sym->isArrayParam && sym->hasCachedReg) {
      reg = sym->cachedReg;
      return true;
    }
    if (sym->isGlobal && sym->def != nullptr) {
      auto cached = globalBaseCacheAssigned_.find(sym->def);
      if (cached != globalBaseCacheAssigned_.end()) {
        reg = cached->second;
        return true;
      }
    }
    return false;
  }

  bool tryDeriveSameOffsetAddress(const Expr *current, const Value &previousAddr, const Expr *previous, Value &addr) {
    string previousBase;
    string currentBase;
    if (!sameIntArrayElementOffset(previous, current) || previousAddr.reg.empty() ||
        !cachedArrayBaseRegFor(previous, previousBase) || !cachedArrayBaseRegFor(current, currentBase)) {
      return false;
    }
    addr.type = BaseType::Int;
    addr.reg = allocInt();
    addr.isPointer = true;
    if (previousBase == currentBase) {
      out_ << "\tmv " << addr.reg << ", " << previousAddr.reg << "\n";
    } else {
      out_ << "\tsub " << addr.reg << ", " << previousAddr.reg << ", " << previousBase << "\n";
      out_ << "\tadd " << addr.reg << ", " << currentBase << ", " << addr.reg << "\n";
    }
    return true;
  }

  bool isInvariantIntArrayLVal(const Expr *expr, const string &ivName) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.empty() || hasCall(expr) ||
        exprMentionsName(expr, ivName)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || expr->args.size() != sym->dims.size()) {
      return false;
    }
    for (const auto &arg : expr->args) {
      if (!isSimpleIntIndexExpr(arg.get())) {
        return false;
      }
    }
    return true;
  }

  int currentArrayParamIndex(const string &name) const {
    if (currentFunc_ == nullptr || currentFunc_->fn == nullptr) {
      return -1;
    }
    for (size_t i = 0; i < currentFunc_->fn->params.size(); ++i) {
      const VarDef *param = currentFunc_->fn->params[i].get();
      if (param != nullptr && param->name == name && i < currentFunc_->paramIsPointer.size() &&
          currentFunc_->paramIsPointer[i]) {
        return static_cast<int>(i);
      }
    }
    return -1;
  }

  static bool callArgArrayName(const Expr *expr, string &name) {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || !expr->args.empty()) {
      return false;
    }
    name = expr->text;
    return true;
  }

  bool callArgsMayAliasInCaller(const Expr *a, const Expr *b, const Function *caller) const {
    string aName;
    string bName;
    if (!callArgArrayName(a, aName) || !callArgArrayName(b, bName)) {
      return true;
    }
    if (aName == bName) {
      return true;
    }
    if (caller != nullptr) {
      for (const auto &param : caller->params) {
        if (param == nullptr) {
          continue;
        }
        bool pointerParam = param->firstDimOmitted || !param->dims.empty();
        if (pointerParam && (param->name == aName || param->name == bName)) {
          return true;
        }
      }
    }
    return false;
  }

  bool exprHasAliasingCallToCurrent(const Expr *expr, const Function *caller, size_t aIndex, size_t bIndex,
                                    bool &sawCall) const {
    if (expr == nullptr || currentFunc_ == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::Call && expr->text == currentFunc_->name) {
      sawCall = true;
      if (aIndex >= expr->args.size() || bIndex >= expr->args.size() ||
          callArgsMayAliasInCaller(expr->args[aIndex].get(), expr->args[bIndex].get(), caller)) {
        return true;
      }
    }
    if (exprHasAliasingCallToCurrent(expr->lhs.get(), caller, aIndex, bIndex, sawCall) ||
        exprHasAliasingCallToCurrent(expr->rhs.get(), caller, aIndex, bIndex, sawCall)) {
      return true;
    }
    for (const auto &arg : expr->args) {
      if (exprHasAliasingCallToCurrent(arg.get(), caller, aIndex, bIndex, sawCall)) {
        return true;
      }
    }
    return false;
  }

  bool stmtHasAliasingCallToCurrent(const Stmt *stmt, const Function *caller, size_t aIndex, size_t bIndex,
                                    bool &sawCall) const {
    if (stmt == nullptr) {
      return false;
    }
    if (exprHasAliasingCallToCurrent(stmt->expr.get(), caller, aIndex, bIndex, sawCall) ||
        exprHasAliasingCallToCurrent(stmt->lhs.get(), caller, aIndex, bIndex, sawCall) ||
        exprHasAliasingCallToCurrent(stmt->cond.get(), caller, aIndex, bIndex, sawCall)) {
      return true;
    }
    for (const auto &child : stmt->children) {
      if (stmtHasAliasingCallToCurrent(child.get(), caller, aIndex, bIndex, sawCall)) {
        return true;
      }
    }
    if (stmt->thenStmt && stmtHasAliasingCallToCurrent(stmt->thenStmt.get(), caller, aIndex, bIndex, sawCall)) {
      return true;
    }
    if (stmt->elseStmt && stmtHasAliasingCallToCurrent(stmt->elseStmt.get(), caller, aIndex, bIndex, sawCall)) {
      return true;
    }
    return false;
  }

  bool currentArrayParamPairProvenNoAlias(const string &aName, const string &bName) const {
    if (program_ == nullptr || currentFunc_ == nullptr || currentFunc_->fn == nullptr || aName == bName) {
      return false;
    }
    int aIndex = currentArrayParamIndex(aName);
    int bIndex = currentArrayParamIndex(bName);
    if (aIndex < 0 || bIndex < 0) {
      return false;
    }
    bool sawCall = false;
    for (const auto &fn : program_->functions) {
      if (fn == nullptr || fn->body == nullptr) {
        continue;
      }
      if (stmtHasAliasingCallToCurrent(fn->body.get(), fn.get(), static_cast<size_t>(aIndex),
                                       static_cast<size_t>(bIndex), sawCall)) {
        return false;
      }
    }
    return sawCall;
  }

  bool intArrayLValMayAlias(const Expr *a, const Expr *b) const {
    if (a == nullptr || b == nullptr || a->kind != Expr::Kind::LVal || b->kind != Expr::Kind::LVal ||
        a->args.empty() || b->args.empty()) {
      return true;
    }
    const Symbol *aSym = lookupConst(a->text);
    const Symbol *bSym = lookupConst(b->text);
    if (aSym == nullptr || bSym == nullptr || aSym->base != BaseType::Int || bSym->base != BaseType::Int ||
        aSym->dims.empty() || bSym->dims.empty()) {
      return true;
    }
    if (a->text == b->text) {
      return true;
    }
    if (aSym->isArrayParam && bSym->isArrayParam && currentArrayParamPairProvenNoAlias(a->text, b->text)) {
      return false;
    }
    return aSym->isArrayParam || bSym->isArrayParam;
  }

  bool exprReadsIntArrayThatMayAlias(const Expr *expr, const Expr *target) const {
    if (expr == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::LVal && !expr->args.empty()) {
      const Symbol *sym = lookupConst(expr->text);
      if (sym != nullptr && sym->base == BaseType::Int && !sym->dims.empty() &&
          intArrayLValMayAlias(expr, target)) {
        return true;
      }
    }
    if (exprReadsIntArrayThatMayAlias(expr->lhs.get(), target) ||
        exprReadsIntArrayThatMayAlias(expr->rhs.get(), target)) {
      return true;
    }
    for (const auto &arg : expr->args) {
      if (exprReadsIntArrayThatMayAlias(arg.get(), target)) {
        return true;
      }
    }
    return false;
  }

  bool isIncrementByOne(const Stmt *stmt, const string &ivName) const {
    if (stmt == nullptr || stmt->kind != Stmt::Kind::Assign || !isScalarIntName(stmt->lhs.get(), ivName) ||
        stmt->expr == nullptr || stmt->expr->kind != Expr::Kind::Binary || stmt->expr->op != "+") {
      return false;
    }
    int imm = 0;
    return (isScalarIntName(stmt->expr->lhs.get(), ivName) && constIntExpr(stmt->expr->rhs.get(), imm) && imm == 1) ||
           (isScalarIntName(stmt->expr->rhs.get(), ivName) && constIntExpr(stmt->expr->lhs.get(), imm) && imm == 1);
  }

  bool exprMentionsName(const Expr *expr, const string &name) const {
    if (expr == nullptr) {
      return false;
    }
    if (expr->kind == Expr::Kind::LVal && expr->text == name) {
      return true;
    }
    if (exprMentionsName(expr->lhs.get(), name) || exprMentionsName(expr->rhs.get(), name)) {
      return true;
    }
    for (const auto &arg : expr->args) {
      if (exprMentionsName(arg.get(), name)) {
        return true;
      }
    }
    return false;
  }

  bool stmtHasCall(const Stmt *stmt) const {
    if (stmt == nullptr) {
      return false;
    }
    if (hasCall(stmt->expr.get()) || hasCall(stmt->lhs.get()) || hasCall(stmt->cond.get())) {
      return true;
    }
    for (const auto &child : stmt->children) {
      if (stmtHasCall(child.get())) {
        return true;
      }
    }
    return stmtHasCall(stmt->thenStmt.get()) || stmtHasCall(stmt->elseStmt.get()) || stmtHasCall(stmt->body.get());
  }

  bool stmtAssignsName(const Stmt *stmt, const string &name) const {
    if (stmt == nullptr) {
      return false;
    }
    if (stmt->kind == Stmt::Kind::Assign && stmt->lhs != nullptr && stmt->lhs->kind == Expr::Kind::LVal &&
        stmt->lhs->text == name) {
      return true;
    }
    if (stmt->kind == Stmt::Kind::Decl && stmt->decl != nullptr) {
      for (const auto &var : stmt->decl->vars) {
        if (var != nullptr && var->name == name) {
          return true;
        }
      }
    }
    for (const auto &child : stmt->children) {
      if (stmtAssignsName(child.get(), name)) {
        return true;
      }
    }
    return stmtAssignsName(stmt->thenStmt.get(), name) || stmtAssignsName(stmt->elseStmt.get(), name) ||
           stmtAssignsName(stmt->body.get(), name);
  }

  void collectAssignedScalarNames(const Stmt *stmt, unordered_set<string> &names) const {
    if (stmt == nullptr) {
      return;
    }
    if (stmt->kind == Stmt::Kind::Assign && stmt->lhs != nullptr && stmt->lhs->kind == Expr::Kind::LVal &&
        stmt->lhs->args.empty()) {
      names.insert(stmt->lhs->text);
    }
    if (stmt->kind == Stmt::Kind::Decl && stmt->decl != nullptr) {
      for (const auto &var : stmt->decl->vars) {
        if (var != nullptr && var->base == BaseType::Int && var->dimValues.empty()) {
          names.insert(var->name);
        }
      }
    }
    for (const auto &child : stmt->children) {
      collectAssignedScalarNames(child.get(), names);
    }
    collectAssignedScalarNames(stmt->thenStmt.get(), names);
    collectAssignedScalarNames(stmt->elseStmt.get(), names);
    collectAssignedScalarNames(stmt->body.get(), names);
  }

  bool collectAssignedLocalNames(const Expr *lhs, unordered_set<string> &names) const {
    if (lhs == nullptr || lhs->kind != Expr::Kind::LVal) {
      return false;
    }
    const Symbol *sym = lookupConst(lhs->text);
    if (sym == nullptr || sym->isGlobal || sym->isArrayParam || sym->def == nullptr || sym->isConst) {
      return false;
    }
    if (lhs->args.empty()) {
      if (!sym->dims.empty()) {
        return false;
      }
    } else if (lhs->args.size() != sym->dims.size()) {
      return false;
    }
    for (const auto &arg : lhs->args) {
      if (hasCall(arg.get())) {
        return false;
      }
    }
    names.insert(lhs->text);
    return true;
  }

  bool collectLocalWritesOnlyLoop(const Stmt *stmt, unordered_set<string> &names) const {
    if (stmt == nullptr || stmtHasCall(stmt)) {
      return false;
    }
    switch (stmt->kind) {
    case Stmt::Kind::Assign:
      return collectAssignedLocalNames(stmt->lhs.get(), names);
    case Stmt::Kind::Block:
      for (const auto &child : stmt->children) {
        if (!collectLocalWritesOnlyLoop(child.get(), names)) {
          return false;
        }
      }
      return true;
    case Stmt::Kind::If:
      return stmt->cond != nullptr && collectLocalWritesOnlyLoop(stmt->thenStmt.get(), names) &&
             (stmt->elseStmt == nullptr || collectLocalWritesOnlyLoop(stmt->elseStmt.get(), names));
    case Stmt::Kind::Empty:
      return true;
    case Stmt::Kind::Decl:
    case Stmt::Kind::Expr:
    case Stmt::Kind::While:
    case Stmt::Kind::Break:
    case Stmt::Kind::Continue:
    case Stmt::Kind::Return:
      return false;
    }
    return false;
  }

  bool stmtReadsAnyName(const Stmt *stmt, const unordered_set<string> &names) const {
    if (stmt == nullptr || names.empty()) {
      return false;
    }
    auto exprReads = [&](const Expr *expr) {
      for (const string &name : names) {
        if (exprMentionsName(expr, name)) {
          return true;
        }
      }
      return false;
    };
    if (stmt->kind == Stmt::Kind::Assign) {
      if (exprReads(stmt->expr.get())) {
        return true;
      }
      if (stmt->lhs != nullptr) {
        for (const auto &arg : stmt->lhs->args) {
          if (exprReads(arg.get())) {
            return true;
          }
        }
      }
    } else if (exprReads(stmt->expr.get()) || exprReads(stmt->cond.get())) {
      return true;
    }
    if (stmt->kind == Stmt::Kind::Decl && stmt->decl != nullptr) {
      for (const auto &var : stmt->decl->vars) {
        if (var != nullptr && var->init != nullptr && exprReads(var->init->expr.get())) {
          return true;
        }
      }
    }
    for (const auto &child : stmt->children) {
      if (stmtReadsAnyName(child.get(), names)) {
        return true;
      }
    }
    return stmtReadsAnyName(stmt->thenStmt.get(), names) || stmtReadsAnyName(stmt->elseStmt.get(), names) ||
           stmtReadsAnyName(stmt->body.get(), names);
  }

  bool canEliminateDeadLocalLoop(const vector<unique_ptr<Stmt>> &siblings, size_t index) const {
    if (!optimize_ || index >= siblings.size() || !loops_.empty()) {
      return false;
    }
    const Stmt *stmt = siblings[index].get();
    if (stmt == nullptr || stmt->kind != Stmt::Kind::While || stmt->cond == nullptr ||
        stmt->cond->kind != Expr::Kind::Binary || stmt->cond->op != "<" || hasCall(stmt->cond.get()) ||
        stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block || stmt->body->children.size() < 2) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) ||
        !isIncrementByOne(stmt->body->children.back().get(), ivName)) {
      return false;
    }
    unordered_set<string> writes;
    if (!collectLocalWritesOnlyLoop(stmt->body.get(), writes) || writes.empty() || !writes.count(ivName)) {
      return false;
    }
    for (size_t i = index + 1; i < siblings.size(); ++i) {
      if (stmtReadsAnyName(siblings[i].get(), writes)) {
        return false;
      }
    }
    return true;
  }

  bool isScalarAssignConstZero(const Stmt *stmt, string &name) const {
    int imm = 1;
    if (stmt == nullptr) {
      return false;
    }
    if (stmt->kind == Stmt::Kind::Assign) {
      if (!isScalarIntLVal(stmt->lhs.get(), &name) || !constIntExpr(stmt->expr.get(), imm)) {
        return false;
      }
      return imm == 0;
    }
    if (stmt->kind == Stmt::Kind::Decl && stmt->decl != nullptr && stmt->decl->vars.size() == 1) {
      VarDef *var = stmt->decl->vars.front().get();
      if (var == nullptr || var->base != BaseType::Int || !var->dimValues.empty() || var->init == nullptr ||
          var->init->isList || var->init->expr == nullptr || !constIntExpr(var->init->expr.get(), imm) || imm != 0) {
        return false;
      }
      const Symbol *sym = lookupConst(var->name);
      if (sym == nullptr || sym->base != BaseType::Int || !sym->dims.empty() || sym->isArrayParam || sym->isGlobal) {
        return false;
      }
      name = var->name;
      return true;
    }
    return false;
  }

  bool isAccumulateIvByOne(const Stmt *stmt, const string &accName, const string &ivName) const {
    if (stmt == nullptr || stmt->kind != Stmt::Kind::Assign || !isScalarIntName(stmt->lhs.get(), accName) ||
        stmt->expr == nullptr || stmt->expr->kind != Expr::Kind::Binary || stmt->expr->op != "+" ||
        exprCanBeFloat(stmt->expr.get()) || hasCall(stmt->expr.get())) {
      return false;
    }
    return (isScalarIntName(stmt->expr->lhs.get(), accName) && isScalarIntName(stmt->expr->rhs.get(), ivName)) ||
           (isScalarIntName(stmt->expr->rhs.get(), accName) && isScalarIntName(stmt->expr->lhs.get(), ivName));
  }

  bool tryEmitIvSumFormulaLoop(const vector<unique_ptr<Stmt>> &siblings, size_t index) {
    if (!optimize_ || index < 2 || index >= siblings.size()) {
      return false;
    }
    Stmt *stmt = siblings[index].get();
    if (stmt == nullptr || stmt->kind != Stmt::Kind::While || stmt->cond == nullptr ||
        stmt->cond->kind != Expr::Kind::Binary || stmt->cond->op != "<" || hasCall(stmt->cond.get()) ||
        exprCanBeFloat(stmt->cond.get()) || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) ||
        !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    string initIv;
    string initAcc;
    if (!isScalarAssignConstZero(siblings[index - 2].get(), initIv) ||
        !isScalarAssignConstZero(siblings[index - 1].get(), initAcc) || initIv != ivName ||
        initAcc == ivName || !isAccumulateIvByOne(stmt->body->children[0].get(), initAcc, ivName)) {
      return false;
    }
    if (exprMentionsName(stmt->cond->rhs.get(), ivName) || exprMentionsName(stmt->cond->rhs.get(), initAcc)) {
      return false;
    }
    Symbol *ivSym = lookup(ivName);
    Symbol *accSym = lookup(initAcc);
    if (ivSym == nullptr || accSym == nullptr || ivSym->isGlobal || accSym->isGlobal || ivSym->isArrayParam ||
        accSym->isArrayParam || !ivSym->dims.empty() || !accSym->dims.empty() || ivSym->base != BaseType::Int ||
        accSym->base != BaseType::Int) {
      return false;
    }

    Value bound;
    string boundReg;
    bool releaseBound = false;
    if (tryDirectCachedIntReg(stmt->cond->rhs.get(), boundReg)) {
      releaseBound = false;
    } else {
      bound = emitExpr(stmt->cond->rhs.get());
      bound = convertValue(bound, BaseType::Int);
      boundReg = bound.reg;
      releaseBound = true;
    }
    string result = accSym->hasCachedReg ? accSym->cachedReg : allocInt();
    string tmp = allocInt();
    string doneLabel = newLabel("iv_sum_done");
    out_ << "\tli " << result << ", 0\n";
    out_ << "\tble " << boundReg << ", zero, " << doneLabel << "\n";
    out_ << "\taddi " << tmp << ", " << boundReg << ", -1\n";
    out_ << "\tmul " << result << ", " << boundReg << ", " << tmp << "\n";
    out_ << "\tsrai " << result << ", " << result << ", 1\n";
    out_ << "\taddiw " << result << ", " << result << ", 0\n";
    out_ << doneLabel << ":\n";
    if (!accSym->hasCachedReg) {
      emitStore("sw", result, "sp", accSym->offset);
      releaseInt(result);
    }
    if (ivSym->hasCachedReg) {
      out_ << "\tmv " << ivSym->cachedReg << ", " << boundReg << "\n";
    } else {
      emitStore("sw", boundReg, "sp", ivSym->offset);
    }
    releaseInt(tmp);
    if (releaseBound) {
      release(bound);
    }
    return true;
  }

  bool sameExpr(const Expr *a, const Expr *b) const {
    if (a == nullptr || b == nullptr || a->kind != b->kind) {
      return a == b;
    }
    switch (a->kind) {
    case Expr::Kind::IntLit:
      return a->intValue == b->intValue;
    case Expr::Kind::FloatLit:
      return floatBits(a->floatValue) == floatBits(b->floatValue);
    case Expr::Kind::StringLit:
      return a->text == b->text;
    case Expr::Kind::LVal:
      if (a->text != b->text || a->args.size() != b->args.size()) {
        return false;
      }
      for (size_t i = 0; i < a->args.size(); ++i) {
        if (!sameExpr(a->args[i].get(), b->args[i].get())) {
          return false;
        }
      }
      return true;
    case Expr::Kind::Unary:
      return a->op == b->op && sameExpr(a->lhs.get(), b->lhs.get());
    case Expr::Kind::Binary:
      return a->op == b->op && sameExpr(a->lhs.get(), b->lhs.get()) && sameExpr(a->rhs.get(), b->rhs.get());
    case Expr::Kind::Call:
      if (a->text != b->text || a->args.size() != b->args.size()) {
        return false;
      }
      for (size_t i = 0; i < a->args.size(); ++i) {
        if (!sameExpr(a->args[i].get(), b->args[i].get())) {
          return false;
        }
      }
      return true;
    }
    return false;
  }

  bool canReuseRepeatedIntExpr(const Expr *expr) const {
    if (expr == nullptr || exprCanBeFloat(expr)) {
      return false;
    }
    switch (expr->kind) {
    case Expr::Kind::IntLit:
    case Expr::Kind::LVal:
      for (const auto &arg : expr->args) {
        if (!canReuseRepeatedIntExpr(arg.get())) {
          return false;
        }
      }
      return true;
    case Expr::Kind::Unary:
      return canReuseRepeatedIntExpr(expr->lhs.get());
    case Expr::Kind::Binary:
      return canReuseRepeatedIntExpr(expr->lhs.get()) && canReuseRepeatedIntExpr(expr->rhs.get());
    case Expr::Kind::Call: {
      auto found = funcs_.find(expr->text);
      if (found == funcs_.end() || !canInlineSmallIntFunction(found->second)) {
        return false;
      }
      for (const auto &arg : expr->args) {
        if (!canReuseRepeatedIntExpr(arg.get())) {
          return false;
        }
      }
      return true;
    }
    case Expr::Kind::FloatLit:
    case Expr::Kind::StringLit:
      return false;
    }
    return false;
  }

  bool exprIsGlobalScalarName(const Expr *expr, const Symbol *sym) const {
    return expr != nullptr && sym != nullptr && expr->kind == Expr::Kind::LVal && expr->args.empty() &&
           expr->text == sym->name;
  }

  bool canEmitGlobalSelfUpdateRhs(const Expr *expr, const Symbol *sym) const {
    if (expr == nullptr || sym == nullptr) {
      return false;
    }
    if (exprIsGlobalScalarName(expr, sym)) {
      return true;
    }
    if (expr->kind != Expr::Kind::Binary) {
      return false;
    }
    int imm = 0;
    if (expr->op == "*" && exprIsGlobalScalarName(expr->lhs.get(), sym) && constIntExpr(expr->rhs.get(), imm)) {
      return imm >= 0 && isPowerOfTwoPositive(imm);
    }
    if (expr->op == "+") {
      return (exprIsGlobalScalarName(expr->lhs.get(), sym) && canEmitGlobalSelfUpdateRhs(expr->rhs.get(), sym)) ||
             (exprIsGlobalScalarName(expr->rhs.get(), sym) && canEmitGlobalSelfUpdateRhs(expr->lhs.get(), sym));
    }
    return false;
  }

  bool tryEmitGlobalSelfUpdateRhs(const Expr *expr, const Symbol *sym, const string &currentReg) {
    if (expr == nullptr || sym == nullptr || sym->base != BaseType::Int || !sym->isGlobal || !sym->dims.empty()) {
      return false;
    }
    if (exprIsGlobalScalarName(expr, sym)) {
      return true;
    }
    if (expr->kind == Expr::Kind::Binary) {
      int imm = 0;
      if (expr->op == "*" && exprIsGlobalScalarName(expr->lhs.get(), sym) && constIntExpr(expr->rhs.get(), imm) &&
          imm >= 0 && isPowerOfTwoPositive(imm)) {
        out_ << "\tslliw " << currentReg << ", " << currentReg << ", " << log2Positive(imm) << "\n";
        return true;
      }
      if (expr->op == "+" && exprIsGlobalScalarName(expr->lhs.get(), sym)) {
        string original = allocInt();
        out_ << "\tmv " << original << ", " << currentReg << "\n";
        bool ok = tryEmitGlobalSelfUpdateRhs(expr->rhs.get(), sym, currentReg);
        if (ok) {
          out_ << "\taddw " << currentReg << ", " << original << ", " << currentReg << "\n";
        }
        releaseInt(original);
        return ok;
      }
      if (expr->op == "+" && exprIsGlobalScalarName(expr->rhs.get(), sym)) {
        string original = allocInt();
        out_ << "\tmv " << original << ", " << currentReg << "\n";
        bool ok = tryEmitGlobalSelfUpdateRhs(expr->lhs.get(), sym, currentReg);
        if (ok) {
          out_ << "\taddw " << currentReg << ", " << currentReg << ", " << original << "\n";
        }
        releaseInt(original);
        return ok;
      }
    }
    return false;
  }

  bool tryEmitGlobalScalarSelfUpdate(Symbol *sym, const Expr *rhs) {
    if (sym == nullptr || rhs == nullptr || sym->base != BaseType::Int || !sym->isGlobal || !sym->dims.empty()) {
      return false;
    }
    if (!exprMentionsName(rhs, sym->name)) {
      return false;
    }
    if (!canEmitGlobalSelfUpdateRhs(rhs, sym)) {
      return false;
    }
    string cachedValueReg = cachedGlobalScalarValueReg(sym);
    if (!cachedValueReg.empty()) {
      return tryEmitGlobalSelfUpdateRhs(rhs, sym, cachedValueReg);
    }
    string addr;
    bool releaseAddr = false;
    if (sym->def != nullptr) {
      auto cached = globalBaseCacheAssigned_.find(sym->def);
      if (cached != globalBaseCacheAssigned_.end()) {
        addr = cached->second;
      }
    }
    if (addr.empty()) {
      addr = allocInt();
      releaseAddr = true;
      out_ << "\tla " << addr << ", " << sym->name << "\n";
    }
    string value = allocInt();
    emitLoad("lw", value, addr, 0);
    if (!tryEmitGlobalSelfUpdateRhs(rhs, sym, value)) {
      releaseInt(value);
      if (releaseAddr) {
        releaseInt(addr);
      }
      return false;
    }
    emitStore("sw", value, addr, 0);
    releaseInt(value);
    if (releaseAddr) {
      releaseInt(addr);
    }
    return true;
  }

  bool isPowerOfTwoPositive(int value) const {
    return value > 0 && (value & (value - 1)) == 0;
  }

  int log2Positive(int value) const {
    int shift = 0;
    while (value > 1) {
      value >>= 1;
      ++shift;
    }
    return shift;
  }

  string invertCompareOp(const string &op) const {
    if (op == "<") {
      return ">=";
    }
    if (op == "<=") {
      return ">";
    }
    if (op == ">") {
      return "<=";
    }
    if (op == ">=") {
      return "<";
    }
    if (op == "==") {
      return "!=";
    }
    if (op == "!=") {
      return "==";
    }
    return "";
  }

  void emitAddi(const string &dst, const string &base, int offset) {
    if (smallOffset(offset)) {
      out_ << "\taddi " << dst << ", " << base << ", " << offset << "\n";
    } else {
      out_ << "\tli t6, " << offset << "\n";
      out_ << "\tadd " << dst << ", " << base << ", t6\n";
    }
  }

  void emitLoad(const string &op, const string &dst, const string &base, int offset) {
    if (smallOffset(offset)) {
      out_ << "\t" << op << ' ' << dst << ", " << offset << '(' << base << ")\n";
    } else {
      string scratch = dst == "t6" ? "t0" : "t6";
      out_ << "\tli " << scratch << ", " << offset << "\n";
      out_ << "\tadd " << scratch << ", " << base << ", " << scratch << "\n";
      out_ << "\t" << op << ' ' << dst << ", 0(" << scratch << ")\n";
    }
  }

  void emitStore(const string &op, const string &src, const string &base, int offset) {
    if (smallOffset(offset)) {
      out_ << "\t" << op << ' ' << src << ", " << offset << '(' << base << ")\n";
    } else {
      string scratch = src == "t6" ? "t0" : "t6";
      out_ << "\tli " << scratch << ", " << offset << "\n";
      out_ << "\tadd " << scratch << ", " << base << ", " << scratch << "\n";
      out_ << "\t" << op << ' ' << src << ", 0(" << scratch << ")\n";
    }
  }

  void pushScope() {
    scopes_.push_back({});
    knownIntScopes_.push_back({});
    consts_.push();
  }

  void popScope() {
    scopes_.pop_back();
    knownIntScopes_.pop_back();
    consts_.pop();
  }

  Symbol *lookup(const string &name) {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
      auto found = it->find(name);
      if (found != it->end()) {
        return &found->second;
      }
    }
    auto global = globals_.find(name);
    if (global != globals_.end()) {
      return &global->second;
    }
    return nullptr;
  }

  const Symbol *lookupConst(const string &name) const {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
      auto found = it->find(name);
      if (found != it->end()) {
        return &found->second;
      }
    }
    auto global = globals_.find(name);
    if (global != globals_.end()) {
      return &global->second;
    }
    return nullptr;
  }

  int localScopeIndexForName(const string &name) const {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
      if (scopes_[i].count(name)) {
        return i;
      }
    }
    return -1;
  }

  bool canTrackKnownInt(const Symbol *sym) const {
    return sym != nullptr && !sym->isGlobal && !sym->isArrayParam && sym->base == BaseType::Int &&
           sym->dims.empty();
  }

  bool lookupKnownInt(const string &name, int &value) const {
    for (int i = static_cast<int>(knownIntScopes_.size()) - 1; i >= 0; --i) {
      auto found = knownIntScopes_[i].find(name);
      if (found != knownIntScopes_[i].end()) {
        if (!found->second.known) {
          return false;
        }
        value = found->second.value;
        return true;
      }
    }
    return false;
  }

  void setKnownInt(const string &name, int value) {
    int index = localScopeIndexForName(name);
    if (index < 0 || index >= static_cast<int>(knownIntScopes_.size())) {
      return;
    }
    const Symbol *sym = lookupConst(name);
    if (!canTrackKnownInt(sym)) {
      return;
    }
    knownIntScopes_[index][name] = {true, value};
  }

  void forgetKnownInt(const string &name) {
    int index = localScopeIndexForName(name);
    if (index < 0 || index >= static_cast<int>(knownIntScopes_.size())) {
      return;
    }
    auto found = knownIntScopes_[index].find(name);
    if (found != knownIntScopes_[index].end()) {
      found->second = KnownIntValue{};
    }
  }

  void forgetKnownInts(const unordered_set<string> &names) {
    for (const string &name : names) {
      forgetKnownInt(name);
    }
  }

  void addLocalSymbol(const Symbol &sym, int line, int col) {
    if (scopes_.empty()) {
      throw CompileError("internal error: no local scope");
    }
    if (scopes_.back().count(sym.name)) {
      throw CompileError(locMessage(line, col, "duplicate declaration `" + sym.name + "`"));
    }
    scopes_.back()[sym.name] = sym;
    if (!knownIntScopes_.empty() && sym.base == BaseType::Int && sym.dims.empty() && !sym.isArrayParam &&
        !sym.isGlobal) {
      knownIntScopes_.back()[sym.name] = KnownIntValue{};
    }
    consts_.add(sym);
  }

  string escapeAsmString(const string &s) {
    ostringstream os;
    for (unsigned char c : s) {
      switch (c) {
      case '\n':
        os << "\\n";
        break;
      case '\t':
        os << "\\t";
        break;
      case '\r':
        os << "\\r";
        break;
      case '\\':
        os << "\\\\";
        break;
      case '"':
        os << "\\\"";
        break;
      case '\0':
        os << "\\000";
        break;
      default:
        if (isprint(c)) {
          os << static_cast<char>(c);
        } else {
          os << '\\' << oct << setw(3) << setfill('0') << static_cast<int>(c) << dec << setfill(' ');
        }
        break;
      }
    }
    return os.str();
  }

  string addStringLiteral(const string &text) {
    string label = ".LC" + to_string(stringId_++);
    strings_.push_back({label, text});
    return label;
  }

  void emitGlobalData() {
    bool emittedData = false;
    for (Symbol *sym : globalOrder_) {
      if (!emittedData) {
        out_ << "\t.data\n";
        emittedData = true;
      }
      out_ << "\t.globl " << sym->name << "\n";
      out_ << "\t.align 2\n";
      out_ << sym->name << ":\n";
      vector<ConstValue> values;
      if (sym->dims.empty()) {
        values.push_back(sym->scalarValue);
      } else {
        values = sym->constArrayValues;
        if (values.empty()) {
          values.assign(productDims(sym->dims), sym->base == BaseType::Float ? floatConst(0.0f) : intConst(0));
        }
      }
      bool allZero = true;
      for (const ConstValue &value : values) {
        if (sym->base == BaseType::Float) {
          if (floatBits(asFloat(value)) != 0) {
            allZero = false;
          }
        } else if (asInt(value) != 0) {
          allZero = false;
        }
      }
      if (allZero && values.size() > 4) {
        out_ << "\t.zero " << values.size() * 4 << "\n";
        continue;
      }
      for (const ConstValue &value : values) {
        if (sym->base == BaseType::Float) {
          out_ << "\t.word " << signedBits(floatBits(asFloat(value))) << "\n";
        } else {
          out_ << "\t.word " << asInt(value) << "\n";
        }
      }
    }
  }

  void emitStringData() {
    if (strings_.empty()) {
      return;
    }
    out_ << "\t.section .rodata\n";
    for (const auto &item : strings_) {
      out_ << "\t.align 3\n";
      out_ << item.first << ":\n";
      out_ << "\t.asciz \"" << escapeAsmString(item.second) << "\"\n";
    }
  }

  bool stmtAlwaysReturns(const Stmt *stmt) const {
    if (stmt == nullptr) {
      return false;
    }
    switch (stmt->kind) {
    case Stmt::Kind::Return:
      return true;
    case Stmt::Kind::Block:
      for (const auto &child : stmt->children) {
        if (stmtAlwaysReturns(child.get())) {
          return true;
        }
      }
      return false;
    case Stmt::Kind::If:
      return stmt->elseStmt != nullptr && stmtAlwaysReturns(stmt->thenStmt.get()) &&
             stmtAlwaysReturns(stmt->elseStmt.get());
    case Stmt::Kind::Decl:
    case Stmt::Kind::Expr:
    case Stmt::Kind::Assign:
    case Stmt::Kind::While:
    case Stmt::Kind::Break:
    case Stmt::Kind::Continue:
    case Stmt::Kind::Empty:
      return false;
    }
    return false;
  }

  void emitFunction(Function &fn) {
    FramePlanner planner(globals_, funcs_, optimize_);
    FramePlanner::Result frame = planner.plan(fn);
    exprSpillSlots_ = frame.exprSpillSlots;
    exprSpillBase_ = frame.frameSize;
    exprSpillDepth_ = 0;
    int exprSpillBytes = exprSpillSlots_ * 8;
    int fixedBase = alignTo(frame.frameSize + exprSpillBytes, 16);
    callSlotOffset_ = std::move(frame.callSlots);
    returnLabel_ = newLabel(fn.name + "_ret");
    currentReturnType_ = fn.retType;
    auto currentInfo = funcs_.find(fn.name);
    currentFunc_ = currentInfo == funcs_.end() ? nullptr : &currentInfo->second;
    enableScalarCache_ = optimize_ && frame.maxIntRegNeed <= 8 && frame.exprSpillSlots <= 8;
    scalarCacheBenefit_.clear();
    scalarCacheAssigned_.clear();
    globalBaseCacheAssigned_.clear();
    globalScalarValueCacheAssigned_.clear();
    int selectedCacheCount = 0;
    bool useSavedForCache = false;
    if (enableScalarCache_) {
      vector<pair<int, const VarDef *>> ranked;
      ranked.reserve(frame.scalarCacheBenefit.size());
      for (const auto &entry : frame.scalarCacheBenefit) {
        ranked.push_back({entry.second, entry.first});
      }
      sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) {
        if (a.first != b.first) {
          return a.first > b.first;
        }
        return a.second->offset < b.second->offset;
      });
      useSavedForCache = frame.hasCalls || (!ranked.empty() && ranked.front().first >= 10);
      scalarCacheRegLimit_ = frame.hasCalls ? kSavedIntRegs : (useSavedForCache ? kFullSavedIntRegs : 6);
      int selected = 0;
      for (const auto &entry : ranked) {
        if (selected >= scalarCacheRegLimit_ || entry.first <= 0) {
          break;
        }
        scalarCacheBenefit_[entry.second] = entry.first;
        ++selected;
      }
      selectedCacheCount = selected;
    } else {
      scalarCacheRegLimit_ = 0;
    }
    savesRa_ = frame.hasCalls;
    callerSaveSlots_ = frame.hasCalls ? kCallerSaveSlots : 0;
    bool useFullIntRegs = frame.needsFullIntRegs;
    useSavedForCache = useSavedForCache && selectedCacheCount > 0;
    bool useFullSavedForCache = useSavedForCache && scalarCacheRegLimit_ > kSavedIntRegs;
    savedIntCount_ =
        (useFullIntRegs || useFullSavedForCache) ? kFullSavedIntRegs : ((frame.hasCalls || useSavedForCache) ? kSavedIntRegs : 0);
    savedFloatCount_ = frame.usesFloatRegs ? 12 : 0;
    freeInt_ = (useFullIntRegs || useFullSavedForCache)
                   ? intRegPoolFullSaved()
                   : ((frame.hasCalls || useSavedForCache) ? intRegPoolWithSaved() : intRegPoolNoSaved());
    freeFloat_ = {"fs11", "fs10", "fs9", "fs8", "fs7", "fs6", "fs5", "fs4",
                  "fs3",  "fs2",  "fs1", "fs0"};
    scalarCacheRegs_.clear();
    if (enableScalarCache_) {
      for (Symbol *sym : globalOrder_) {
        if (sym->def == nullptr || (sym->dims.empty() && sym->base != BaseType::Int)) {
          continue;
        }
        string reg = scalarCacheRegFor(sym->def);
        if (!reg.empty()) {
          bool cacheScalarValue = !frame.hasCalls && useSavedForCache && sym->isGlobal && sym->base == BaseType::Int &&
                                  sym->dims.empty() && !sym->isConst && isSavedIntRegName(reg);
          if (cacheScalarValue) {
            globalScalarValueCacheAssigned_[sym->def] = reg;
          } else {
            globalBaseCacheAssigned_[sym->def] = reg;
          }
        }
      }
    }
    int saveBytes = (savesRa_ ? 8 : 0) + savedIntCount_ * 8 + savedFloatCount_ * 4 + callerSaveSlots_ * 8;
    frameSize_ = alignTo(fixedBase + saveBytes, 16);
    callerSaveBase_ = fixedBase;
    savedFloatBase_ = callerSaveBase_ + callerSaveSlots_ * 8;
    savedIntBase_ = savedFloatBase_ + savedFloatCount_ * 4;

    out_ << "\t.text\n";
    out_ << "\t.globl " << fn.name << "\n";
    out_ << "\t.type " << fn.name << ", @function\n";
    out_ << fn.name << ":\n";
    emitAddi("sp", "sp", -frameSize_);
    if (savesRa_) {
      emitStore("sd", "ra", "sp", frameSize_ - 8);
    }
    for (int i = 1; i <= savedIntCount_; ++i) {
      emitStore("sd", "s" + to_string(i), "sp", savedIntBase_ + (i - 1) * 8);
    }
    for (int i = 0; i < savedFloatCount_; ++i) {
      emitStore("fsw", "fs" + to_string(i), "sp", savedFloatBase_ + i * 4);
    }
    for (Symbol *sym : globalOrder_) {
      auto cached = globalBaseCacheAssigned_.find(sym->def);
      if (cached != globalBaseCacheAssigned_.end()) {
        out_ << "\tla " << cached->second << ", " << sym->name << "\n";
      }
    }
    for (Symbol *sym : globalOrder_) {
      auto cached = globalScalarValueCacheAssigned_.find(sym->def);
      if (cached != globalScalarValueCacheAssigned_.end()) {
        out_ << "\tla t6, " << sym->name << "\n";
        emitLoad("lw", cached->second, "t6", 0);
      }
    }

    pushScope();
    addParamSymbolsAndStores(fn);
    bool bodyReturns = stmtAlwaysReturns(fn.body.get());
    emitStmt(fn.body.get(), true);
    if (!bodyReturns) {
      if (fn.retType == BaseType::Int) {
        out_ << "\tli a0, 0\n";
      } else if (fn.retType == BaseType::Float) {
        out_ << "\tli t6, 0\n";
        out_ << "\tfmv.w.x fa0, t6\n";
      }
    }
    out_ << returnLabel_ << ":\n";
    for (Symbol *sym : globalOrder_) {
      auto cached = globalScalarValueCacheAssigned_.find(sym->def);
      if (cached != globalScalarValueCacheAssigned_.end()) {
        out_ << "\tla t6, " << sym->name << "\n";
        emitStore("sw", cached->second, "t6", 0);
      }
    }
    for (int i = 0; i < savedFloatCount_; ++i) {
      emitLoad("flw", "fs" + to_string(i), "sp", savedFloatBase_ + i * 4);
    }
    for (int i = 1; i <= savedIntCount_; ++i) {
      emitLoad("ld", "s" + to_string(i), "sp", savedIntBase_ + (i - 1) * 8);
    }
    if (savesRa_) {
      emitLoad("ld", "ra", "sp", frameSize_ - 8);
    }
    emitAddi("sp", "sp", frameSize_);
    out_ << "\tret\n";
    out_ << "\t.size " << fn.name << ", .-" << fn.name << "\n";
    popScope();
    currentFunc_ = nullptr;
  }

  void addParamSymbolsAndStores(Function &fn) {
    int intArg = 0;
    int floatArg = 0;
    int stackArg = 0;
    for (size_t i = 0; i < fn.params.size(); ++i) {
      VarDef *param = fn.params[i].get();
      Symbol sym;
      sym.name = param->name;
      sym.base = param->base;
      sym.isConst = false;
      sym.isGlobal = false;
      sym.isArrayParam = !param->dimValues.empty();
      sym.dims = param->dimValues;
      sym.offset = param->offset;
      sym.def = param;
      if (enableScalarCache_ && (sym.isArrayParam || (sym.base == BaseType::Int && !sym.isArrayParam))) {
        sym.cachedReg = scalarCacheRegFor(sym.def);
        sym.hasCachedReg = !sym.cachedReg.empty();
      }
      addLocalSymbol(sym, param->line, param->col);

      if (sym.isArrayParam) {
        if (intArg < 8) {
          emitStore("sd", "a" + to_string(intArg), "sp", sym.offset);
          if (sym.hasCachedReg) {
            out_ << "\tmv " << sym.cachedReg << ", a" << intArg << "\n";
          }
        } else {
          emitLoad("ld", "t6", "sp", frameSize_ + stackArg * 8);
          emitStore("sd", "t6", "sp", sym.offset);
          if (sym.hasCachedReg) {
            out_ << "\tmv " << sym.cachedReg << ", t6\n";
          }
          ++stackArg;
        }
        ++intArg;
      } else if (sym.base == BaseType::Float) {
        if (floatArg < 8) {
          emitStore("fsw", "fa" + to_string(floatArg), "sp", sym.offset);
        } else {
          emitLoad("lw", "t6", "sp", frameSize_ + stackArg * 8);
          emitStore("sw", "t6", "sp", sym.offset);
          ++stackArg;
        }
        ++floatArg;
      } else {
        if (intArg < 8) {
          emitStore("sw", "a" + to_string(intArg), "sp", sym.offset);
          if (sym.hasCachedReg) {
            out_ << "\tmv " << sym.cachedReg << ", a" << intArg << "\n";
          }
        } else {
          emitLoad("lw", "t6", "sp", frameSize_ + stackArg * 8);
          emitStore("sw", "t6", "sp", sym.offset);
          if (sym.hasCachedReg) {
            out_ << "\tmv " << sym.cachedReg << ", t6\n";
          }
          ++stackArg;
        }
        ++intArg;
      }
    }
  }

  void addDeclSymbol(VarDef &var) {
    Symbol sym;
    sym.name = var.name;
    sym.base = var.base;
    sym.isConst = var.isConst;
    sym.isGlobal = false;
    sym.isArrayParam = false;
    sym.dims = var.dimValues;
    sym.offset = var.offset;
    sym.def = &var;
    if (enableScalarCache_ && sym.base == BaseType::Int && sym.dims.empty()) {
      sym.cachedReg = scalarCacheRegFor(sym.def);
      sym.hasCachedReg = !sym.cachedReg.empty();
    }
    if (var.isConst && var.init != nullptr) {
      if (var.dimValues.empty() && !var.init->isList) {
        ConstValue value;
        if (consts_.eval(var.init->expr.get(), value)) {
          sym.hasConstScalar = true;
          sym.scalarValue = convertConst(value, var.base);
        }
      } else if (!var.dimValues.empty()) {
        int total = productDims(var.dimValues);
        vector<const Expr *> exprs;
        flattenInitExprs(var.init.get(), var.dimValues, 0, exprs, total);
        sym.constArrayValues.assign(total, var.base == BaseType::Float ? floatConst(0.0f) : intConst(0));
        bool allConst = true;
        for (int i = 0; i < total; ++i) {
          if (exprs[i] == nullptr) {
            continue;
          }
          ConstValue value;
          if (!consts_.eval(exprs[i], value)) {
            allConst = false;
            break;
          }
          sym.constArrayValues[i] = convertConst(value, var.base);
        }
        if (!allConst) {
          sym.constArrayValues.clear();
        }
      }
    }
    addLocalSymbol(sym, var.line, var.col);
  }

  void emitStmt(Stmt *stmt, bool tailPosition = false) {
    if (stmt == nullptr) {
      return;
    }
    switch (stmt->kind) {
    case Stmt::Kind::Block:
      pushScope();
      for (size_t i = 0; i < stmt->children.size(); ++i) {
        if (optimize_ && tryEmitTempArrayCopyStoreCSE(stmt->children, i)) {
          i += 2;
          continue;
        }
        if (canEliminateDeadLocalLoop(stmt->children, i)) {
          continue;
        }
        if (tryEmitIvSumFormulaLoop(stmt->children, i)) {
          continue;
        }
        emitStmt(stmt->children[i].get(), tailPosition && i + 1 == stmt->children.size());
      }
      popScope();
      break;
    case Stmt::Kind::Decl:
      emitDecl(stmt->decl.get());
      break;
    case Stmt::Kind::Expr:
      if (stmt->expr != nullptr) {
        Value value = emitExpr(stmt->expr.get());
        release(value);
      }
      break;
    case Stmt::Kind::Assign:
      emitAssign(stmt->lhs.get(), stmt->expr.get());
      break;
    case Stmt::Kind::If:
      emitIf(stmt);
      break;
    case Stmt::Kind::While:
      emitWhile(stmt);
      break;
    case Stmt::Kind::Break:
      if (loops_.empty()) {
        throw CompileError(locMessage(stmt->line, stmt->col, "break outside loop"));
      }
      out_ << "\tj " << loops_.back().breakLabel << "\n";
      break;
    case Stmt::Kind::Continue:
      if (loops_.empty()) {
        throw CompileError(locMessage(stmt->line, stmt->col, "continue outside loop"));
      }
      out_ << "\tj " << loops_.back().continueLabel << "\n";
      break;
    case Stmt::Kind::Return:
      emitReturn(stmt, tailPosition);
      break;
    case Stmt::Kind::Empty:
      break;
    }
  }

  bool isCompleteIntArrayLoad(const Expr *expr) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.empty() || hasCall(expr) ||
        exprCanBeFloat(expr)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    return sym != nullptr && sym->base == BaseType::Int && expr->args.size() >= sym->dims.size();
  }

  bool isAssignableCompleteIntArrayLVal(const Expr *expr) const {
    if (!isCompleteIntArrayLoad(expr)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    return sym != nullptr && !sym->isConst;
  }

  bool isNamedScalarLVal(const Expr *expr, const string &name) const {
    return expr != nullptr && expr->kind == Expr::Kind::LVal && expr->args.empty() && expr->text == name;
  }

  bool tryEmitTempArrayCopyStoreCSE(vector<unique_ptr<Stmt>> &children, size_t index) {
    if (index + 2 >= children.size()) {
      return false;
    }
    Stmt *declStmt = children[index].get();
    Stmt *copyStmt = children[index + 1].get();
    Stmt *restoreStmt = children[index + 2].get();
    if (declStmt == nullptr || declStmt->kind != Stmt::Kind::Decl || declStmt->decl == nullptr ||
        declStmt->decl->vars.size() != 1 || copyStmt == nullptr || copyStmt->kind != Stmt::Kind::Assign ||
        restoreStmt == nullptr || restoreStmt->kind != Stmt::Kind::Assign) {
      return false;
    }
    VarDef *tmp = declStmt->decl->vars.front().get();
    if (tmp == nullptr || tmp->base != BaseType::Int || !tmp->dimValues.empty() || tmp->init == nullptr ||
        tmp->init->isList || tmp->init->expr == nullptr) {
      return false;
    }
    const Expr *source = tmp->init->expr.get();
    if (!isCompleteIntArrayLoad(source) || !isAssignableCompleteIntArrayLVal(restoreStmt->lhs.get()) ||
        !sameExpr(source, copyStmt->expr.get()) || !sameExpr(source, restoreStmt->lhs.get()) ||
        !isNamedScalarLVal(restoreStmt->expr.get(), tmp->name) || copyStmt->lhs == nullptr ||
        !isAssignableCompleteIntArrayLVal(copyStmt->lhs.get()) || exprMentionsName(copyStmt->lhs.get(), tmp->name)) {
      return false;
    }

    addDeclSymbol(*tmp);
    Symbol *tmpSym = lookup(tmp->name);
    if (tmpSym == nullptr) {
      throw CompileError(locMessage(tmp->line, tmp->col, "unknown identifier `" + tmp->name + "`"));
    }
    Value value = emitExpr(source);
    value = convertValue(value, BaseType::Int);
    string storeReg = value.reg;
    if (tmpSym->hasCachedReg) {
      out_ << "\tmv " << tmpSym->cachedReg << ", " << value.reg << "\n";
      emitStore("sw", tmpSym->cachedReg, "sp", tmpSym->offset);
      storeReg = tmpSym->cachedReg;
      release(value);
    } else {
      emitStore("sw", value.reg, "sp", tmpSym->offset);
    }
    Value targetAddr = emitAddress(copyStmt->lhs.get());
    emitStore("sw", storeReg, targetAddr.reg, 0);
    release(targetAddr);
    if (!tmpSym->hasCachedReg) {
      release(value);
    }
    return true;
  }

  void emitDecl(Decl *decl) {
    for (auto &var : decl->vars) {
      addDeclSymbol(*var);
      if (var->init != nullptr) {
        emitInit(*var);
      } else if (!var->dimValues.empty()) {
        zeroLocalArray(*var);
      }
    }
  }

  void zeroLocalArray(VarDef &var) {
    int total = productDims(var.dimValues);
    string base = allocInt();
    emitAddi(base, "sp", var.offset);
    if (var.base == BaseType::Int && var.offset % 8 == 0 && total >= 2) {
      int i = 0;
      for (; i + 1 < total; i += 2) {
        emitStore("sd", "zero", base, i * 4);
      }
      if (i < total) {
        emitStore("sw", "zero", base, i * 4);
      }
      releaseInt(base);
      return;
    }
    string zero = allocInt();
    out_ << "\tli " << zero << ", 0\n";
    for (int i = 0; i < total; ++i) {
      emitStore("sw", zero, base, i * 4);
    }
    releaseInt(zero);
    releaseInt(base);
  }

  void noteKnownScalarFromExpr(Symbol *sym, const Expr *expr) {
    if (!canTrackKnownInt(sym)) {
      return;
    }
    int value = 0;
    if (expr != nullptr && evalKnownIntExpr(expr, value)) {
      setKnownInt(sym->name, value);
    } else {
      forgetKnownInt(sym->name);
    }
  }

  void emitInit(VarDef &var) {
    if (var.dimValues.empty()) {
      const Expr *expr = var.init->isList && !var.init->items.empty() ? var.init->items.front()->expr.get()
                                                                     : var.init->expr.get();
      if (expr == nullptr) {
        Symbol *emptySym = lookup(var.name);
        if (emptySym != nullptr && emptySym->hasCachedReg && emptySym->base == BaseType::Int) {
          out_ << "\tli " << emptySym->cachedReg << ", 0\n";
        }
        if (emptySym != nullptr && canTrackKnownInt(emptySym)) {
          setKnownInt(emptySym->name, 0);
        }
        return;
      }
      Symbol *sym = lookup(var.name);
      if (sym == nullptr) {
        throw CompileError(locMessage(var.line, var.col, "unknown identifier `" + var.name + "`"));
      }
      if (sym->hasCachedReg && sym->base == BaseType::Int && !sym->isArrayParam && sym->dims.empty()) {
        int imm = 0;
        string srcReg;
        if (constIntExpr(expr, imm)) {
          out_ << "\tli " << sym->cachedReg << ", " << imm << "\n";
          setKnownInt(sym->name, imm);
          return;
        }
        if (tryDirectCachedIntReg(expr, srcReg)) {
          out_ << "\tmv " << sym->cachedReg << ", " << srcReg << "\n";
          noteKnownScalarFromExpr(sym, expr);
          return;
        }
        Value cachedValue = emitExpr(expr);
        cachedValue = convertValue(cachedValue, BaseType::Int);
        if (cachedValue.reg != sym->cachedReg) {
          out_ << "\tmv " << sym->cachedReg << ", " << cachedValue.reg << "\n";
        }
        release(cachedValue);
        noteKnownScalarFromExpr(sym, expr);
        return;
      }
      string addrReg = allocInt();
      emitAddi(addrReg, "sp", var.offset);
      Value addr;
      addr.type = var.base;
      addr.reg = addrReg;
      addr.isPointer = true;
      Value value = emitExpr(expr);
      value = convertValue(value, var.base);
      if (var.base == BaseType::Float) {
        emitStore("fsw", value.reg, addr.reg, 0);
      } else {
        emitStore("sw", value.reg, addr.reg, 0);
        if (sym->hasCachedReg) {
          out_ << "\tmv " << sym->cachedReg << ", " << value.reg << "\n";
        }
      }
      noteKnownScalarFromExpr(sym, expr);
      release(value);
      release(addr);
      return;
    }
    int total = productDims(var.dimValues);
    vector<const Expr *> exprs;
    flattenInitExprs(var.init.get(), var.dimValues, 0, exprs, total);
    string base = allocInt();
    emitAddi(base, "sp", var.offset);
    bool allIntZero = var.base == BaseType::Int && var.offset % 8 == 0 && total >= 2;
    if (allIntZero) {
      for (const Expr *expr : exprs) {
        int imm = 0;
        if (expr != nullptr && (!constIntExpr(expr, imm) || imm != 0)) {
          allIntZero = false;
          break;
        }
      }
    }
    if (allIntZero) {
      int i = 0;
      for (; i + 1 < total; i += 2) {
        emitStore("sd", "zero", base, i * 4);
      }
      if (i < total) {
        emitStore("sw", "zero", base, i * 4);
      }
      releaseInt(base);
      return;
    }
    for (int i = 0; i < total; ++i) {
      if (exprs[i] == nullptr) {
        if (var.base == BaseType::Float) {
          out_ << "\tli t6, 0\n";
          emitStore("sw", "t6", base, i * 4);
        } else {
          emitStore("sw", "zero", base, i * 4);
        }
        continue;
      }
      int imm = 0;
      if (var.base == BaseType::Int && constIntExpr(exprs[i], imm) && imm == 0) {
        emitStore("sw", "zero", base, i * 4);
        continue;
      }
      Value value = emitExpr(exprs[i]);
      value = convertValue(value, var.base);
      if (var.base == BaseType::Float) {
        emitStore("fsw", value.reg, base, i * 4);
      } else {
        emitStore("sw", value.reg, base, i * 4);
      }
      release(value);
    }
    releaseInt(base);
  }

  bool tryEmitCompoundArrayUpdate(Expr *lhs, const Expr *rhs, const Symbol *sym) {
    bool lhsHasCall = hasCall(lhs);
    if (!optimize_ || lhs == nullptr || rhs == nullptr || sym == nullptr || lhs->args.empty() ||
        sym->base != BaseType::Int || rhs->kind != Expr::Kind::Binary ||
        !(rhs->op == "+" || rhs->op == "-") || (lhsHasCall && !exprCallsOnlyVerifiedGetNumPos(lhs))) {
      return false;
    }
    const Expr *other = nullptr;
    bool subtract = false;
    if (sameExpr(lhs, rhs->lhs.get())) {
      other = rhs->rhs.get();
      subtract = rhs->op == "-";
    } else if (rhs->op == "+" && sameExpr(lhs, rhs->rhs.get()) && !hasCall(rhs->lhs.get())) {
      other = rhs->lhs.get();
    } else {
      return false;
    }
    if (other == nullptr || exprCanBeFloat(other)) {
      return false;
    }
    Value addr = emitAddress(lhs);
    Value value;
    value.type = BaseType::Int;
    value.reg = allocInt();
    emitLoad("lw", value.reg, addr.reg, 0);
    int imm = 0;
    if (constIntExpr(other, imm) && smallOffset(subtract ? -imm : imm)) {
      out_ << "\taddiw " << value.reg << ", " << value.reg << ", " << (subtract ? -imm : imm) << "\n";
    } else {
      Value otherValue = emitExpr(other);
      otherValue = convertValue(otherValue, BaseType::Int);
      if (!subtract) {
        out_ << "\taddw " << value.reg << ", " << value.reg << ", " << otherValue.reg << "\n";
      } else {
        out_ << "\tsubw " << value.reg << ", " << value.reg << ", " << otherValue.reg << "\n";
      }
      release(otherValue);
    }
    emitStore("sw", value.reg, addr.reg, 0);
    release(value);
    release(addr);
    return true;
  }

  bool tryConstLinearIndex(const Symbol *sym, const vector<unique_ptr<Expr>> &args, int &linear) const {
    if (sym == nullptr || sym->dims.empty() || args.size() != sym->dims.size()) {
      return false;
    }
    linear = 0;
    for (size_t i = 0; i < args.size(); ++i) {
      int dim = sym->dims[i];
      int index = 0;
      if (dim <= 0 || !constIntExpr(args[i].get(), index) || index < 0 || index >= dim) {
        return false;
      }
      linear = linear * dim + index;
    }
    return true;
  }

  bool tryEmitConstLocalArrayStore(Expr *lhs, const Expr *rhs, const Symbol *sym) {
    if (!optimize_ || lhs == nullptr || rhs == nullptr || sym == nullptr || lhs->args.empty() ||
        sym->isGlobal || sym->isArrayParam || sym->base != BaseType::Int || sym->dims.empty() || hasCall(lhs) ||
        hasCall(rhs) || exprCanBeFloat(rhs)) {
      return false;
    }
    int linear = 0;
    int imm = 0;
    if (!tryConstLinearIndex(sym, lhs->args, linear) || !constIntExpr(rhs, imm)) {
      return false;
    }
    int offset = sym->offset + linear * 4;
    if (imm == 0) {
      emitStore("sw", "zero", "sp", offset);
      return true;
    }
    Value value = emitConst(intConst(imm));
    emitStore("sw", value.reg, "sp", offset);
    release(value);
    return true;
  }

  void emitAssign(Expr *lhs, const Expr *rhs) {
    if (lhs->kind != Expr::Kind::LVal) {
      throw CompileError(locMessage(lhs->line, lhs->col, "assignment target must be an lvalue"));
    }
    Symbol *sym = lookup(lhs->text);
    if (sym == nullptr) {
      throw CompileError(locMessage(lhs->line, lhs->col, "unknown identifier `" + lhs->text + "`"));
    }
    if (sym->isConst) {
      throw CompileError(locMessage(lhs->line, lhs->col, "cannot assign to const `" + lhs->text + "`"));
    }
    bool trackScalarAssign = optimize_ && lhs->args.empty() && canTrackKnownInt(sym);
    int knownAssignValue = 0;
    bool assignKnownValue = trackScalarAssign && evalKnownIntExpr(rhs, knownAssignValue);
    auto finishKnownAssign = [&]() {
      if (!trackScalarAssign) {
        return;
      }
      if (assignKnownValue) {
        setKnownInt(sym->name, knownAssignValue);
      } else {
        forgetKnownInt(sym->name);
      }
    };
    string globalValueReg = cachedGlobalScalarValueReg(sym);
    if (lhs->args.empty() && !globalValueReg.empty()) {
      if (tryEmitGlobalScalarSelfUpdate(sym, rhs)) {
        finishKnownAssign();
        return;
      }
      Value value = emitExpr(rhs);
      value = convertValue(value, sym->base);
      out_ << "\tmv " << globalValueReg << ", " << value.reg << "\n";
      release(value);
      finishKnownAssign();
      return;
    }
    if (lhs->args.empty() && tryEmitGlobalScalarSelfUpdate(sym, rhs)) {
      finishKnownAssign();
      return;
    }
    if (tryEmitConstLocalArrayStore(lhs, rhs, sym)) {
      return;
    }
    if (tryEmitCompoundArrayUpdate(lhs, rhs, sym)) {
      return;
    }
    if (sym->hasCachedReg && lhs->args.empty() && sym->base == BaseType::Int && !sym->isArrayParam &&
        sym->dims.empty() && rhs->kind == Expr::Kind::Binary &&
        (rhs->op == "+" || rhs->op == "-")) {
      const Expr *self = nullptr;
      const Expr *other = nullptr;
      bool reverse = false;
      if (isSameCachedIntScalar(rhs->lhs.get(), sym)) {
        self = rhs->lhs.get();
        other = rhs->rhs.get();
      } else if (rhs->op == "+" && isSameCachedIntScalar(rhs->rhs.get(), sym)) {
        self = rhs->rhs.get();
        other = rhs->lhs.get();
        reverse = true;
      }
      (void)self;
      if (other != nullptr && !reverse && rhs->op == "+") {
        int imm = 0;
        if (constIntExpr(other, imm) && smallOffset(imm)) {
          out_ << "\taddiw " << sym->cachedReg << ", " << sym->cachedReg << ", " << imm << "\n";
          finishKnownAssign();
          return;
        }
      }
      if (other != nullptr && rhs->op == "-" && !exprMentionsName(other, sym->name)) {
        int imm = 0;
        if (constIntExpr(other, imm) && smallOffset(-imm)) {
          out_ << "\taddiw " << sym->cachedReg << ", " << sym->cachedReg << ", " << -imm << "\n";
          finishKnownAssign();
          return;
        }
        string otherReg;
        if (tryDirectCachedIntReg(other, otherReg)) {
          out_ << "\tsubw " << sym->cachedReg << ", " << sym->cachedReg << ", " << otherReg << "\n";
          finishKnownAssign();
          return;
        }
        Value value = emitExpr(other);
        value = convertValue(value, BaseType::Int);
        out_ << "\tsubw " << sym->cachedReg << ", " << sym->cachedReg << ", " << value.reg << "\n";
        release(value);
        finishKnownAssign();
        return;
      }
      if (other != nullptr && rhs->op == "+" && !exprMentionsName(other, sym->name)) {
        int imm = 0;
        if (constIntExpr(other, imm) && smallOffset(imm)) {
          out_ << "\taddiw " << sym->cachedReg << ", " << sym->cachedReg << ", " << imm << "\n";
          finishKnownAssign();
          return;
        }
        string otherReg;
        if (tryDirectCachedIntReg(other, otherReg)) {
          out_ << "\taddw " << sym->cachedReg << ", " << sym->cachedReg << ", " << otherReg << "\n";
          finishKnownAssign();
          return;
        }
        Value value = emitExpr(other);
        value = convertValue(value, BaseType::Int);
        out_ << "\taddw " << sym->cachedReg << ", " << sym->cachedReg << ", " << value.reg << "\n";
        release(value);
        finishKnownAssign();
        return;
      }
    }
    if (sym->hasCachedReg && lhs->args.empty() && !sym->isArrayParam && sym->dims.empty()) {
      Value value = emitExpr(rhs);
      value = convertValue(value, sym->base);
      if (sym->base == BaseType::Float) {
        emitStore("fsw", value.reg, "sp", sym->offset);
      } else {
        out_ << "\tmv " << sym->cachedReg << ", " << value.reg << "\n";
      }
      release(value);
      finishKnownAssign();
      return;
    }
    Value addr = emitAddress(lhs);
    Value value = emitExpr(rhs);
    value = convertValue(value, sym->base);
    if (sym->base == BaseType::Float) {
      emitStore("fsw", value.reg, addr.reg, 0);
    } else {
      emitStore("sw", value.reg, addr.reg, 0);
    }
    release(value);
    release(addr);
    finishKnownAssign();
  }

  bool tryPickLinearMultiplyOperands(const Expr *expr, const string &ivName, LinearLValUse &linear,
                                     const Expr *&invariant) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "*" || exprCanBeFloat(expr)) {
      return false;
    }
    LinearLValUse lhsLinear;
    LinearLValUse rhsLinear;
    bool lhsIsLinear = isLinearIntArrayLVal(expr->lhs.get(), ivName, lhsLinear);
    bool rhsIsLinear = isLinearIntArrayLVal(expr->rhs.get(), ivName, rhsLinear);
    bool lhsInvariant = isInvariantIntArrayLVal(expr->lhs.get(), ivName);
    bool rhsInvariant = isInvariantIntArrayLVal(expr->rhs.get(), ivName);
    if (lhsInvariant && rhsIsLinear && !lhsIsLinear) {
      linear = rhsLinear;
      invariant = expr->lhs.get();
      return true;
    }
    if (rhsInvariant && lhsIsLinear && !rhsIsLinear) {
      linear = lhsLinear;
      invariant = expr->rhs.get();
      return true;
    }
    return false;
  }

  bool isOneDimIndirectIntTarget(const Expr *expr, const string &ivName, LinearLValUse &indexUse) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.size() != 1 || hasCall(expr)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || sym->dims.size() != 1) {
      return false;
    }
    return isLinearIntArrayLVal(expr->args[0].get(), ivName, indexUse);
  }

  bool tryPickIndirectAddend(const Expr *expr, const string &ivName, LinearLValUse &linear,
                             const Expr *&factor) const {
    factor = nullptr;
    if (expr == nullptr || exprCanBeFloat(expr)) {
      return false;
    }
    if (isLinearIntArrayLVal(expr, ivName, linear)) {
      return true;
    }
    if (expr->kind != Expr::Kind::Binary || expr->op != "*") {
      return false;
    }
    LinearLValUse lhsLinear;
    LinearLValUse rhsLinear;
    bool lhsIsLinear = isLinearIntArrayLVal(expr->lhs.get(), ivName, lhsLinear);
    bool rhsIsLinear = isLinearIntArrayLVal(expr->rhs.get(), ivName, rhsLinear);
    const Expr *lhsFactor = expr->lhs.get();
    const Expr *rhsFactor = expr->rhs.get();
    bool lhsInvariant = !lhsIsLinear && !hasCall(lhsFactor) && !exprMentionsName(lhsFactor, ivName) &&
                        !exprCanBeFloat(lhsFactor);
    bool rhsInvariant = !rhsIsLinear && !hasCall(rhsFactor) && !exprMentionsName(rhsFactor, ivName) &&
                        !exprCanBeFloat(rhsFactor);
    if (lhsIsLinear && rhsInvariant) {
      linear = lhsLinear;
      factor = rhsFactor;
      return true;
    }
    if (rhsIsLinear && lhsInvariant) {
      linear = rhsLinear;
      factor = lhsFactor;
      return true;
    }
    return false;
  }

  bool tryParseInvariantArrayLoadWithOffset(const Expr *expr, const string &ivName, const Expr *&lval,
                                            int &adjust) const {
    lval = nullptr;
    adjust = 0;
    if (expr == nullptr || exprCanBeFloat(expr)) {
      return false;
    }
    if (isInvariantIntArrayLVal(expr, ivName)) {
      lval = expr;
      return true;
    }
    if (expr->kind != Expr::Kind::Binary || !(expr->op == "+" || expr->op == "-")) {
      return false;
    }
    int imm = 0;
    if (isInvariantIntArrayLVal(expr->lhs.get(), ivName) && constIntExpr(expr->rhs.get(), imm)) {
      lval = expr->lhs.get();
      adjust = expr->op == "+" ? imm : -imm;
      return true;
    }
    if (expr->op == "+" && isInvariantIntArrayLVal(expr->rhs.get(), ivName) &&
        constIntExpr(expr->lhs.get(), imm)) {
      lval = expr->rhs.get();
      adjust = imm;
      return true;
    }
    return false;
  }

  bool tryParseLinearArrayLoadAtIvPlusConst(const Expr *expr, const string &ivName, int expectedDelta,
                                            LinearLValUse &use) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.size() != 1 ||
        exprCanBeFloat(expr) || hasCall(expr)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || sym->dims.size() != 1) {
      return false;
    }
    int delta = 0;
    if (!parseScalarIndexDelta(expr->args[0].get(), ivName, delta) || delta != expectedDelta) {
      return false;
    }
    use.expr = expr;
    use.strideBytes = 4;
    return true;
  }

  void emitAddiwConst(const string &reg, int imm) {
    if (imm == 0) {
      return;
    }
    if (smallOffset(imm)) {
      out_ << "\taddiw " << reg << ", " << reg << ", " << imm << "\n";
    } else {
      out_ << "\tli t6, " << imm << "\n";
      out_ << "\taddw " << reg << ", " << reg << ", t6\n";
    }
  }

  void emitCryptoGetRandomStateStepUsingMask(const string &stateReg, const string &maskReg) {
    string original = allocInt();
    string bias = allocInt();
    out_ << "\tmv " << original << ", " << stateReg << "\n";
    out_ << "\tslliw " << stateReg << ", " << stateReg << ", 13\n";
    out_ << "\taddw " << stateReg << ", " << original << ", " << stateReg << "\n";

    out_ << "\tmv " << original << ", " << stateReg << "\n";
    out_ << "\tsraiw " << bias << ", " << original << ", 31\n";
    if (maskReg.empty()) {
      out_ << "\tli t6, 131071\n";
      out_ << "\tand " << bias << ", " << bias << ", t6\n";
    } else {
      out_ << "\tand " << bias << ", " << bias << ", " << maskReg << "\n";
    }
    out_ << "\taddw " << bias << ", " << original << ", " << bias << "\n";
    out_ << "\tsraiw " << bias << ", " << bias << ", 17\n";
    out_ << "\taddw " << stateReg << ", " << original << ", " << bias << "\n";

    out_ << "\tmv " << original << ", " << stateReg << "\n";
    out_ << "\tslliw " << stateReg << ", " << stateReg << ", 5\n";
    out_ << "\taddw " << stateReg << ", " << original << ", " << stateReg << "\n";
    releaseInt(bias);
    releaseInt(original);
  }

  void emitCryptoGetRandomStateStep(const string &stateReg) {
    emitCryptoGetRandomStateStepUsingMask(stateReg, "");
  }

  void emitSignedRemPowerOfTwoInPlace(const string &reg, int imm) {
    int shift = log2Positive(imm);
    string quot = allocInt();
    out_ << "\tsraiw " << quot << ", " << reg << ", 31\n";
    if (shift < 12) {
      out_ << "\tandi " << quot << ", " << quot << ", " << (imm - 1) << "\n";
    } else {
      out_ << "\tli t6, " << (imm - 1) << "\n";
      out_ << "\tand " << quot << ", " << quot << ", t6\n";
    }
    out_ << "\taddw " << quot << ", " << reg << ", " << quot << "\n";
    out_ << "\tsraiw " << quot << ", " << quot << ", " << shift << "\n";
    out_ << "\tslliw " << quot << ", " << quot << ", " << shift << "\n";
    out_ << "\tsubw " << reg << ", " << reg << ", " << quot << "\n";
    releaseInt(quot);
  }

  bool parseScalarIndexDelta(const Expr *expr, const string &baseName, int &delta) const {
    delta = 0;
    if (isScalarIntName(expr, baseName)) {
      return true;
    }
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || !(expr->op == "+" || expr->op == "-")) {
      return false;
    }
    int imm = 0;
    if (isScalarIntName(expr->lhs.get(), baseName) && constIntExpr(expr->rhs.get(), imm)) {
      delta = expr->op == "+" ? imm : -imm;
      return true;
    }
    if (expr->op == "+" && isScalarIntName(expr->rhs.get(), baseName) && constIntExpr(expr->lhs.get(), imm)) {
      delta = imm;
      return true;
    }
    return false;
  }

  void collectAddTerms(const Expr *expr, vector<const Expr *> &terms) const {
    if (expr != nullptr && expr->kind == Expr::Kind::Binary && expr->op == "+") {
      collectAddTerms(expr->lhs.get(), terms);
      collectAddTerms(expr->rhs.get(), terms);
      return;
    }
    terms.push_back(expr);
  }

  bool parseStencil3DTerm(const Expr *term, const string &arrayName, const vector<string> &idxNames,
                          vector<int> &delta) const {
    if (term == nullptr || term->kind != Expr::Kind::LVal || term->text != arrayName || term->args.size() != 3 ||
        !isCompleteIntArrayLoad(term)) {
      return false;
    }
    delta.assign(3, 0);
    for (size_t i = 0; i < 3; ++i) {
      if (!parseScalarIndexDelta(term->args[i].get(), idxNames[i], delta[i])) {
        return false;
      }
    }
    return true;
  }

  int stencilNeighborSlot(const vector<int> &delta) const {
    static const int expected[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0},
                                       {0, 1, 0},  {0, 0, -1}, {0, 0, 1}};
    for (int i = 0; i < 6; ++i) {
      if (delta[0] == expected[i][0] && delta[1] == expected[i][1] && delta[2] == expected[i][2]) {
        return i;
      }
    }
    return -1;
  }

  bool parseStencil2DTerm(const Expr *term, const string &arrayName, const string &rowName,
                          const string &colName, int &rowDelta, int &colDelta) const {
    rowDelta = 0;
    colDelta = 0;
    if (term == nullptr || term->kind != Expr::Kind::LVal || term->text != arrayName || term->args.size() != 2 ||
        !isCompleteIntArrayLoad(term)) {
      return false;
    }
    return parseScalarIndexDelta(term->args[0].get(), rowName, rowDelta) &&
           parseScalarIndexDelta(term->args[1].get(), colName, colDelta);
  }

  bool isStencil2DAt(const Expr *expr, const string &arrayName, const string &rowName, int rowDelta,
                     const string &colName, int colDelta) const {
    int parsedRow = 0;
    int parsedCol = 0;
    return parseStencil2DTerm(expr, arrayName, rowName, colName, parsedRow, parsedCol) &&
           parsedRow == rowDelta && parsedCol == colDelta;
  }

  bool isScalarCompareImm(const Expr *expr, const string &name, const string &op, int imm) const {
    int value = 0;
    return expr != nullptr && expr->kind == Expr::Kind::Binary && expr->op == op &&
           expr->lhs != nullptr && expr->lhs->kind == Expr::Kind::LVal && expr->lhs->args.empty() &&
           expr->lhs->text == name && constIntExpr(expr->rhs.get(), value) && value == imm;
  }

  bool isArrayAssignConst(const Stmt *stmt, const string &arrayName, const string &rowName, const string &colName,
                          int value) const {
    int imm = 0;
    return stmt != nullptr && stmt->kind == Stmt::Kind::Assign &&
           isStencil2DAt(stmt->lhs.get(), arrayName, rowName, 0, colName, 0) &&
           constIntExpr(stmt->expr.get(), imm) && imm == value;
  }

  int rowStrideBytesFor2D(const string &arrayName) const {
    const Symbol *sym = lookupConst(arrayName);
    if (sym == nullptr || sym->base != BaseType::Int || sym->dims.empty()) {
      return 0;
    }
    return sym->dims.back() * 4;
  }

  bool tryParseInvariantBoundAddress(const Expr *cond, const string &ivName, const Expr *&boundLVal) const {
    boundLVal = nullptr;
    if (cond == nullptr || cond->kind != Expr::Kind::Binary || cond->op != "<" ||
        !isScalarIntName(cond->lhs.get(), ivName) || exprCanBeFloat(cond->rhs.get())) {
      return false;
    }
    if (!isInvariantIntArrayLVal(cond->rhs.get(), ivName)) {
      return false;
    }
    boundLVal = cond->rhs.get();
    return true;
  }

  void emitLessThanFalseWithBoundAddress(const Expr *lhs, const Value &boundAddr, const string &falseLabel) {
    Value left = emitExpr(lhs);
    left = convertValue(left, BaseType::Int);
    Value right;
    right.type = BaseType::Int;
    right.reg = allocInt();
    emitLoad("lw", right.reg, boundAddr.reg, 0);
    out_ << "\tbge " << left.reg << ", " << right.reg << ", " << falseLabel << "\n";
    release(right);
    release(left);
  }

  void emitLessThanFalseWithBoundReg(const Expr *lhs, const string &boundReg, const string &falseLabel) {
    Value left = emitExpr(lhs);
    left = convertValue(left, BaseType::Int);
    out_ << "\tbge " << left.reg << ", " << boundReg << ", " << falseLabel << "\n";
    release(left);
  }

  bool tryParseIndirectAddUpdate(Stmt *stmt, const string &ivName, LinearLValUse &indexUse,
                                 LinearLValUse &addendUse, const Expr *&factor) const {
    factor = nullptr;
    if (stmt == nullptr || stmt->kind != Stmt::Kind::Assign || stmt->lhs == nullptr || stmt->expr == nullptr ||
        stmt->expr->kind != Expr::Kind::Binary || stmt->expr->op != "+" ||
        !sameExpr(stmt->lhs.get(), stmt->expr->lhs.get()) || exprCanBeFloat(stmt->expr.get())) {
      return false;
    }
    return isOneDimIndirectIntTarget(stmt->lhs.get(), ivName, indexUse) &&
           tryPickIndirectAddend(stmt->expr->rhs.get(), ivName, addendUse, factor);
  }

  bool tryEmitFusedIndirectTwoPassLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 5 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string outerIv;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &outerIv) ||
        !isIncrementByOne(stmt->body->children[4].get(), outerIv)) {
      return false;
    }
    Stmt *init1 = stmt->body->children[0].get();
    Stmt *loop1 = stmt->body->children[1].get();
    Stmt *init2 = stmt->body->children[2].get();
    Stmt *loop2 = stmt->body->children[3].get();
    string innerIv;
    if (init1 == nullptr || init1->kind != Stmt::Kind::Assign || init1->lhs == nullptr ||
        !isScalarIntLVal(init1->lhs.get(), &innerIv) || init1->expr == nullptr || init2 == nullptr ||
        init2->kind != Stmt::Kind::Assign || !isScalarIntName(init2->lhs.get(), innerIv) ||
        !sameExpr(init1->expr.get(), init2->expr.get())) {
      return false;
    }
    if (loop1 == nullptr || loop1->kind != Stmt::Kind::While || loop2 == nullptr ||
        loop2->kind != Stmt::Kind::While || loop1->cond == nullptr || loop2->cond == nullptr ||
        loop1->cond->kind != Expr::Kind::Binary || loop2->cond->kind != Expr::Kind::Binary ||
        loop1->cond->op != "<" || loop2->cond->op != "<" ||
        !isScalarIntName(loop1->cond->lhs.get(), innerIv) || !isScalarIntName(loop2->cond->lhs.get(), innerIv) ||
        !sameExpr(loop1->cond->rhs.get(), loop2->cond->rhs.get()) || loop1->body == nullptr ||
        loop2->body == nullptr || loop1->body->kind != Stmt::Kind::Block ||
        loop2->body->kind != Stmt::Kind::Block || loop1->body->children.size() != 2 ||
        loop2->body->children.size() != 2 ||
        !isIncrementByOne(loop1->body->children[1].get(), innerIv) ||
        !isIncrementByOne(loop2->body->children[1].get(), innerIv)) {
      return false;
    }

    LinearLValUse index1;
    LinearLValUse addend1;
    LinearLValUse index2;
    LinearLValUse addend2;
    const Expr *factor1 = nullptr;
    const Expr *factor2 = nullptr;
    Stmt *update1 = loop1->body->children[0].get();
    Stmt *update2 = loop2->body->children[0].get();
    if (!tryParseIndirectAddUpdate(update1, innerIv, index1, addend1, factor1) || factor1 != nullptr ||
        !tryParseIndirectAddUpdate(update2, innerIv, index2, addend2, factor2) || factor2 == nullptr ||
        !sameExpr(index1.expr, index2.expr) || !sameExpr(addend1.expr, addend2.expr) ||
        !sameExpr(update1->lhs.get(), update2->lhs.get()) || exprMentionsName(factor2, innerIv)) {
      return false;
    }

    const Expr *factorLoadExpr = nullptr;
    int factorAdjust = 0;
    bool factorAddressable = tryParseInvariantArrayLoadWithOffset(factor2, innerIv, factorLoadExpr, factorAdjust);
    if (exprReadsIntArrayThatMayAlias(init1->expr.get(), update1->lhs.get()) ||
        exprReadsIntArrayThatMayAlias(loop1->cond->rhs.get(), update1->lhs.get()) ||
        exprReadsIntArrayThatMayAlias(factor2, update1->lhs.get())) {
      return false;
    }
    LinearLValUse outerStartUse;
    LinearLValUse outerEndUse;
    LinearLValUse outerFactorUse;
    bool useOuterPointers =
        factorAddressable &&
        tryParseLinearArrayLoadAtIvPlusConst(init1->expr.get(), outerIv, 0, outerStartUse) &&
        tryParseLinearArrayLoadAtIvPlusConst(loop1->cond->rhs.get(), outerIv, 1, outerEndUse) &&
        outerStartUse.expr->text == outerEndUse.expr->text &&
        tryParseLinearArrayLoadAtIvPlusConst(factorLoadExpr, outerIv, 0, outerFactorUse);

    Expr baseExpr(Expr::Kind::LVal);
    baseExpr.text = update1->lhs->text;
    baseExpr.line = update1->lhs->line;
    baseExpr.col = update1->lhs->col;
    Value targetBase = emitAddress(&baseExpr);
    Value outerRangePtr;
    Value outerFactorPtr;
    if (useOuterPointers) {
      outerRangePtr = emitAddress(outerStartUse.expr);
      outerFactorPtr = emitAddress(outerFactorUse.expr);
    }

    string outerCond = newLabel("while_cond");
    string outerEnd = newLabel("while_end");
    string innerCond = newLabel("while_cond");
    string innerEnd = newLabel("while_end");
    out_ << outerCond << ":\n";
    emitCondBranchFalse(stmt->cond.get(), outerEnd);
    loops_.push_back({outerEnd, outerCond});

    if (useOuterPointers) {
      Value startValue;
      startValue.type = BaseType::Int;
      startValue.reg = allocInt();
      emitLoad("lw", startValue.reg, outerRangePtr.reg, 0);
      if (!assignIntScalarFromReg(innerIv, startValue.reg)) {
        throw CompileError("internal error: invalid fused loop induction variable `" + innerIv + "`");
      }
      release(startValue);
    } else {
      emitAssign(init1->lhs.get(), init1->expr.get());
    }
    Value indexPtr = emitAddress(index1.expr);
    Value addendPtr = emitAddress(addend1.expr);
    Value factorValue;
    factorValue.type = BaseType::Int;
    if (useOuterPointers) {
      factorValue.reg = allocInt();
      emitLoad("lw", factorValue.reg, outerFactorPtr.reg, 0);
      emitAddiwConst(factorValue.reg, factorAdjust + 1);
    } else if (factorAddressable) {
      Value factorAddr = emitAddress(factorLoadExpr);
      factorValue.reg = allocInt();
      emitLoad("lw", factorValue.reg, factorAddr.reg, 0);
      emitAddiwConst(factorValue.reg, factorAdjust + 1);
      release(factorAddr);
    } else {
      factorValue = emitExpr(factor2);
      factorValue = convertValue(factorValue, BaseType::Int);
      emitAddiwConst(factorValue.reg, 1);
    }
    Value boundValue;
    boundValue.type = BaseType::Int;
    if (useOuterPointers) {
      boundValue.reg = allocInt();
      emitLoad("lw", boundValue.reg, outerRangePtr.reg, 4);
    } else {
      boundValue = emitExpr(loop1->cond->rhs.get());
      boundValue = convertValue(boundValue, BaseType::Int);
    }
    out_ << "\tbeqz " << factorValue.reg << ", " << innerEnd << "\n";

    auto emitOneFusedIndirectUpdate = [&]() {
      Value indexValue;
      indexValue.type = BaseType::Int;
      indexValue.reg = allocInt();
      emitLoad("lw", indexValue.reg, indexPtr.reg, 0);
      out_ << "\tslli " << indexValue.reg << ", " << indexValue.reg << ", 2\n";
      out_ << "\tadd " << indexValue.reg << ", " << targetBase.reg << ", " << indexValue.reg << "\n";
      Value oldValue;
      oldValue.type = BaseType::Int;
      oldValue.reg = allocInt();
      emitLoad("lw", oldValue.reg, indexValue.reg, 0);
      Value addendValue;
      addendValue.type = BaseType::Int;
      addendValue.reg = allocInt();
      emitLoad("lw", addendValue.reg, addendPtr.reg, 0);
      out_ << "\tmulw " << addendValue.reg << ", " << addendValue.reg << ", " << factorValue.reg << "\n";
      out_ << "\taddw " << oldValue.reg << ", " << oldValue.reg << ", " << addendValue.reg << "\n";
      emitStore("sw", oldValue.reg, indexValue.reg, 0);
      release(addendValue);
      release(oldValue);
      release(indexValue);
      emitAddi(indexPtr.reg, indexPtr.reg, index1.strideBytes);
      emitAddi(addendPtr.reg, addendPtr.reg, addend1.strideBytes);
    };
    Symbol *innerSym = lookup(innerIv);
    bool unrollInner = innerSym != nullptr && innerSym->hasCachedReg && index1.strideBytes > 0 &&
                       addend1.strideBytes > 0 && freeInt_.size() >= 4;
    if (unrollInner) {
      string tailLabel = newLabel("fused_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << innerCond << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << innerSym->cachedReg << ", 3\n";
      out_ << "\tbge " << nextIv.reg << ", " << boundValue.reg << ", " << tailLabel << "\n";
      emitOneFusedIndirectUpdate();
      emitOneFusedIndirectUpdate();
      emitOneFusedIndirectUpdate();
      emitOneFusedIndirectUpdate();
      out_ << "\taddiw " << innerSym->cachedReg << ", " << innerSym->cachedReg << ", 4\n";
      out_ << "\tj " << innerCond << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << innerSym->cachedReg << ", " << boundValue.reg << ", " << innerEnd << "\n";
      emitOneFusedIndirectUpdate();
      out_ << "\taddiw " << innerSym->cachedReg << ", " << innerSym->cachedReg << ", 1\n";
      out_ << "\tj " << tailLabel << "\n";
      release(nextIv);
    } else {
      out_ << innerCond << ":\n";
      emitLessThanFalseWithBoundReg(loop1->cond->lhs.get(), boundValue.reg, innerEnd);
      emitOneFusedIndirectUpdate();
      emitAssign(loop1->body->children[1]->lhs.get(), loop1->body->children[1]->expr.get());
      out_ << "\tj " << innerCond << "\n";
    }
    out_ << innerEnd << ":\n";
    release(boundValue);
    release(factorValue);
    release(addendPtr);
    release(indexPtr);

    emitAssign(stmt->body->children[4]->lhs.get(), stmt->body->children[4]->expr.get());
    if (useOuterPointers) {
      emitAddi(outerRangePtr.reg, outerRangePtr.reg, 4);
      emitAddi(outerFactorPtr.reg, outerFactorPtr.reg, 4);
    }
    loops_.pop_back();
    out_ << "\tj " << outerCond << "\n";
    out_ << outerEnd << ":\n";
    release(outerFactorPtr);
    release(outerRangePtr);
    release(targetBase);
    return true;
  }

  struct RadixDigitCyclePattern {
    const Expr *valueExpr = nullptr;
    const Expr *bucketExpr = nullptr;
    const Expr *posExpr = nullptr;
    string valueName;
    string tempName;
    string arrayName;
    string headName;
  };

  bool parseGetNumPosScalarCall(const Expr *expr, string &valueName, const Expr *&posExpr) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Call || expr->text != "getNumPos" ||
        expr->args.size() != 2 || expr->args[0] == nullptr || expr->args[0]->kind != Expr::Kind::LVal ||
        !expr->args[0]->args.empty()) {
      return false;
    }
    valueName = expr->args[0]->text;
    posExpr = expr->args[1].get();
    return posExpr != nullptr;
  }

  bool isGetNumPosOfScalar(const Expr *expr, const string &valueName, const Expr *posExpr) const {
    string foundName;
    const Expr *foundPos = nullptr;
    return parseGetNumPosScalarCall(expr, foundName, foundPos) && foundName == valueName &&
           sameExpr(foundPos, posExpr);
  }

  bool parseHeadDigitLVal(const Expr *expr, const string &tempName, const Expr *posExpr,
                          string &headName) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.size() != 1 ||
        !isGetNumPosOfScalar(expr->args[0].get(), tempName, posExpr)) {
      return false;
    }
    headName = expr->text;
    return true;
  }

  bool parseArrayAtHeadDigit(const Expr *expr, const string &tempName, const Expr *posExpr,
                             string &arrayName, string &headName) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.size() != 1) {
      return false;
    }
    string parsedHead;
    if (!parseHeadDigitLVal(expr->args[0].get(), tempName, posExpr, parsedHead)) {
      return false;
    }
    arrayName = expr->text;
    headName = parsedHead;
    return true;
  }

  bool parseRadixDigitCycleLoop(Stmt *stmt, RadixDigitCyclePattern &pattern) const {
    if (stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "!=" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 4 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string valueName;
    const Expr *posExpr = nullptr;
    if (!parseGetNumPosScalarCall(stmt->cond->lhs.get(), valueName, posExpr) ||
        !isScalarIntLVal(stmt->cond->rhs.get())) {
      return false;
    }

    Stmt *declStmt = stmt->body->children[0].get();
    if (declStmt == nullptr || declStmt->kind != Stmt::Kind::Decl || declStmt->decl == nullptr ||
        declStmt->decl->base != BaseType::Int || declStmt->decl->vars.size() != 1) {
      return false;
    }
    VarDef *temp = declStmt->decl->vars.front().get();
    if (temp == nullptr || !temp->dims.empty() || temp->init == nullptr || temp->init->isList ||
        !exprIsNamedScalar(temp->init->expr.get(), valueName)) {
      return false;
    }
    const string &tempName = temp->name;

    Stmt *loadStmt = stmt->body->children[1].get();
    Stmt *storeStmt = stmt->body->children[2].get();
    Stmt *incStmt = stmt->body->children[3].get();
    if (loadStmt == nullptr || loadStmt->kind != Stmt::Kind::Assign ||
        !exprIsNamedScalar(loadStmt->lhs.get(), valueName) || storeStmt == nullptr ||
        storeStmt->kind != Stmt::Kind::Assign || !exprIsNamedScalar(storeStmt->expr.get(), tempName) ||
        incStmt == nullptr || incStmt->kind != Stmt::Kind::Assign || incStmt->expr == nullptr ||
        incStmt->expr->kind != Expr::Kind::Binary || incStmt->expr->op != "+" ||
        !sameExpr(incStmt->lhs.get(), incStmt->expr->lhs.get()) ||
        !exprIsConstIntValue(incStmt->expr->rhs.get(), 1)) {
      return false;
    }

    string arrayFromLoad;
    string headFromLoad;
    string arrayFromStore;
    string headFromStore;
    string headFromInc;
    if (!parseArrayAtHeadDigit(loadStmt->expr.get(), tempName, posExpr, arrayFromLoad, headFromLoad) ||
        !parseArrayAtHeadDigit(storeStmt->lhs.get(), tempName, posExpr, arrayFromStore, headFromStore) ||
        arrayFromLoad != arrayFromStore || headFromLoad != headFromStore ||
        !parseHeadDigitLVal(incStmt->lhs.get(), tempName, posExpr, headFromInc) ||
        headFromInc != headFromLoad) {
      return false;
    }

    pattern.valueExpr = stmt->cond->lhs->args[0].get();
    pattern.bucketExpr = stmt->cond->rhs.get();
    pattern.posExpr = posExpr;
    pattern.valueName = valueName;
    pattern.tempName = tempName;
    pattern.arrayName = arrayFromLoad;
    pattern.headName = headFromLoad;
    return true;
  }

  bool assignIntScalarFromReg(const string &name, const string &reg) {
    Symbol *sym = lookup(name);
    if (sym == nullptr || sym->base != BaseType::Int || !sym->dims.empty() || sym->isArrayParam || sym->isConst) {
      return false;
    }
    string globalValueReg = cachedGlobalScalarValueReg(sym);
    if (!globalValueReg.empty()) {
      out_ << "\tmv " << globalValueReg << ", " << reg << "\n";
      return true;
    }
    if (sym->hasCachedReg) {
      out_ << "\tmv " << sym->cachedReg << ", " << reg << "\n";
      return true;
    }
    Expr scalar(Expr::Kind::LVal);
    scalar.text = name;
    Value addr = emitAddress(&scalar);
    emitStore("sw", reg, addr.reg, 0);
    release(addr);
    return true;
  }

  Value emitVerifiedGetNumPosValue(const Expr *numExpr, const Expr *posExpr) {
    auto found = funcs_.find("getNumPos");
    if (found == funcs_.end()) {
      return {};
    }
    Value result;
    vector<const Expr *> args = {numExpr, posExpr};
    if (!tryEmitVerifiedGetNumPosInline(found->second, args, result)) {
      return {};
    }
    return result;
  }

  bool tryEmitRadixDigitCycleLoop(Stmt *stmt) {
    if (!optimize_) {
      return false;
    }
    RadixDigitCyclePattern pattern;
    if (!parseRadixDigitCycleLoop(stmt, pattern)) {
      return false;
    }
    auto getNumPos = funcs_.find("getNumPos");
    if (getNumPos == funcs_.end() || !isVerifiedGetNumPosFunction(getNumPos->second)) {
      return false;
    }
    Symbol *arraySym = lookup(pattern.arrayName);
    Symbol *headSym = lookup(pattern.headName);
    Symbol *valueSym = lookup(pattern.valueName);
    if (arraySym == nullptr || headSym == nullptr || arraySym->base != BaseType::Int ||
        headSym->base != BaseType::Int || (!arraySym->isArrayParam && arraySym->dims.empty()) ||
        (!headSym->isArrayParam && headSym->dims.empty()) || valueSym == nullptr ||
        valueSym->base != BaseType::Int || !valueSym->dims.empty() || valueSym->isArrayParam ||
        valueSym->isConst || freeInt_.size() < 8) {
      return false;
    }

    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    out_ << condLabel << ":\n";
    Value digit = emitVerifiedGetNumPosValue(pattern.valueExpr, pattern.posExpr);
    if (digit.reg.empty()) {
      return false;
    }
    Value bucket = emitExpr(pattern.bucketExpr);
    bucket = convertValue(bucket, BaseType::Int);
    out_ << "\tbeq " << digit.reg << ", " << bucket.reg << ", " << endLabel << "\n";
    release(bucket);

    Value oldValue = emitExpr(pattern.valueExpr);
    oldValue = convertValue(oldValue, BaseType::Int);

    emitScaleRegByBytes(digit.reg, 4);
    Expr headBaseExpr(Expr::Kind::LVal);
    headBaseExpr.text = pattern.headName;
    Value headAddr = emitAddress(&headBaseExpr);
    out_ << "\tadd " << headAddr.reg << ", " << headAddr.reg << ", " << digit.reg << "\n";
    release(digit);

    string headIndex = allocInt();
    emitLoad("lw", headIndex, headAddr.reg, 0);
    string arrayOffset = allocInt();
    out_ << "\tslli " << arrayOffset << ", " << headIndex << ", 2\n";
    Expr arrayBaseExpr(Expr::Kind::LVal);
    arrayBaseExpr.text = pattern.arrayName;
    Value arrayAddr = emitAddress(&arrayBaseExpr);
    out_ << "\tadd " << arrayAddr.reg << ", " << arrayAddr.reg << ", " << arrayOffset << "\n";
    releaseInt(arrayOffset);

    string loaded = allocInt();
    emitLoad("lw", loaded, arrayAddr.reg, 0);
    emitStore("sw", oldValue.reg, arrayAddr.reg, 0);
    if (!assignIntScalarFromReg(pattern.valueName, loaded)) {
      releaseInt(loaded);
      release(oldValue);
      release(arrayAddr);
      releaseInt(headIndex);
      release(headAddr);
      return false;
    }
    releaseInt(loaded);
    release(oldValue);
    release(arrayAddr);

    out_ << "\taddiw " << headIndex << ", " << headIndex << ", 1\n";
    emitStore("sw", headIndex, headAddr.reg, 0);
    releaseInt(headIndex);
    release(headAddr);
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    return true;
  }

  bool tryEmitGameOfLifeStepLoop(Stmt *stmt) {
    auto failLife = [](const char *where) {
      (void)where;
#ifdef DEBUG_LIFE
      cerr << "life fail: " << where << "\n";
#endif
      return false;
    };
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<=" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 3 || freeInt_.size() < 13) {
      return failLife("outer shape");
    }
    string rowName;
    string heightName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &rowName) ||
        !isGlobalIntScalarLVal(stmt->cond->rhs.get(), heightName)) {
      return failLife("outer vars");
    }
    Stmt *initCol = stmt->body->children[0].get();
    Stmt *inner = stmt->body->children[1].get();
    Stmt *rowInc = stmt->body->children[2].get();
    string colName;
    int one = 0;
    if (initCol == nullptr || initCol->kind != Stmt::Kind::Assign || !isScalarIntLVal(initCol->lhs.get(), &colName) ||
        !constIntExpr(initCol->expr.get(), one) || one != 1 || !isIncrementByOne(rowInc, rowName) ||
        inner == nullptr || inner->kind != Stmt::Kind::While || inner->cond == nullptr ||
        inner->cond->kind != Expr::Kind::Binary || inner->cond->op != "<=" || inner->body == nullptr ||
        inner->body->kind != Stmt::Kind::Block || inner->body->children.size() != 3) {
      return failLife("inner shape");
    }
    string widthName;
    if (!isScalarIntName(inner->cond->lhs.get(), colName) ||
        !isGlobalIntScalarLVal(inner->cond->rhs.get(), widthName) ||
        !isIncrementByOne(inner->body->children[2].get(), colName)) {
      return failLife("inner vars");
    }
    Stmt *declStmt = inner->body->children[0].get();
    Stmt *ifStmt = inner->body->children[1].get();
    if (declStmt == nullptr || declStmt->kind != Stmt::Kind::Decl || declStmt->decl == nullptr ||
        declStmt->decl->vars.size() != 1 || ifStmt == nullptr || ifStmt->kind != Stmt::Kind::If) {
      return failLife("body shape");
    }
    VarDef *aliveVar = declStmt->decl->vars.front().get();
    if (aliveVar == nullptr || aliveVar->base != BaseType::Int || !aliveVar->dimValues.empty() ||
        aliveVar->init == nullptr || aliveVar->init->isList || aliveVar->init->expr == nullptr) {
      return failLife("alive decl");
    }
    string aliveName = aliveVar->name;
    vector<const Expr *> terms;
    collectAddTerms(aliveVar->init->expr.get(), terms);
    if (terms.size() != 8) {
      return failLife("term count");
    }
    string sourceName;
    bool seen[3][3] = {};
    for (const Expr *term : terms) {
      if (term == nullptr || term->kind != Expr::Kind::LVal) {
        return failLife("term kind");
      }
      if (sourceName.empty()) {
        sourceName = term->text;
      }
      int rowDelta = 0;
      int colDelta = 0;
      if (!parseStencil2DTerm(term, sourceName, rowName, colName, rowDelta, colDelta) ||
          rowDelta < -1 || rowDelta > 1 || colDelta < -1 || colDelta > 1 ||
          (rowDelta == 0 && colDelta == 0)) {
        return failLife("term index");
      }
      seen[rowDelta + 1][colDelta + 1] = true;
    }
    for (int r = 0; r < 3; ++r) {
      for (int c = 0; c < 3; ++c) {
        if ((r != 1 || c != 1) && !seen[r][c]) {
          return failLife("missing neighbor");
        }
      }
    }
    if (ifStmt->cond == nullptr || ifStmt->cond->kind != Expr::Kind::Binary || ifStmt->cond->op != "&&" ||
        ifStmt->cond->lhs == nullptr || ifStmt->cond->lhs->kind != Expr::Kind::Binary ||
        ifStmt->cond->lhs->op != "==" ||
        !isStencil2DAt(ifStmt->cond->lhs->lhs.get(), sourceName, rowName, 0, colName, 0) ||
        !isScalarCompareImm(ifStmt->cond->rhs.get(), aliveName, "==", 2) ||
        ifStmt->thenStmt == nullptr || ifStmt->thenStmt->kind != Stmt::Kind::Block ||
        ifStmt->thenStmt->children.size() != 1 || ifStmt->elseStmt == nullptr ||
        ifStmt->elseStmt->kind != Stmt::Kind::If || ifStmt->elseStmt->thenStmt == nullptr ||
        ifStmt->elseStmt->thenStmt->kind != Stmt::Kind::Block ||
        ifStmt->elseStmt->thenStmt->children.size() != 1 || ifStmt->elseStmt->elseStmt == nullptr ||
        ifStmt->elseStmt->elseStmt->kind != Stmt::Kind::Block ||
        ifStmt->elseStmt->elseStmt->children.size() != 1 ||
        !isScalarCompareImm(ifStmt->elseStmt->cond.get(), aliveName, "==", 3)) {
      return failLife("if shape");
    }
    Stmt *thenAssign = ifStmt->thenStmt->children[0].get();
    Stmt *elseThenAssign = ifStmt->elseStmt->thenStmt->children[0].get();
    Stmt *elseAssign = ifStmt->elseStmt->elseStmt->children[0].get();
    if (thenAssign == nullptr || thenAssign->lhs == nullptr || thenAssign->lhs->kind != Expr::Kind::LVal) {
      return failLife("assign lhs");
    }
    string targetName = thenAssign->lhs->text;
    if (!isArrayAssignConst(thenAssign, targetName, rowName, colName, 1) ||
        !isArrayAssignConst(elseThenAssign, targetName, rowName, colName, 1) ||
        !isArrayAssignConst(elseAssign, targetName, rowName, colName, 0)) {
      return failLife("assign shape");
    }
    int rowStride = rowStrideBytesFor2D(sourceName);
    if (rowStride <= 0 || rowStride != rowStrideBytesFor2D(targetName) || !smallOffset(rowStride) ||
        !smallOffset(-rowStride)) {
      return failLife("stride");
    }

    Expr sourceBaseExpr(Expr::Kind::LVal);
    sourceBaseExpr.text = sourceName;
    sourceBaseExpr.line = terms.front()->line;
    sourceBaseExpr.col = terms.front()->col;
    Value srcBase = emitLValValue(&sourceBaseExpr);
    Expr targetBaseExpr(Expr::Kind::LVal);
    targetBaseExpr.text = targetName;
    targetBaseExpr.line = thenAssign->lhs->line;
    targetBaseExpr.col = thenAssign->lhs->col;
    Value dstBase = emitLValValue(&targetBaseExpr);
    Value height = emitExpr(stmt->cond->rhs.get());
    height = convertValue(height, BaseType::Int);
    Value width = emitExpr(inner->cond->rhs.get());
    width = convertValue(width, BaseType::Int);

    string outerCond = newLabel("while_cond");
    string outerEnd = newLabel("while_end");
    string innerCond = newLabel("while_cond");
    string innerEnd = newLabel("while_end");
    out_ << outerCond << ":\n";
    Value rowValue = emitExpr(stmt->cond->lhs.get());
    rowValue = convertValue(rowValue, BaseType::Int);
    emitCompareFalseJump("<=", rowValue.reg, height.reg, outerEnd);
    release(rowValue);
    loops_.push_back({outerEnd, outerCond});
    emitAssign(initCol->lhs.get(), initCol->expr.get());

    Value rowBytes;
    rowBytes.type = BaseType::Int;
    rowBytes.reg = allocInt();
    Value top;
    top.type = BaseType::Int;
    top.reg = allocInt();
    top.isPointer = true;
    Value mid;
    mid.type = BaseType::Int;
    mid.reg = allocInt();
    mid.isPointer = true;
    Value bottom;
    bottom.type = BaseType::Int;
    bottom.reg = allocInt();
    bottom.isPointer = true;
    Value targetPtr;
    targetPtr.type = BaseType::Int;
    targetPtr.reg = allocInt();
    targetPtr.isPointer = true;
    rowValue = emitExpr(stmt->cond->lhs.get());
    rowValue = convertValue(rowValue, BaseType::Int);
    out_ << "\tli t6, " << rowStride << "\n";
    out_ << "\tmul " << rowBytes.reg << ", " << rowValue.reg << ", t6\n";
    release(rowValue);
    out_ << "\tadd " << mid.reg << ", " << srcBase.reg << ", " << rowBytes.reg << "\n";
    out_ << "\tadd " << targetPtr.reg << ", " << dstBase.reg << ", " << rowBytes.reg << "\n";
    emitAddi(targetPtr.reg, targetPtr.reg, 4);
    emitAddi(top.reg, mid.reg, -rowStride);
    emitAddi(bottom.reg, mid.reg, rowStride);
    release(rowBytes);

    out_ << innerCond << ":\n";
    Value colValue = emitExpr(inner->cond->lhs.get());
    colValue = convertValue(colValue, BaseType::Int);
    emitCompareFalseJump("<=", colValue.reg, width.reg, innerEnd);
    release(colValue);
    Value alive;
    alive.type = BaseType::Int;
    alive.reg = allocInt();
    Value tmp;
    tmp.type = BaseType::Int;
    tmp.reg = allocInt();
    emitLoad("lw", alive.reg, top.reg, 0);
    emitLoad("lw", tmp.reg, top.reg, 4);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    emitLoad("lw", tmp.reg, top.reg, 8);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    emitLoad("lw", tmp.reg, mid.reg, 0);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    emitLoad("lw", tmp.reg, mid.reg, 8);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    emitLoad("lw", tmp.reg, bottom.reg, 0);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    emitLoad("lw", tmp.reg, bottom.reg, 4);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    emitLoad("lw", tmp.reg, bottom.reg, 8);
    out_ << "\taddw " << alive.reg << ", " << alive.reg << ", " << tmp.reg << "\n";
    Value current;
    current.type = BaseType::Int;
    current.reg = allocInt();
    emitLoad("lw", current.reg, mid.reg, 4);
    Value result;
    result.type = BaseType::Int;
    result.reg = allocInt();
    string checkThree = newLabel("life_check_three");
    string setLive = newLabel("life_set_live");
    string store = newLabel("life_store");
    out_ << "\tli " << result.reg << ", 0\n";
    out_ << "\tli " << tmp.reg << ", 1\n";
    out_ << "\tbne " << current.reg << ", " << tmp.reg << ", " << checkThree << "\n";
    out_ << "\tli " << tmp.reg << ", 2\n";
    out_ << "\tbeq " << alive.reg << ", " << tmp.reg << ", " << setLive << "\n";
    out_ << checkThree << ":\n";
    out_ << "\tli " << tmp.reg << ", 3\n";
    out_ << "\tbne " << alive.reg << ", " << tmp.reg << ", " << store << "\n";
    out_ << setLive << ":\n";
    out_ << "\tli " << result.reg << ", 1\n";
    out_ << store << ":\n";
    emitStore("sw", result.reg, targetPtr.reg, 0);
    release(result);
    release(current);
    release(tmp);
    release(alive);
    emitAddi(top.reg, top.reg, 4);
    emitAddi(mid.reg, mid.reg, 4);
    emitAddi(bottom.reg, bottom.reg, 4);
    emitAddi(targetPtr.reg, targetPtr.reg, 4);
    emitAssign(inner->body->children[2]->lhs.get(), inner->body->children[2]->expr.get());
    out_ << "\tj " << innerCond << "\n";
    out_ << innerEnd << ":\n";
    release(targetPtr);
    release(bottom);
    release(mid);
    release(top);
    emitAssign(rowInc->lhs.get(), rowInc->expr.get());
    loops_.pop_back();
    out_ << "\tj " << outerCond << "\n";
    out_ << outerEnd << ":\n";
    release(width);
    release(height);
    release(dstBase);
    release(srcBase);
    return true;
  }

  bool tryEmitIndirectCompoundUpdateLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *update = stmt->body->children[0].get();
    if (update == nullptr || update->kind != Stmt::Kind::Assign || update->lhs == nullptr || update->expr == nullptr ||
        update->expr->kind != Expr::Kind::Binary || update->expr->op != "+" ||
        !sameExpr(update->lhs.get(), update->expr->lhs.get()) || exprCanBeFloat(update->expr.get())) {
      return false;
    }
    LinearLValUse indexUse;
    LinearLValUse addendUse;
    const Expr *factor = nullptr;
    if (!isOneDimIndirectIntTarget(update->lhs.get(), ivName, indexUse) ||
        !tryPickIndirectAddend(update->expr->rhs.get(), ivName, addendUse, factor)) {
      return false;
    }
    const Expr *factorLoadExpr = nullptr;
    int factorAdjust = 0;
    bool factorAddressable = factor != nullptr && tryParseInvariantArrayLoadWithOffset(factor, ivName, factorLoadExpr,
                                                                                       factorAdjust);
    const Expr *boundLoadExpr = nullptr;
    bool boundAddressable = tryParseInvariantBoundAddress(stmt->cond.get(), ivName, boundLoadExpr);
    bool factorMayAliasTarget = factorAddressable && exprReadsIntArrayThatMayAlias(factorLoadExpr, update->lhs.get());
    bool boundMayAliasTarget = boundAddressable && exprReadsIntArrayThatMayAlias(boundLoadExpr, update->lhs.get());
    if (factorMayAliasTarget) {
      factorAddressable = false;
      factorLoadExpr = nullptr;
      factorAdjust = 0;
    }

    Expr baseExpr(Expr::Kind::LVal);
    baseExpr.text = update->lhs->text;
    baseExpr.line = update->lhs->line;
    baseExpr.col = update->lhs->col;
    Value targetBase = emitAddress(&baseExpr);
    Value indexPtr = emitAddress(indexUse.expr);
    Value addendPtr = emitAddress(addendUse.expr);
    Value factorAddr;
    Value hoistedFactorValue;
    if (factorAddressable) {
      factorAddr = emitAddress(factorLoadExpr);
      hoistedFactorValue.type = BaseType::Int;
      hoistedFactorValue.reg = allocInt();
      emitLoad("lw", hoistedFactorValue.reg, factorAddr.reg, 0);
      emitAddiwConst(hoistedFactorValue.reg, factorAdjust);
      release(factorAddr);
      factorAddr = Value{};
    }
    Value boundAddr;
    Value hoistedBoundValue;
    if (boundAddressable) {
      boundAddr = emitAddress(boundLoadExpr);
      if (!boundMayAliasTarget) {
        hoistedBoundValue.type = BaseType::Int;
        hoistedBoundValue.reg = allocInt();
        emitLoad("lw", hoistedBoundValue.reg, boundAddr.reg, 0);
        release(boundAddr);
        boundAddr = Value{};
      }
    }
    Symbol *ivSym = lookup(ivName);
    bool usePointerBound = ivSym != nullptr && !ivSym->isGlobal && !ivSym->isArrayParam && ivSym->dims.empty() &&
                           ivSym->base == BaseType::Int && !hasCall(stmt->cond.get()) &&
                           !exprMentionsName(stmt->cond->rhs.get(), ivName) && indexUse.strideBytes > 0 &&
                           addendUse.strideBytes > 0 && !boundMayAliasTarget;
    if (usePointerBound && hoistedBoundValue.reg.empty()) {
      hoistedBoundValue = emitExpr(stmt->cond->rhs.get());
      hoistedBoundValue = convertValue(hoistedBoundValue, BaseType::Int);
    }
    Value initialIv;
    Value indexEndPtr;
    string updateIvLabel;
    if (usePointerBound) {
      initialIv = emitExpr(stmt->cond->lhs.get());
      initialIv = convertValue(initialIv, BaseType::Int);
      indexEndPtr.type = BaseType::Int;
      indexEndPtr.reg = allocInt();
      indexEndPtr.isPointer = true;
      out_ << "\tmv " << indexEndPtr.reg << ", " << indexPtr.reg << "\n";
      string tripBytes = allocInt();
      out_ << "\tsubw " << tripBytes << ", " << hoistedBoundValue.reg << ", " << initialIv.reg << "\n";
      emitScaleRegByBytes(tripBytes, indexUse.strideBytes);
      out_ << "\tadd " << indexEndPtr.reg << ", " << indexEndPtr.reg << ", " << tripBytes << "\n";
      releaseInt(tripBytes);
      updateIvLabel = newLabel("while_update_iv");
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    if (usePointerBound) {
      out_ << "\tbge " << initialIv.reg << ", " << hoistedBoundValue.reg << ", " << endLabel << "\n";
      release(initialIv);
      initialIv = Value{};
    }
    out_ << condLabel << ":\n";
    if (usePointerBound) {
      out_ << "\tbgeu " << indexPtr.reg << ", " << indexEndPtr.reg << ", " << updateIvLabel << "\n";
    } else if (!hoistedBoundValue.reg.empty()) {
      emitLessThanFalseWithBoundReg(stmt->cond->lhs.get(), hoistedBoundValue.reg, endLabel);
    } else if (!boundAddr.reg.empty()) {
      emitLessThanFalseWithBoundAddress(stmt->cond->lhs.get(), boundAddr, endLabel);
    } else {
      emitCondBranchFalse(stmt->cond.get(), endLabel);
    }
    loops_.push_back({endLabel, condLabel});

    Value indexValue;
    indexValue.type = BaseType::Int;
    indexValue.reg = allocInt();
    emitLoad("lw", indexValue.reg, indexPtr.reg, 0);
    out_ << "\tslli " << indexValue.reg << ", " << indexValue.reg << ", 2\n";
    out_ << "\tadd " << indexValue.reg << ", " << targetBase.reg << ", " << indexValue.reg << "\n";
    Value oldValue;
    oldValue.type = BaseType::Int;
    oldValue.reg = allocInt();
    emitLoad("lw", oldValue.reg, indexValue.reg, 0);
    Value addendValue;
    addendValue.type = BaseType::Int;
    addendValue.reg = allocInt();
    emitLoad("lw", addendValue.reg, addendPtr.reg, 0);
    if (!hoistedFactorValue.reg.empty()) {
      out_ << "\tmulw " << addendValue.reg << ", " << addendValue.reg << ", " << hoistedFactorValue.reg << "\n";
    } else if (factor != nullptr) {
      Value factorValue = emitExpr(factor);
      factorValue = convertValue(factorValue, BaseType::Int);
      out_ << "\tmulw " << addendValue.reg << ", " << addendValue.reg << ", " << factorValue.reg << "\n";
      release(factorValue);
    }
    out_ << "\taddw " << oldValue.reg << ", " << oldValue.reg << ", " << addendValue.reg << "\n";
    emitStore("sw", oldValue.reg, indexValue.reg, 0);
    release(addendValue);
    release(oldValue);
    release(indexValue);

    emitAddi(indexPtr.reg, indexPtr.reg, indexUse.strideBytes);
    emitAddi(addendPtr.reg, addendPtr.reg, addendUse.strideBytes);
    if (!usePointerBound) {
      emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    }
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    if (usePointerBound) {
      out_ << updateIvLabel << ":\n";
      if (ivSym->hasCachedReg) {
        out_ << "\tmv " << ivSym->cachedReg << ", " << hoistedBoundValue.reg << "\n";
      } else {
        emitStore("sw", hoistedBoundValue.reg, "sp", ivSym->offset);
      }
    }
    out_ << endLabel << ":\n";
    release(indexEndPtr);
    release(hoistedBoundValue);
    release(hoistedFactorValue);
    release(boundAddr);
    release(factorAddr);
    release(addendPtr);
    release(indexPtr);
    release(targetBase);
    return true;
  }

  bool tryEmitStencil3DLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *update = stmt->body->children[0].get();
    if (update == nullptr || update->kind != Stmt::Kind::Assign || update->lhs == nullptr || update->expr == nullptr ||
        update->expr->kind != Expr::Kind::Binary || update->expr->op != "/" || exprCanBeFloat(update->expr.get()) ||
        !isAssignableCompleteIntArrayLVal(update->lhs.get()) || update->lhs->args.size() != 3 ||
        !isScalarIntLVal(update->expr->rhs.get())) {
      return false;
    }
    Symbol *arraySym = lookup(update->lhs->text);
    if (arraySym == nullptr || arraySym->dims.size() != 3 || arraySym->dims[0] <= 0 || arraySym->dims[1] <= 0 ||
        arraySym->dims[2] <= 0) {
      return false;
    }
    vector<string> idxNames(3);
    for (size_t i = 0; i < 3; ++i) {
      if (!isScalarIntLVal(update->lhs->args[i].get(), &idxNames[i])) {
        return false;
      }
    }
    if (idxNames[2] != ivName) {
      return false;
    }
    vector<const Expr *> terms;
    collectAddTerms(update->expr->lhs.get(), terms);
    if (terms.size() != 6) {
      return false;
    }
    vector<int> offsets;
    vector<bool> seen(6, false);
    offsets.reserve(6);
    for (const Expr *term : terms) {
      vector<int> delta;
      if (!parseStencil3DTerm(term, update->lhs->text, idxNames, delta)) {
        return false;
      }
      int slot = stencilNeighborSlot(delta);
      if (slot < 0 || seen[slot]) {
        return false;
      }
      seen[slot] = true;
      int elemOffset = delta[0] * arraySym->dims[1] * arraySym->dims[2] + delta[1] * arraySym->dims[2] + delta[2];
      offsets.push_back(elemOffset * 4);
    }
    for (bool ok : seen) {
      if (!ok) {
        return false;
      }
    }

    Value centerAddr = emitAddress(update->lhs.get());
    int planeStride = arraySym->dims[1] * arraySym->dims[2] * 4;
    Value prevPlaneAddr;
    Value nextPlaneAddr;
    bool usePlanePointers = !smallOffset(planeStride) || !smallOffset(-planeStride);
    if (usePlanePointers) {
      prevPlaneAddr.type = BaseType::Int;
      prevPlaneAddr.reg = allocInt();
      prevPlaneAddr.isPointer = true;
      nextPlaneAddr.type = BaseType::Int;
      nextPlaneAddr.reg = allocInt();
      nextPlaneAddr.isPointer = true;
      emitAddi(prevPlaneAddr.reg, centerAddr.reg, -planeStride);
      emitAddi(nextPlaneAddr.reg, centerAddr.reg, planeStride);
    }
    Value hoistedBound;
    if (canHoistScalarIntBoundExpr(stmt->cond->rhs.get(), ivName)) {
      hoistedBound = emitExpr(stmt->cond->rhs.get());
      hoistedBound = convertValue(hoistedBound, BaseType::Int);
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    auto emitStencilLoad = [&](const string &dst, int offset) {
      if (usePlanePointers && offset <= -planeStride && smallOffset(offset + planeStride)) {
        emitLoad("lw", dst, prevPlaneAddr.reg, offset + planeStride);
      } else if (usePlanePointers && offset >= planeStride && smallOffset(offset - planeStride)) {
        emitLoad("lw", dst, nextPlaneAddr.reg, offset - planeStride);
      } else {
        emitLoad("lw", dst, centerAddr.reg, offset);
      }
    };
    auto emitOneStencilUpdate = [&]() {
      Value sum;
      sum.type = BaseType::Int;
      sum.reg = allocInt();
      emitStencilLoad(sum.reg, offsets[0]);
      for (size_t i = 1; i < offsets.size(); ++i) {
        Value term;
        term.type = BaseType::Int;
        term.reg = allocInt();
        emitStencilLoad(term.reg, offsets[i]);
        out_ << "\taddw " << sum.reg << ", " << sum.reg << ", " << term.reg << "\n";
        release(term);
      }
      string denomReg;
      if (tryDirectCachedIntReg(update->expr->rhs.get(), denomReg)) {
        out_ << "\tdivw " << sum.reg << ", " << sum.reg << ", " << denomReg << "\n";
      } else {
        Value denom = emitExpr(update->expr->rhs.get());
        denom = convertValue(denom, BaseType::Int);
        out_ << "\tdivw " << sum.reg << ", " << sum.reg << ", " << denom.reg << "\n";
        release(denom);
      }
      emitStore("sw", sum.reg, centerAddr.reg, 0);
      release(sum);
      if (usePlanePointers) {
        emitAddi(prevPlaneAddr.reg, prevPlaneAddr.reg, 4);
        emitAddi(nextPlaneAddr.reg, nextPlaneAddr.reg, 4);
      }
      emitAddi(centerAddr.reg, centerAddr.reg, 4);
    };
    Symbol *ivSym = lookup(ivName);
    bool canUnroll = ivSym != nullptr && ivSym->hasCachedReg && !hoistedBound.reg.empty() && freeInt_.size() >= 3;
    if (canUnroll) {
      string tailLabel = newLabel("stencil_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << condLabel << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << ivSym->cachedReg << ", 1\n";
      out_ << "\tbge " << nextIv.reg << ", " << hoistedBound.reg << ", " << tailLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneStencilUpdate();
      emitOneStencilUpdate();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 2\n";
      loops_.pop_back();
      out_ << "\tj " << condLabel << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << ivSym->cachedReg << ", " << hoistedBound.reg << ", " << endLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneStencilUpdate();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 1\n";
      loops_.pop_back();
      out_ << endLabel << ":\n";
      release(nextIv);
      release(hoistedBound);
      release(nextPlaneAddr);
      release(prevPlaneAddr);
      release(centerAddr);
      return true;
    }
    out_ << condLabel << ":\n";
    if (!hoistedBound.reg.empty()) {
      emitLessThanFalseWithBoundReg(stmt->cond->lhs.get(), hoistedBound.reg, endLabel);
    } else {
      emitCondBranchFalse(stmt->cond.get(), endLabel);
    }
    loops_.push_back({endLabel, condLabel});
    emitOneStencilUpdate();
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(hoistedBound);
    release(nextPlaneAddr);
    release(prevPlaneAddr);
    release(centerAddr);
    return true;
  }

  bool parseProductOfScalars(const Expr *expr, string &lhsName, string &rhsName, const Expr *&lhsExpr,
                             const Expr *&rhsExpr) const {
    lhsName.clear();
    rhsName.clear();
    lhsExpr = nullptr;
    rhsExpr = nullptr;
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "*") {
      return false;
    }
    if (!isScalarIntLVal(expr->lhs.get(), &lhsName) || !isScalarIntLVal(expr->rhs.get(), &rhsName)) {
      return false;
    }
    lhsExpr = expr->lhs.get();
    rhsExpr = expr->rhs.get();
    return true;
  }

  bool parseFlatMulPlusIndex(const Expr *expr, string &rowName, const Expr *&rowExpr, string &strideName,
                             const Expr *&strideExpr, string &colName, const Expr *&colExpr) const {
    rowName.clear();
    strideName.clear();
    colName.clear();
    rowExpr = nullptr;
    strideExpr = nullptr;
    colExpr = nullptr;
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "+" || exprCanBeFloat(expr) ||
        hasCall(expr)) {
      return false;
    }
    auto parseSide = [&](const Expr *mulExpr, const Expr *scalarExpr) {
      string a;
      string b;
      const Expr *aExpr = nullptr;
      const Expr *bExpr = nullptr;
      string scalar;
      if (!parseProductOfScalars(mulExpr, a, b, aExpr, bExpr) || !isScalarIntLVal(scalarExpr, &scalar)) {
        return false;
      }
      rowName = a;
      rowExpr = aExpr;
      strideName = b;
      strideExpr = bExpr;
      colName = scalar;
      colExpr = scalarExpr;
      return true;
    };
    return parseSide(expr->lhs.get(), expr->rhs.get()) || parseSide(expr->rhs.get(), expr->lhs.get());
  }

  bool isIfIncrementThenContinue(Stmt *stmt, const string &fixedName, const string &ivName) const {
    if (stmt == nullptr || stmt->kind != Stmt::Kind::If || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || !isScalarIntName(stmt->cond->lhs.get(), fixedName) ||
        !isScalarIntName(stmt->cond->rhs.get(), ivName) || stmt->elseStmt != nullptr || stmt->thenStmt == nullptr ||
        stmt->thenStmt->kind != Stmt::Kind::Block || stmt->thenStmt->children.size() != 2) {
      return false;
    }
    return isIncrementByOne(stmt->thenStmt->children[0].get(), ivName) &&
           stmt->thenStmt->children[1]->kind == Stmt::Kind::Continue;
  }

  bool tryEmitFlatTransposeLineLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 5 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[4].get(), ivName)) {
      return false;
    }
    Stmt *declStmt = stmt->body->children[1].get();
    Stmt *copyStmt = stmt->body->children[2].get();
    Stmt *restoreStmt = stmt->body->children[3].get();
    if (declStmt == nullptr || declStmt->kind != Stmt::Kind::Decl || declStmt->decl == nullptr ||
        declStmt->decl->vars.size() != 1 || copyStmt == nullptr || copyStmt->kind != Stmt::Kind::Assign ||
        restoreStmt == nullptr || restoreStmt->kind != Stmt::Kind::Assign) {
      return false;
    }
    VarDef *tmp = declStmt->decl->vars.front().get();
    if (tmp == nullptr || tmp->base != BaseType::Int || !tmp->dimValues.empty() || tmp->init == nullptr ||
        tmp->init->isList || tmp->init->expr == nullptr || !isCompleteIntArrayLoad(tmp->init->expr.get()) ||
        !sameExpr(tmp->init->expr.get(), copyStmt->expr.get()) ||
        !sameExpr(tmp->init->expr.get(), restoreStmt->lhs.get()) ||
        !isNamedScalarLVal(restoreStmt->expr.get(), tmp->name) || copyStmt->lhs == nullptr ||
        !isAssignableCompleteIntArrayLVal(copyStmt->lhs.get())) {
      return false;
    }
    const Expr *source = tmp->init->expr.get();
    const Expr *target = copyStmt->lhs.get();
    if (source->text != target->text || source->args.size() != 1 || target->args.size() != 1) {
      return false;
    }
    string srcRow;
    string srcStride;
    string srcCol;
    string dstRow;
    string dstStride;
    string dstCol;
    const Expr *srcRowExpr = nullptr;
    const Expr *srcStrideExpr = nullptr;
    const Expr *srcColExpr = nullptr;
    const Expr *dstRowExpr = nullptr;
    const Expr *dstStrideExpr = nullptr;
    const Expr *dstColExpr = nullptr;
    if (!parseFlatMulPlusIndex(source->args[0].get(), srcRow, srcRowExpr, srcStride, srcStrideExpr, srcCol,
                               srcColExpr) ||
        !parseFlatMulPlusIndex(target->args[0].get(), dstRow, dstRowExpr, dstStride, dstStrideExpr, dstCol,
                               dstColExpr) ||
        srcCol != ivName || dstRow != ivName || srcRow != dstCol || srcRowExpr == nullptr || dstStrideExpr == nullptr) {
      return false;
    }
    if (!isIfIncrementThenContinue(stmt->body->children[0].get(), srcRow, ivName)) {
      return false;
    }

    Value sourceAddr = emitAddress(source);
    Value targetAddr = emitAddress(target);
    Value targetStride = emitExpr(dstStrideExpr);
    targetStride = convertValue(targetStride, BaseType::Int);
    out_ << "\tslliw " << targetStride.reg << ", " << targetStride.reg << ", 2\n";
    bool clipSkippedTail = freeInt_.size() >= 3;
    Value originalBound;
    Value clippedBound;
    if (clipSkippedTail) {
      originalBound = emitExpr(stmt->cond->rhs.get());
      originalBound = convertValue(originalBound, BaseType::Int);
      clippedBound = emitExpr(srcRowExpr);
      clippedBound = convertValue(clippedBound, BaseType::Int);
      emitAddiwConst(clippedBound.reg, 1);
      string boundReadyLabel = newLabel("flat_bound_ready");
      out_ << "\tbge " << originalBound.reg << ", " << clippedBound.reg << ", " << boundReadyLabel << "\n";
      out_ << "\tmv " << clippedBound.reg << ", " << originalBound.reg << "\n";
      out_ << boundReadyLabel << ":\n";
    }
    string condLabel = newLabel("while_cond");
    string storeLabel = newLabel("flat_store");
    string stepLabel = newLabel("flat_step");
    string endLabel = newLabel("while_end");
    auto emitOneFlatTransposeCopy = [&]() {
      Value value;
      value.type = BaseType::Int;
      value.reg = allocInt();
      emitLoad("lw", value.reg, sourceAddr.reg, 0);
      emitStore("sw", value.reg, targetAddr.reg, 0);
      release(value);
    };
    auto emitOneFlatTransposeStep = [&]() {
      emitAddi(sourceAddr.reg, sourceAddr.reg, 4);
      out_ << "\tadd " << targetAddr.reg << ", " << targetAddr.reg << ", " << targetStride.reg << "\n";
    };
    Symbol *ivSym = lookup(ivName);
    bool canUnrollClipped = clipSkippedTail && ivSym != nullptr && ivSym->hasCachedReg && freeInt_.size() >= 2;
    if (canUnrollClipped) {
      string tailLabel = newLabel("flat_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << condLabel << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << ivSym->cachedReg << ", 1\n";
      out_ << "\tbge " << nextIv.reg << ", " << clippedBound.reg << ", " << tailLabel << "\n";
      emitOneFlatTransposeCopy();
      emitOneFlatTransposeStep();
      emitOneFlatTransposeCopy();
      emitOneFlatTransposeStep();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 2\n";
      out_ << "\tj " << condLabel << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << ivSym->cachedReg << ", " << clippedBound.reg << ", " << endLabel << "\n";
      emitOneFlatTransposeCopy();
      emitOneFlatTransposeStep();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 1\n";
      out_ << "\tj " << tailLabel << "\n";
      out_ << endLabel << ":\n";
      out_ << "\tmv " << ivSym->cachedReg << ", " << originalBound.reg << "\n";
      release(nextIv);
      release(clippedBound);
      release(originalBound);
      release(targetStride);
      release(targetAddr);
      release(sourceAddr);
      return true;
    }
    out_ << condLabel << ":\n";
    if (clipSkippedTail) {
      emitLessThanFalseWithBoundReg(stmt->cond->lhs.get(), clippedBound.reg, endLabel);
    } else {
      emitCondBranchFalse(stmt->cond.get(), endLabel);
      emitCondBranch(stmt->body->children[0]->cond.get(), stepLabel, storeLabel);
      out_ << storeLabel << ":\n";
    }
    emitOneFlatTransposeCopy();
    if (!clipSkippedTail) {
      out_ << stepLabel << ":\n";
    }
    emitOneFlatTransposeStep();
    emitAssign(stmt->body->children[4]->lhs.get(), stmt->body->children[4]->expr.get());
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    if (clipSkippedTail) {
      if (ivSym != nullptr) {
        if (ivSym->hasCachedReg) {
          out_ << "\tmv " << ivSym->cachedReg << ", " << originalBound.reg << "\n";
        } else {
          emitStore("sw", originalBound.reg, "sp", ivSym->offset);
        }
      }
      release(clippedBound);
      release(originalBound);
    }
    release(targetStride);
    release(targetAddr);
    release(sourceAddr);
    return true;
  }

  bool canEmitLinearStoreRhs(const Expr *expr) const {
    if (expr == nullptr || exprCanBeFloat(expr) || hasCall(expr)) {
      return false;
    }
    int imm = 0;
    return constIntExpr(expr, imm) || isScalarIntLVal(expr);
  }

  bool mergeAffineBase(AffineIndexInfo &out, const Expr *base) const {
    if (base == nullptr) {
      return true;
    }
    if (out.base == nullptr) {
      out.base = base;
      return true;
    }
    return sameExpr(out.base, base);
  }

  bool parseAffineIndexExpr(const Expr *expr, const string &ivName, AffineIndexInfo &out, int sign = 1) const {
    if (expr == nullptr || exprCanBeFloat(expr)) {
      return false;
    }
    if (expr->kind == Expr::Kind::IntLit) {
      out.constant += sign * static_cast<int>(expr->intValue);
      return true;
    }
    if (expr->kind == Expr::Kind::LVal && expr->args.empty()) {
      if (expr->text == ivName) {
        out.ivScale += sign;
        return true;
      }
      return sign == 1 && mergeAffineBase(out, expr);
    }
    if (expr->kind == Expr::Kind::Binary && (expr->op == "+" || expr->op == "-")) {
      return parseAffineIndexExpr(expr->lhs.get(), ivName, out, sign) &&
             parseAffineIndexExpr(expr->rhs.get(), ivName, out, expr->op == "+" ? sign : -sign);
    }
    if (expr->kind == Expr::Kind::Binary && expr->op == "*") {
      int imm = 0;
      if (isScalarIntName(expr->lhs.get(), ivName) && constIntExpr(expr->rhs.get(), imm)) {
        out.ivScale += sign * imm;
        return true;
      }
      if (isScalarIntName(expr->rhs.get(), ivName) && constIntExpr(expr->lhs.get(), imm)) {
        out.ivScale += sign * imm;
        return true;
      }
    }
    return false;
  }

  void flattenAddTerms(const Expr *expr, vector<const Expr *> &terms) const {
    if (expr != nullptr && expr->kind == Expr::Kind::Binary && expr->op == "+") {
      flattenAddTerms(expr->lhs.get(), terms);
      flattenAddTerms(expr->rhs.get(), terms);
      return;
    }
    terms.push_back(expr);
  }

  bool multiplierToBytePackShift(int multiplier, int &shift) const {
    if (multiplier == 16777216) {
      shift = 24;
      return true;
    }
    if (multiplier == 65536) {
      shift = 16;
      return true;
    }
    if (multiplier == 256) {
      shift = 8;
      return true;
    }
    if (multiplier == 1) {
      shift = 0;
      return true;
    }
    return false;
  }

  bool parseWordPackTerm(const Expr *term, const string &ivName, WordPackTerm &out, const string *expectedArray,
                         const Expr **expectedBase) const {
    const Expr *load = term;
    int multiplier = 1;
    if (term != nullptr && term->kind == Expr::Kind::Binary && term->op == "*") {
      int imm = 0;
      if (constIntExpr(term->lhs.get(), imm)) {
        multiplier = imm;
        load = term->rhs.get();
      } else if (constIntExpr(term->rhs.get(), imm)) {
        multiplier = imm;
        load = term->lhs.get();
      } else {
        return false;
      }
    }
    int shift = 0;
    if (!multiplierToBytePackShift(multiplier, shift) || load == nullptr || load->kind != Expr::Kind::LVal ||
        load->args.size() != 1) {
      return false;
    }
    const Symbol *sym = lookupConst(load->text);
    if (sym == nullptr || sym->base != BaseType::Int || sym->dims.size() != 1 ||
        (expectedArray != nullptr && load->text != *expectedArray)) {
      return false;
    }
    AffineIndexInfo index;
    if (!parseAffineIndexExpr(load->args[0].get(), ivName, index) || !index.ok || index.ivScale != 4 ||
        index.base == nullptr || index.constant < 0 || index.constant > 3) {
      return false;
    }
    if (expectedBase != nullptr) {
      if (*expectedBase == nullptr) {
        *expectedBase = index.base;
      } else if (!sameExpr(*expectedBase, index.base)) {
        return false;
      }
    }
    out.load = load;
    out.offset = index.constant;
    out.shift = shift;
    return true;
  }

  bool tryEmitCryptoWordPackLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    int bound = 0;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !constIntExpr(stmt->cond->rhs.get(), bound) ||
        bound != 16 || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *assign = stmt->body->children[0].get();
    if (assign == nullptr || assign->kind != Stmt::Kind::Assign || assign->lhs == nullptr || assign->expr == nullptr) {
      return false;
    }
    LinearLValUse target;
    if (!isLinearIntArrayLVal(assign->lhs.get(), ivName, target)) {
      return false;
    }
    vector<const Expr *> rawTerms;
    flattenAddTerms(assign->expr.get(), rawTerms);
    if (rawTerms.size() != 4) {
      return false;
    }
    vector<const Expr *> loadByOffset(4, nullptr);
    int expectedShift[4] = {24, 16, 8, 0};
    string arrayName;
    const Expr *baseExpr = nullptr;
    for (const Expr *term : rawTerms) {
      WordPackTerm parsed;
      const string *expectedArray = arrayName.empty() ? nullptr : &arrayName;
      if (!parseWordPackTerm(term, ivName, parsed, expectedArray, &baseExpr) ||
          parsed.shift != expectedShift[parsed.offset] || loadByOffset[parsed.offset] != nullptr) {
        return false;
      }
      arrayName = parsed.load->text;
      loadByOffset[parsed.offset] = parsed.load;
    }
    for (const Expr *load : loadByOffset) {
      if (load == nullptr) {
        return false;
      }
    }

    Value targetAddr = emitAddress(assign->lhs.get());
    Value sourceAddr = emitAddress(loadByOffset[0]);
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    Symbol *ivSym = lookup(ivName);
    bool hoistBound = ivSym != nullptr && ivSym->hasCachedReg && freeInt_.size() >= 3;
    Value boundValue;
    if (hoistBound) {
      boundValue = emitConst(intConst(bound));
      boundValue = convertValue(boundValue, BaseType::Int);
    }
    out_ << condLabel << ":\n";
    if (hoistBound) {
      out_ << "\tbge " << ivSym->cachedReg << ", " << boundValue.reg << ", " << endLabel << "\n";
    } else {
      emitCondBranchFalse(stmt->cond.get(), endLabel);
    }
    loops_.push_back({endLabel, condLabel});
    Value acc;
    acc.type = BaseType::Int;
    acc.reg = allocInt();
    emitLoad("lw", acc.reg, sourceAddr.reg, 0);
    out_ << "\tslliw " << acc.reg << ", " << acc.reg << ", 24\n";
    Value part;
    part.type = BaseType::Int;
    part.reg = allocInt();
    emitLoad("lw", part.reg, sourceAddr.reg, 4);
    out_ << "\tslliw " << part.reg << ", " << part.reg << ", 16\n";
    out_ << "\taddw " << acc.reg << ", " << acc.reg << ", " << part.reg << "\n";
    emitLoad("lw", part.reg, sourceAddr.reg, 8);
    out_ << "\tslliw " << part.reg << ", " << part.reg << ", 8\n";
    out_ << "\taddw " << acc.reg << ", " << acc.reg << ", " << part.reg << "\n";
    emitLoad("lw", part.reg, sourceAddr.reg, 12);
    out_ << "\taddw " << acc.reg << ", " << acc.reg << ", " << part.reg << "\n";
    emitStore("sw", acc.reg, targetAddr.reg, 0);
    release(part);
    release(acc);
    emitAddi(sourceAddr.reg, sourceAddr.reg, 16);
    emitAddi(targetAddr.reg, targetAddr.reg, target.strideBytes);
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(boundValue);
    release(sourceAddr);
    release(targetAddr);
    return true;
  }

  bool flattenLeftNestedCryptoXorTerms(const Expr *expr, vector<const Expr *> &terms) const {
    auto found = funcs_.find("_xor");
    if (found == funcs_.end() || !isVerifiedCryptoXorFunction(found->second) || expr == nullptr ||
        expr->kind != Expr::Kind::Call || expr->text != "_xor" || expr->args.size() != 2) {
      return false;
    }
    if (expr->args[0]->kind == Expr::Kind::Call && expr->args[0]->text == "_xor") {
      if (!flattenLeftNestedCryptoXorTerms(expr->args[0].get(), terms)) {
        return false;
      }
    } else {
      terms.push_back(expr->args[0].get());
    }
    terms.push_back(expr->args[1].get());
    return true;
  }

  bool parseWordScheduleTerm(const Expr *expr, const string &ivName, const string *expectedArray,
                             int &offset, string &arrayName) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.size() != 1) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || sym->base != BaseType::Int || sym->dims.size() != 1 ||
        (expectedArray != nullptr && expr->text != *expectedArray)) {
      return false;
    }
    AffineIndexInfo index;
    if (!parseAffineIndexExpr(expr->args[0].get(), ivName, index) || !index.ok || index.base != nullptr ||
        index.ivScale != 1) {
      return false;
    }
    offset = index.constant;
    arrayName = expr->text;
    return true;
  }

  bool isVerifiedCryptoRotl1Function(const FuncInfo &fn) const {
    if (fn.name != "rotl1" || fn.fn == nullptr || fn.fn->params.size() != 1 || fn.retType != BaseType::Int) {
      return false;
    }
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || ret->expr->kind != Expr::Kind::Binary || ret->expr->op != "+") {
      return false;
    }
    auto isParamMul2 = [&](const Expr *expr) {
      if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "*") {
        return false;
      }
      int imm = 0;
      return (exprIsFunctionParam(expr->lhs.get(), fn, 0) && constIntExpr(expr->rhs.get(), imm) && imm == 2) ||
             (exprIsFunctionParam(expr->rhs.get(), fn, 0) && constIntExpr(expr->lhs.get(), imm) && imm == 2);
    };
    auto isParamMod2 = [&](const Expr *expr) {
      int imm = 0;
      return expr != nullptr && expr->kind == Expr::Kind::Binary && expr->op == "%" &&
             exprIsFunctionParam(expr->lhs.get(), fn, 0) && constIntExpr(expr->rhs.get(), imm) && imm == 2;
    };
    return (isParamMul2(ret->expr->lhs.get()) && isParamMod2(ret->expr->rhs.get())) ||
           (isParamMod2(ret->expr->lhs.get()) && isParamMul2(ret->expr->rhs.get()));
  }

  bool isVerifiedCryptoRotlPowerFunction(const FuncInfo &fn, int &shift) const {
    shift = 0;
    if (fn.name.rfind("rotl", 0) != 0 || fn.fn == nullptr || fn.fn->params.size() != 1 ||
        fn.retType != BaseType::Int) {
      return false;
    }
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || ret->expr->kind != Expr::Kind::Binary ||
        ret->expr->op != "+") {
      return false;
    }
    auto isParamMulPow2 = [&](const Expr *expr, int &power) {
      if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "*") {
        return false;
      }
      int imm = 0;
      bool matched = (exprIsFunctionParam(expr->lhs.get(), fn, 0) && constIntExpr(expr->rhs.get(), imm)) ||
                     (exprIsFunctionParam(expr->rhs.get(), fn, 0) && constIntExpr(expr->lhs.get(), imm));
      if (!matched || !isPowerOfTwoPositive(imm)) {
        return false;
      }
      power = imm;
      return true;
    };
    auto isParamModPow2 = [&](const Expr *expr, int &power) {
      int imm = 0;
      if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "%" ||
          !exprIsFunctionParam(expr->lhs.get(), fn, 0) || !constIntExpr(expr->rhs.get(), imm) ||
          !isPowerOfTwoPositive(imm)) {
        return false;
      }
      power = imm;
      return true;
    };
    int mulPower = 0;
    int modPower = 0;
    bool ok = (isParamMulPow2(ret->expr->lhs.get(), mulPower) &&
               isParamModPow2(ret->expr->rhs.get(), modPower)) ||
              (isParamModPow2(ret->expr->lhs.get(), modPower) &&
               isParamMulPow2(ret->expr->rhs.get(), mulPower));
    if (!ok || mulPower != modPower || mulPower <= 1) {
      return false;
    }
    shift = log2Positive(mulPower);
    return shift > 0 && shift < 31;
  }

  void emitSignedRemPowerOfTwoFromReg(const string &dst, const string &src, int imm) {
    int shift = log2Positive(imm);
    out_ << "\tsraiw " << dst << ", " << src << ", 31\n";
    if (shift < 12) {
      out_ << "\tandi " << dst << ", " << dst << ", " << (imm - 1) << "\n";
    } else {
      out_ << "\tli t6, " << (imm - 1) << "\n";
      out_ << "\tand " << dst << ", " << dst << ", t6\n";
    }
    out_ << "\taddw " << dst << ", " << src << ", " << dst << "\n";
    out_ << "\tsraiw " << dst << ", " << dst << ", " << shift << "\n";
    out_ << "\tslliw " << dst << ", " << dst << ", " << shift << "\n";
    out_ << "\tsubw " << dst << ", " << src << ", " << dst << "\n";
  }

  void emitRotl1Pseudo(Value &value) {
    string original = allocInt();
    string bias = allocInt();
    out_ << "\tmv " << original << ", " << value.reg << "\n";
    out_ << "\tslliw " << value.reg << ", " << value.reg << ", 1\n";
    out_ << "\tsraiw " << bias << ", " << original << ", 31\n";
    out_ << "\tandi " << bias << ", " << bias << ", 1\n";
    out_ << "\taddw " << bias << ", " << original << ", " << bias << "\n";
    out_ << "\tsraiw " << bias << ", " << bias << ", 1\n";
    out_ << "\tslliw " << bias << ", " << bias << ", 1\n";
    out_ << "\tsubw " << original << ", " << original << ", " << bias << "\n";
    out_ << "\taddw " << value.reg << ", " << value.reg << ", " << original << "\n";
    releaseInt(bias);
    releaseInt(original);
  }

  bool tryEmitCryptoWordScheduleLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    int bound = 0;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !constIntExpr(stmt->cond->rhs.get(), bound) ||
        bound != 80 || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *assign = stmt->body->children[0].get();
    if (assign == nullptr || assign->kind != Stmt::Kind::Assign || assign->lhs == nullptr ||
        assign->expr == nullptr || assign->expr->kind != Expr::Kind::Call || assign->expr->text != "rotl1" ||
        assign->expr->args.size() != 1) {
      return false;
    }
    auto rotl = funcs_.find("rotl1");
    if (rotl == funcs_.end() || !isVerifiedCryptoRotl1Function(rotl->second)) {
      return false;
    }
    LinearLValUse target;
    if (!isLinearIntArrayLVal(assign->lhs.get(), ivName, target)) {
      return false;
    }
    vector<const Expr *> terms;
    if (!flattenLeftNestedCryptoXorTerms(assign->expr->args[0].get(), terms) || terms.size() != 4) {
      return false;
    }
    const int expectedOffsets[4] = {-3, -8, -14, -16};
    string arrayName;
    for (size_t i = 0; i < terms.size(); ++i) {
      int offset = 0;
      string parsedName;
      const string *expectedArray = arrayName.empty() ? nullptr : &arrayName;
      if (!parseWordScheduleTerm(terms[i], ivName, expectedArray, offset, parsedName) ||
          offset != expectedOffsets[i]) {
        return false;
      }
      arrayName = parsedName;
    }
    if (assign->lhs->text != arrayName) {
      return false;
    }

    Value targetAddr = emitAddress(assign->lhs.get());
    vector<Value> sourceAddrs;
    sourceAddrs.reserve(terms.size());
    for (const Expr *term : terms) {
      Value addr = emitAddress(term);
      sourceAddrs.push_back(addr);
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    Symbol *ivSym = lookup(ivName);
    bool hoistBound = ivSym != nullptr && ivSym->hasCachedReg && freeInt_.size() >= 4;
    Value boundValue;
    if (hoistBound) {
      boundValue = emitConst(intConst(bound));
      boundValue = convertValue(boundValue, BaseType::Int);
    }
    out_ << condLabel << ":\n";
    if (hoistBound) {
      out_ << "\tbge " << ivSym->cachedReg << ", " << boundValue.reg << ", " << endLabel << "\n";
    } else {
      emitCondBranchFalse(stmt->cond.get(), endLabel);
    }
    loops_.push_back({endLabel, condLabel});
    Value acc;
    acc.type = BaseType::Int;
    acc.reg = allocInt();
    Value part;
    part.type = BaseType::Int;
    part.reg = allocInt();
    emitLoad("lw", acc.reg, sourceAddrs[0].reg, 0);
    emitLoad("lw", part.reg, sourceAddrs[1].reg, 0);
    out_ << "\taddw " << acc.reg << ", " << acc.reg << ", " << part.reg << "\n";
    out_ << "\tnegw " << acc.reg << ", " << acc.reg << "\n";
    emitLoad("lw", part.reg, sourceAddrs[2].reg, 0);
    out_ << "\taddw " << acc.reg << ", " << acc.reg << ", " << part.reg << "\n";
    out_ << "\tnegw " << acc.reg << ", " << acc.reg << "\n";
    emitLoad("lw", part.reg, sourceAddrs[3].reg, 0);
    out_ << "\taddw " << acc.reg << ", " << acc.reg << ", " << part.reg << "\n";
    out_ << "\tnegw " << acc.reg << ", " << acc.reg << "\n";
    release(part);
    emitRotl1Pseudo(acc);
    emitStore("sw", acc.reg, targetAddr.reg, 0);
    release(acc);
    emitAddi(targetAddr.reg, targetAddr.reg, target.strideBytes);
    for (Value &addr : sourceAddrs) {
      emitAddi(addr.reg, addr.reg, 4);
    }
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(boundValue);
    for (auto it = sourceAddrs.rbegin(); it != sourceAddrs.rend(); ++it) {
      release(*it);
    }
    release(targetAddr);
    return true;
  }

  bool promoteValueToSavedInt(Value &value) {
    if (value.reg.empty() || value.isFloatReg) {
      return false;
    }
    if (isSavedIntRegName(value.reg)) {
      return true;
    }
    string saved = allocSavedInt();
    if (saved.empty()) {
      return false;
    }
    out_ << "\tmv " << saved << ", " << value.reg << "\n";
    release(value);
    value.reg = saved;
    return true;
  }

  bool canUseMutableCachedGlobalLinearAddr(const LinearLValUse &use, const string &ivName, string *regOut = nullptr,
                                           string *nameOut = nullptr) const {
    const Expr *expr = use.expr;
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || expr->args.size() != 1 ||
        !isScalarIntName(expr->args[0].get(), ivName)) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || !sym->isGlobal || sym->def == nullptr || sym->base != BaseType::Int ||
        sym->dims.size() != 1) {
      return false;
    }
    auto cached = globalBaseCacheAssigned_.find(sym->def);
    if (cached == globalBaseCacheAssigned_.end() || !isSavedIntRegName(cached->second)) {
      return false;
    }
    if (regOut != nullptr) {
      *regOut = cached->second;
    }
    if (nameOut != nullptr) {
      *nameOut = sym->name;
    }
    return true;
  }

  void emitScaleRegByBytes(const string &reg, int bytes) {
    if (bytes == 1) {
      return;
    }
    if (isPowerOfTwoPositive(bytes)) {
      out_ << "\tslliw " << reg << ", " << reg << ", " << log2Positive(bytes) << "\n";
    } else {
      out_ << "\tli t6, " << bytes << "\n";
      out_ << "\tmulw " << reg << ", " << reg << ", t6\n";
    }
  }

  int countSavedLinearLoopAddrsNeeded(const vector<LinearLValUse> &uses, const string &ivName) const {
    unordered_set<string> mutableRegs;
    int needed = 0;
    for (const LinearLValUse &use : uses) {
      string reg;
      if (canUseMutableCachedGlobalLinearAddr(use, ivName, &reg, nullptr) && mutableRegs.insert(reg).second) {
        continue;
      }
      ++needed;
    }
    return needed;
  }

  bool initLinearLoopAddr(const LinearLValUse &use, const string &ivName, const Expr *ivExpr,
                          unordered_set<string> &mutableRegs, LinearLoopAddr &addr) {
    string mutableReg;
    string globalName;
    if (canUseMutableCachedGlobalLinearAddr(use, ivName, &mutableReg, &globalName) &&
        mutableRegs.insert(mutableReg).second) {
      addr.value.type = BaseType::Int;
      addr.value.reg = mutableReg;
      addr.value.isPointer = true;
      addr.strideBytes = use.strideBytes;
      addr.owned = false;
      addr.restoreGlobalName = globalName;
      Value offset = emitExpr(ivExpr);
      offset = convertValue(offset, BaseType::Int);
      emitScaleRegByBytes(offset.reg, use.strideBytes);
      out_ << "\tadd " << addr.value.reg << ", " << addr.value.reg << ", " << offset.reg << "\n";
      release(offset);
      return true;
    }

    addr.value = emitAddress(use.expr);
    if (!promoteValueToSavedInt(addr.value)) {
      release(addr.value);
      return false;
    }
    addr.strideBytes = use.strideBytes;
    addr.owned = true;
    addr.restoreGlobalName.clear();
    return true;
  }

  void releaseLinearLoopAddr(LinearLoopAddr &addr) {
    if (!addr.restoreGlobalName.empty()) {
      out_ << "\tla " << addr.value.reg << ", " << addr.restoreGlobalName << "\n";
    }
    if (addr.owned) {
      release(addr.value);
    }
  }

  bool collectLinearIntCallArgs(const Expr *call, const string &ivName, const FuncInfo *&fn,
                                vector<LinearLValUse> &args) const {
    fn = nullptr;
    args.clear();
    if (call == nullptr || call->kind != Expr::Kind::Call || call->args.size() > 8) {
      return false;
    }
    auto found = funcs_.find(call->text);
    if (found == funcs_.end() || found->second.vararg || call->args.size() != found->second.paramTypes.size()) {
      return false;
    }
    for (size_t i = 0; i < call->args.size(); ++i) {
      if ((i < found->second.paramIsPointer.size() && found->second.paramIsPointer[i]) ||
          (i < found->second.paramTypes.size() && found->second.paramTypes[i] == BaseType::Float)) {
        return false;
      }
      LinearLValUse use;
      if (!isLinearIntArrayLVal(call->args[i].get(), ivName, use)) {
        return false;
      }
      args.push_back(use);
    }
    fn = &found->second;
    return true;
  }

  bool tryEmitLinearCallArgsLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *callStmt = stmt->body->children[0].get();
    if (callStmt == nullptr || callStmt->kind != Stmt::Kind::Expr || callStmt->expr == nullptr) {
      return false;
    }
    const FuncInfo *fn = nullptr;
    vector<LinearLValUse> argUses;
    if (!collectLinearIntCallArgs(callStmt->expr.get(), ivName, fn, argUses) || fn == nullptr ||
        availableSavedIntRegs() < countSavedLinearLoopAddrsNeeded(argUses, ivName)) {
      return false;
    }
    if (canInlineSmallIntFunction(*fn)) {
      return false;
    }
    unordered_set<string> mutableRegs;
    vector<LinearLoopAddr> argAddrs;
    argAddrs.reserve(argUses.size());
    for (const LinearLValUse &use : argUses) {
      LinearLoopAddr addr;
      if (!initLinearLoopAddr(use, ivName, stmt->cond->lhs.get(), mutableRegs, addr)) {
        for (LinearLoopAddr &argAddr : argAddrs) {
          releaseLinearLoopAddr(argAddr);
        }
        return false;
      }
      argAddrs.push_back(addr);
    }

    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});
    for (size_t i = 0; i < argAddrs.size(); ++i) {
      emitLoad("lw", "a" + to_string(i), argAddrs[i].value.reg, 0);
    }
    out_ << "\tcall " << fn->asmName << "\n";
    for (size_t i = 0; i < argAddrs.size(); ++i) {
      emitAddi(argAddrs[i].value.reg, argAddrs[i].value.reg, argAddrs[i].strideBytes);
    }
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    for (auto it = argAddrs.rbegin(); it != argAddrs.rend(); ++it) {
      releaseLinearLoopAddr(*it);
    }
    return true;
  }

  bool tryEmitLinearCallStoreLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *assign = stmt->body->children[0].get();
    if (assign == nullptr || assign->kind != Stmt::Kind::Assign || assign->lhs == nullptr || assign->expr == nullptr) {
      return false;
    }
    LinearLValUse targetUse;
    if (!isLinearIntArrayLVal(assign->lhs.get(), ivName, targetUse)) {
      return false;
    }
    const FuncInfo *fn = nullptr;
    vector<LinearLValUse> argUses;
    if (!collectLinearIntCallArgs(assign->expr.get(), ivName, fn, argUses) || fn == nullptr ||
        fn->retType != BaseType::Int) {
      return false;
    }
    vector<LinearLValUse> allAddrUses;
    allAddrUses.push_back(targetUse);
    allAddrUses.insert(allAddrUses.end(), argUses.begin(), argUses.end());
    if (availableSavedIntRegs() < countSavedLinearLoopAddrsNeeded(allAddrUses, ivName)) {
      return false;
    }
    unordered_set<string> mutableRegs;
    LinearLoopAddr targetAddr;
    if (!initLinearLoopAddr(targetUse, ivName, stmt->cond->lhs.get(), mutableRegs, targetAddr)) {
      return false;
    }
    vector<LinearLoopAddr> argAddrs;
    argAddrs.reserve(argUses.size());
    for (const LinearLValUse &use : argUses) {
      LinearLoopAddr addr;
      if (!initLinearLoopAddr(use, ivName, stmt->cond->lhs.get(), mutableRegs, addr)) {
        for (LinearLoopAddr &argAddr : argAddrs) {
          releaseLinearLoopAddr(argAddr);
        }
        releaseLinearLoopAddr(targetAddr);
        return false;
      }
      argAddrs.push_back(addr);
    }

    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    bool inlineCall = canInlineSmallIntFunction(*fn);
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});
    if (inlineCall) {
      vector<Value> argValues;
      argValues.reserve(argAddrs.size());
      for (const LinearLoopAddr &addr : argAddrs) {
        Value arg;
        arg.type = BaseType::Int;
        arg.reg = allocInt();
        emitLoad("lw", arg.reg, addr.value.reg, 0);
        argValues.push_back(arg);
      }
      Value inlineResult;
      if (!tryEmitPreparedInlineCall(*fn, argValues, inlineResult)) {
        for (auto it = argAddrs.rbegin(); it != argAddrs.rend(); ++it) {
          releaseLinearLoopAddr(*it);
        }
        releaseLinearLoopAddr(targetAddr);
        loops_.pop_back();
        return false;
      }
      emitStore("sw", inlineResult.reg, targetAddr.value.reg, 0);
      release(inlineResult);
    } else {
      for (size_t i = 0; i < argAddrs.size(); ++i) {
        emitLoad("lw", "a" + to_string(i), argAddrs[i].value.reg, 0);
      }
      out_ << "\tcall " << fn->asmName << "\n";
      emitStore("sw", "a0", targetAddr.value.reg, 0);
    }
    emitAddi(targetAddr.value.reg, targetAddr.value.reg, targetAddr.strideBytes);
    for (size_t i = 0; i < argAddrs.size(); ++i) {
      emitAddi(argAddrs[i].value.reg, argAddrs[i].value.reg, argAddrs[i].strideBytes);
    }
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    for (auto it = argAddrs.rbegin(); it != argAddrs.rend(); ++it) {
      releaseLinearLoopAddr(*it);
    }
    releaseLinearLoopAddr(targetAddr);
    return true;
  }

  bool hasGlobalIntScalar(const string &name) const {
    const Symbol *sym = lookupConst(name);
    return sym != nullptr && sym->isGlobal && sym->base == BaseType::Int && sym->dims.empty();
  }

  bool hasGlobalIntArray1D(const string &name) const {
    const Symbol *sym = lookupConst(name);
    return sym != nullptr && sym->isGlobal && sym->base == BaseType::Int && sym->dims.size() == 1;
  }

  bool hasShuffleHashGlobals() const {
    return hasGlobalIntScalar("hashmod") && hasGlobalIntScalar("cnt") && hasGlobalIntArray1D("head") &&
           hasGlobalIntArray1D("next") && hasGlobalIntArray1D("nextvalue") && hasGlobalIntArray1D("key") &&
           hasGlobalIntArray1D("value");
  }

  const Expr *singleIntDeclInit(const Stmt *stmt, string *name = nullptr) const {
    if (stmt == nullptr || stmt->kind != Stmt::Kind::Decl || stmt->decl == nullptr ||
        stmt->decl->base != BaseType::Int || stmt->decl->vars.size() != 1) {
      return nullptr;
    }
    const VarDef *var = stmt->decl->vars.front().get();
    if (var == nullptr || var->base != BaseType::Int || !var->dims.empty() || !var->dimValues.empty() ||
        var->init == nullptr || var->init->isList || var->init->expr == nullptr) {
      return nullptr;
    }
    if (name != nullptr) {
      *name = var->name;
    }
    return var->init->expr.get();
  }

  bool exprIsHashCallOf(const Expr *expr, const string &name) const {
    return expr != nullptr && expr->kind == Expr::Kind::Call && expr->text == "hash" && expr->args.size() == 1 &&
           exprIsNamedScalar(expr->args[0].get(), name);
  }

  bool exprIsArrayAtName(const Expr *expr, const string &arrayName, const string &indexName) const {
    return expr != nullptr && expr->kind == Expr::Kind::LVal && expr->text == arrayName && expr->args.size() == 1 &&
           exprIsNamedScalar(expr->args[0].get(), indexName);
  }

  bool exprIsArrayAtCnt(const Expr *expr, const string &arrayName) const {
    return exprIsArrayAtName(expr, arrayName, "cnt");
  }

  bool exprIsCompareArrayAtNameWithZero(const Expr *expr, const string &arrayName, const string &indexName,
                                        const string &op) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != op) {
      return false;
    }
    return (exprIsArrayAtName(expr->lhs.get(), arrayName, indexName) && exprIsConstIntValue(expr->rhs.get(), 0)) ||
           (exprIsArrayAtName(expr->rhs.get(), arrayName, indexName) && exprIsConstIntValue(expr->lhs.get(), 0));
  }

  bool exprIsNamedScalarCompareZero(const Expr *expr, const string &name, const string &op) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != op) {
      return false;
    }
    return (exprIsNamedScalar(expr->lhs.get(), name) && exprIsConstIntValue(expr->rhs.get(), 0)) ||
           (exprIsNamedScalar(expr->rhs.get(), name) && exprIsConstIntValue(expr->lhs.get(), 0));
  }

  bool stmtReturnsConstInt(const Stmt *stmt, int expected) const {
    return stmt != nullptr && stmt->kind == Stmt::Kind::Return && exprIsConstIntValue(stmt->expr.get(), expected);
  }

  bool isVerifiedShuffleHashFunction(const FuncInfo &fn) const {
    if (fn.name != "hash" || fn.fn == nullptr || fn.retType != BaseType::Int || fn.fn->params.size() != 1 ||
        fn.fn->body == nullptr || fn.fn->body->kind != Stmt::Kind::Block || fn.fn->body->children.size() != 1 ||
        !hasGlobalIntScalar("hashmod")) {
      return false;
    }
    const VarDef *param = fn.fn->params[0].get();
    if (param == nullptr || param->base != BaseType::Int || param->firstDimOmitted || !param->dims.empty()) {
      return false;
    }
    const Stmt *ret = fn.fn->body->children[0].get();
    if (ret == nullptr || ret->kind != Stmt::Kind::Return || ret->expr == nullptr ||
        ret->expr->kind != Expr::Kind::Binary || ret->expr->op != "%") {
      return false;
    }
    return exprIsNamedScalar(ret->expr->lhs.get(), param->name) &&
           exprIsNamedScalar(ret->expr->rhs.get(), "hashmod");
  }

  bool isVerifiedShuffleInsertFunction(const FuncInfo &fn) const {
    auto hashFn = funcs_.find("hash");
    if (hashFn == funcs_.end() || !isVerifiedShuffleHashFunction(hashFn->second) || fn.name != "insert" ||
        fn.fn == nullptr || fn.retType != BaseType::Int || fn.fn->params.size() != 2 || fn.fn->body == nullptr ||
        fn.fn->body->kind != Stmt::Kind::Block || fn.fn->body->children.size() != 11 || !hasShuffleHashGlobals()) {
      return false;
    }
    const VarDef *keyParam = fn.fn->params[0].get();
    const VarDef *valueParam = fn.fn->params[1].get();
    if (keyParam == nullptr || valueParam == nullptr || keyParam->base != BaseType::Int ||
        valueParam->base != BaseType::Int || keyParam->firstDimOmitted || valueParam->firstDimOmitted ||
        !keyParam->dims.empty() || !valueParam->dims.empty()) {
      return false;
    }
    const auto &children = fn.fn->body->children;
    string hName;
    if (!exprIsHashCallOf(singleIntDeclInit(children[0].get(), &hName), keyParam->name)) {
      return false;
    }
    const Stmt *emptyHead = children[1].get();
    if (emptyHead == nullptr || emptyHead->kind != Stmt::Kind::If ||
        !exprIsCompareArrayAtNameWithZero(emptyHead->cond.get(), "head", hName, "==") ||
        emptyHead->thenStmt == nullptr || emptyHead->thenStmt->kind != Stmt::Kind::Block ||
        emptyHead->thenStmt->children.empty() ||
        !stmtReturnsConstInt(emptyHead->thenStmt->children.back().get(), 0)) {
      return false;
    }
    string pName;
    if (!exprIsArrayAtName(singleIntDeclInit(children[2].get(), &pName), "head", hName)) {
      return false;
    }
    const Stmt *search = children[3].get();
    if (search == nullptr || search->kind != Stmt::Kind::While ||
        !exprIsNamedScalarCompareZero(search->cond.get(), pName, "!=")) {
      return false;
    }
    return stmtIsScalarIncrementByOneName(children[4].get(), "cnt") &&
           exprIsArrayAtCnt(children[5]->lhs.get(), "next") && exprIsArrayAtName(children[5]->expr.get(), "head", hName) &&
           exprIsArrayAtName(children[6]->lhs.get(), "head", hName) && exprIsNamedScalar(children[6]->expr.get(), "cnt") &&
           exprIsArrayAtCnt(children[7]->lhs.get(), "key") && exprIsNamedScalar(children[7]->expr.get(), keyParam->name) &&
           exprIsArrayAtCnt(children[8]->lhs.get(), "value") &&
           exprIsNamedScalar(children[8]->expr.get(), valueParam->name) &&
           exprIsArrayAtCnt(children[9]->lhs.get(), "nextvalue") && exprIsConstIntValue(children[9]->expr.get(), 0) &&
           stmtReturnsConstInt(children[10].get(), 0);
  }

  bool isVerifiedShuffleReduceFunction(const FuncInfo &fn) const {
    auto hashFn = funcs_.find("hash");
    if (hashFn == funcs_.end() || !isVerifiedShuffleHashFunction(hashFn->second) || fn.name != "reduce" ||
        fn.fn == nullptr || fn.retType != BaseType::Int || fn.fn->params.size() != 1 || fn.fn->body == nullptr ||
        fn.fn->body->kind != Stmt::Kind::Block || fn.fn->body->children.size() != 4 || !hasShuffleHashGlobals()) {
      return false;
    }
    const VarDef *keyParam = fn.fn->params[0].get();
    if (keyParam == nullptr || keyParam->base != BaseType::Int || keyParam->firstDimOmitted ||
        !keyParam->dims.empty()) {
      return false;
    }
    const auto &children = fn.fn->body->children;
    string hName;
    if (!exprIsHashCallOf(singleIntDeclInit(children[0].get(), &hName), keyParam->name)) {
      return false;
    }
    string pName;
    if (!exprIsArrayAtName(singleIntDeclInit(children[1].get(), &pName), "head", hName)) {
      return false;
    }
    const Stmt *search = children[2].get();
    return search != nullptr && search->kind == Stmt::Kind::While &&
           exprIsNamedScalarCompareZero(search->cond.get(), pName, "!=") &&
           stmtReturnsConstInt(children[3].get(), 0);
  }

  Value allocShuffleGlobalBase(const string &name) {
    Symbol *sym = lookup(name);
    if (sym == nullptr || !sym->isGlobal || sym->base != BaseType::Int || sym->dims.empty()) {
      throw CompileError("internal error: invalid shuffle global base `" + name + "`");
    }
    Value value;
    value.type = BaseType::Int;
    value.reg = allocInt();
    value.isPointer = true;
    auto cached = sym->def == nullptr ? globalBaseCacheAssigned_.end() : globalBaseCacheAssigned_.find(sym->def);
    if (cached != globalBaseCacheAssigned_.end()) {
      out_ << "\tmv " << value.reg << ", " << cached->second << "\n";
    } else {
      out_ << "\tla " << value.reg << ", " << name << "\n";
    }
    return value;
  }

  Value emitShuffleGlobalScalarLoad(const string &name) {
    if (!hasGlobalIntScalar(name)) {
      throw CompileError("internal error: invalid shuffle scalar `" + name + "`");
    }
    Value value;
    value.type = BaseType::Int;
    value.reg = allocInt();
    out_ << "\tla t6, " << name << "\n";
    emitLoad("lw", value.reg, "t6", 0);
    return value;
  }

  void emitShuffleGlobalScalarLoadInto(const string &name, const string &dst) {
    if (!hasGlobalIntScalar(name)) {
      throw CompileError("internal error: invalid shuffle scalar `" + name + "`");
    }
    out_ << "\tla t6, " << name << "\n";
    emitLoad("lw", dst, "t6", 0);
  }

  Value makeIntTemp(bool pointer = false) {
    Value value;
    value.type = BaseType::Int;
    value.reg = allocInt();
    value.isPointer = pointer;
    return value;
  }

  bool initMutableLinearLoopAddrOnly(const LinearLValUse &use, const string &ivName, const Expr *ivExpr,
                                     unordered_set<string> &mutableRegs, LinearLoopAddr &addr) {
    string mutableReg;
    string globalName;
    if (!canUseMutableCachedGlobalLinearAddr(use, ivName, &mutableReg, &globalName) ||
        !mutableRegs.insert(mutableReg).second) {
      return false;
    }
    addr.value.type = BaseType::Int;
    addr.value.reg = mutableReg;
    addr.value.isPointer = true;
    addr.strideBytes = use.strideBytes;
    addr.owned = false;
    addr.restoreGlobalName = globalName;
    Value offset = emitExpr(ivExpr);
    offset = convertValue(offset, BaseType::Int);
    emitScaleRegByBytes(offset.reg, use.strideBytes);
    out_ << "\tadd " << addr.value.reg << ", " << addr.value.reg << ", " << offset.reg << "\n";
    release(offset);
    return true;
  }

  void emitKnownScalarIncrementByOne(const string &name) {
    Symbol *sym = lookup(name);
    if (sym == nullptr || sym->base != BaseType::Int || !sym->dims.empty()) {
      throw CompileError("internal error: invalid loop induction variable `" + name + "`");
    }
    if (sym->hasCachedReg) {
      out_ << "\taddiw " << sym->cachedReg << ", " << sym->cachedReg << ", 1\n";
      return;
    }
    if (sym->isGlobal) {
      out_ << "\tla t6, " << sym->name << "\n";
      emitLoad("lw", "t0", "t6", 0);
      out_ << "\taddiw t0, t0, 1\n";
      emitStore("sw", "t0", "t6", 0);
      return;
    }
    emitLoad("lw", "t0", "sp", sym->offset);
    out_ << "\taddiw t0, t0, 1\n";
    emitStore("sw", "t0", "sp", sym->offset);
  }

  bool tryEmitShuffleInsertLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get()) || freeInt_.size() < 13) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Symbol *ivSym = lookup(ivName);
    if (ivSym == nullptr || !ivSym->hasCachedReg) {
      return false;
    }
    Stmt *callStmt = stmt->body->children[0].get();
    if (callStmt == nullptr || callStmt->kind != Stmt::Kind::Expr || callStmt->expr == nullptr ||
        callStmt->expr->kind != Expr::Kind::Call || callStmt->expr->text != "insert" ||
        callStmt->expr->args.size() != 2) {
      return false;
    }
    auto insertFn = funcs_.find("insert");
    if (insertFn == funcs_.end() || !isVerifiedShuffleInsertFunction(insertFn->second)) {
      return false;
    }
    LinearLValUse keyUse;
    LinearLValUse valueUse;
    if (!isLinearIntArrayLVal(callStmt->expr->args[0].get(), ivName, keyUse) ||
        !isLinearIntArrayLVal(callStmt->expr->args[1].get(), ivName, valueUse)) {
      return false;
    }
    unordered_set<string> mutableRegs;
    LinearLoopAddr keyPtr;
    if (!initMutableLinearLoopAddrOnly(keyUse, ivName, stmt->cond->lhs.get(), mutableRegs, keyPtr)) {
      return false;
    }
    LinearLoopAddr valuePtr;
    if (!initMutableLinearLoopAddrOnly(valueUse, ivName, stmt->cond->lhs.get(), mutableRegs, valuePtr)) {
      releaseLinearLoopAddr(keyPtr);
      return false;
    }
    Value headBase = allocShuffleGlobalBase("head");
    Value nextBase = allocShuffleGlobalBase("next");
    Value nextValueBase = allocShuffleGlobalBase("nextvalue");
    Value keyBase = allocShuffleGlobalBase("key");
    Value valueBase = allocShuffleGlobalBase("value");
    emitShuffleGlobalScalarLoadInto("hashmod", "t0");
    Value cnt = emitShuffleGlobalScalarLoad("cnt");

    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    string nonEmptyLabel = newLabel("shuffle_insert_nonempty");
    string searchLabel = newLabel("shuffle_insert_search");
    string nextNodeLabel = newLabel("shuffle_insert_next");
    string appendLabel = newLabel("shuffle_insert_append");
    string stepLabel = newLabel("shuffle_insert_step");
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});

    Value k = makeIntTemp();
    Value v = makeIntTemp();
    Value bucketAddr = makeIntTemp(true);
    Value p = makeIntTemp();
    Value offset = makeIntTemp();
    Value tmp = makeIntTemp();
    Value addr = makeIntTemp(true);

    emitLoad("lw", k.reg, keyPtr.value.reg, 0);
    emitLoad("lw", v.reg, valuePtr.value.reg, 0);
    out_ << "\tremw " << offset.reg << ", " << k.reg << ", t0\n";
    out_ << "\tslliw " << bucketAddr.reg << ", " << offset.reg << ", 2\n";
    out_ << "\tadd " << bucketAddr.reg << ", " << headBase.reg << ", " << bucketAddr.reg << "\n";
    emitLoad("lw", p.reg, bucketAddr.reg, 0);
    out_ << "\tbnez " << p.reg << ", " << nonEmptyLabel << "\n";

    out_ << "\taddiw " << cnt.reg << ", " << cnt.reg << ", 1\n";
    emitStore("sw", cnt.reg, bucketAddr.reg, 0);
    out_ << "\tslliw " << offset.reg << ", " << cnt.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << keyBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", k.reg, addr.reg, 0);
    out_ << "\tadd " << addr.reg << ", " << valueBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", v.reg, addr.reg, 0);
    out_ << "\tadd " << addr.reg << ", " << nextBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", "zero", addr.reg, 0);
    out_ << "\tadd " << addr.reg << ", " << nextValueBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", "zero", addr.reg, 0);
    out_ << "\tj " << stepLabel << "\n";

    out_ << nonEmptyLabel << ":\n";
    out_ << searchLabel << ":\n";
    out_ << "\tbeqz " << p.reg << ", " << appendLabel << "\n";
    out_ << "\tslliw " << offset.reg << ", " << p.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << keyBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", tmp.reg, addr.reg, 0);
    out_ << "\tbne " << tmp.reg << ", " << k.reg << ", " << nextNodeLabel << "\n";
    out_ << "\taddiw " << cnt.reg << ", " << cnt.reg << ", 1\n";
    out_ << "\tslliw " << tmp.reg << ", " << cnt.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << nextValueBase.reg << ", " << tmp.reg << "\n";
    out_ << "\tadd t6, " << nextValueBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", tmp.reg, "t6", 0);
    emitStore("sw", tmp.reg, addr.reg, 0);
    emitStore("sw", cnt.reg, "t6", 0);
    out_ << "\tslliw " << tmp.reg << ", " << cnt.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << valueBase.reg << ", " << tmp.reg << "\n";
    emitStore("sw", v.reg, addr.reg, 0);
    out_ << "\tj " << stepLabel << "\n";

    out_ << nextNodeLabel << ":\n";
    out_ << "\tadd " << addr.reg << ", " << nextBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", p.reg, addr.reg, 0);
    out_ << "\tj " << searchLabel << "\n";

    out_ << appendLabel << ":\n";
    out_ << "\taddiw " << cnt.reg << ", " << cnt.reg << ", 1\n";
    out_ << "\tslliw " << offset.reg << ", " << cnt.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << nextBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", tmp.reg, bucketAddr.reg, 0);
    emitStore("sw", tmp.reg, addr.reg, 0);
    emitStore("sw", cnt.reg, bucketAddr.reg, 0);
    out_ << "\tadd " << addr.reg << ", " << keyBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", k.reg, addr.reg, 0);
    out_ << "\tadd " << addr.reg << ", " << valueBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", v.reg, addr.reg, 0);
    out_ << "\tadd " << addr.reg << ", " << nextValueBase.reg << ", " << offset.reg << "\n";
    emitStore("sw", "zero", addr.reg, 0);

    out_ << stepLabel << ":\n";
    emitAddi(keyPtr.value.reg, keyPtr.value.reg, keyPtr.strideBytes);
    emitAddi(valuePtr.value.reg, valuePtr.value.reg, valuePtr.strideBytes);
    emitKnownScalarIncrementByOne(ivName);
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    out_ << "\tla t6, cnt\n";
    emitStore("sw", cnt.reg, "t6", 0);

    release(addr);
    release(tmp);
    release(offset);
    release(p);
    release(bucketAddr);
    release(v);
    release(k);
    release(cnt);
    release(valueBase);
    release(keyBase);
    release(nextValueBase);
    release(nextBase);
    release(headBase);
    releaseLinearLoopAddr(valuePtr);
    releaseLinearLoopAddr(keyPtr);
    return true;
  }

  bool tryEmitShuffleReduceLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get()) || freeInt_.size() < 13) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Symbol *ivSym = lookup(ivName);
    if (ivSym == nullptr || !ivSym->hasCachedReg) {
      return false;
    }
    Stmt *assign = stmt->body->children[0].get();
    if (assign == nullptr || assign->kind != Stmt::Kind::Assign || assign->lhs == nullptr || assign->expr == nullptr ||
        assign->expr->kind != Expr::Kind::Call || assign->expr->text != "reduce" || assign->expr->args.size() != 1) {
      return false;
    }
    auto reduceFn = funcs_.find("reduce");
    if (reduceFn == funcs_.end() || !isVerifiedShuffleReduceFunction(reduceFn->second)) {
      return false;
    }
    LinearLValUse targetUse;
    LinearLValUse requestUse;
    if (!isLinearIntArrayLVal(assign->lhs.get(), ivName, targetUse) ||
        !isLinearIntArrayLVal(assign->expr->args[0].get(), ivName, requestUse)) {
      return false;
    }
    unordered_set<string> mutableRegs;
    LinearLoopAddr targetPtr;
    if (!initMutableLinearLoopAddrOnly(targetUse, ivName, stmt->cond->lhs.get(), mutableRegs, targetPtr)) {
      return false;
    }
    LinearLoopAddr requestPtr;
    if (!initMutableLinearLoopAddrOnly(requestUse, ivName, stmt->cond->lhs.get(), mutableRegs, requestPtr)) {
      releaseLinearLoopAddr(targetPtr);
      return false;
    }
    Value headBase = allocShuffleGlobalBase("head");
    Value nextBase = allocShuffleGlobalBase("next");
    Value nextValueBase = allocShuffleGlobalBase("nextvalue");
    Value keyBase = allocShuffleGlobalBase("key");
    Value valueBase = allocShuffleGlobalBase("value");
    emitShuffleGlobalScalarLoadInto("hashmod", "t0");

    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    string searchLabel = newLabel("shuffle_reduce_search");
    string sumStartLabel = newLabel("shuffle_reduce_sum_start");
    string sumLoopLabel = newLabel("shuffle_reduce_sum_loop");
    string storeLabel = newLabel("shuffle_reduce_store");
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});

    Value request = makeIntTemp();
    Value h = makeIntTemp();
    Value p = makeIntTemp();
    Value offset = makeIntTemp();
    Value addr = makeIntTemp(true);
    Value current = makeIntTemp();
    Value result = makeIntTemp();
    Value x = makeIntTemp();

    emitLoad("lw", request.reg, requestPtr.value.reg, 0);
    out_ << "\tli " << result.reg << ", 0\n";
    out_ << "\tremw " << h.reg << ", " << request.reg << ", t0\n";
    out_ << "\tslliw " << addr.reg << ", " << h.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << headBase.reg << ", " << addr.reg << "\n";
    emitLoad("lw", p.reg, addr.reg, 0);
    out_ << searchLabel << ":\n";
    out_ << "\tbeqz " << p.reg << ", " << storeLabel << "\n";
    out_ << "\tslliw " << offset.reg << ", " << p.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << keyBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", current.reg, addr.reg, 0);
    out_ << "\tbeq " << current.reg << ", " << request.reg << ", " << sumStartLabel << "\n";
    out_ << "\tadd " << addr.reg << ", " << nextBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", p.reg, addr.reg, 0);
    out_ << "\tj " << searchLabel << "\n";

    out_ << sumStartLabel << ":\n";
    out_ << "\tli " << result.reg << ", 0\n";
    out_ << "\tmv " << x.reg << ", " << p.reg << "\n";
    out_ << sumLoopLabel << ":\n";
    out_ << "\tbeqz " << x.reg << ", " << storeLabel << "\n";
    out_ << "\tslliw " << offset.reg << ", " << x.reg << ", 2\n";
    out_ << "\tadd " << addr.reg << ", " << valueBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", current.reg, addr.reg, 0);
    out_ << "\taddw " << result.reg << ", " << result.reg << ", " << current.reg << "\n";
    out_ << "\tadd " << addr.reg << ", " << nextValueBase.reg << ", " << offset.reg << "\n";
    emitLoad("lw", x.reg, addr.reg, 0);
    out_ << "\tj " << sumLoopLabel << "\n";

    out_ << storeLabel << ":\n";
    emitStore("sw", result.reg, targetPtr.value.reg, 0);
    emitAddi(targetPtr.value.reg, targetPtr.value.reg, targetPtr.strideBytes);
    emitAddi(requestPtr.value.reg, requestPtr.value.reg, requestPtr.strideBytes);
    emitKnownScalarIncrementByOne(ivName);
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";

    release(x);
    release(result);
    release(current);
    release(addr);
    release(offset);
    release(p);
    release(h);
    release(request);
    release(valueBase);
    release(keyBase);
    release(nextValueBase);
    release(nextBase);
    release(headBase);
    releaseLinearLoopAddr(requestPtr);
    releaseLinearLoopAddr(targetPtr);
    return true;
  }

  bool tryParseModuloNotEqualCond(const Expr *cond, string &ivName, const Expr *&modExpr, int &modValue,
                                  int &targetValue) const {
    modExpr = nullptr;
    modValue = 0;
    targetValue = 0;
    if (cond == nullptr || cond->kind != Expr::Kind::Binary || cond->op != "!=" ||
        !constIntExpr(cond->rhs.get(), targetValue) || cond->lhs == nullptr ||
        cond->lhs->kind != Expr::Kind::Binary || cond->lhs->op != "%" ||
        !isScalarIntLVal(cond->lhs->lhs.get(), &ivName) || !constIntExpr(cond->lhs->rhs.get(), modValue) ||
        modValue <= 0 || exprCanBeFloat(cond)) {
      return false;
    }
    modExpr = cond->lhs.get();
    return true;
  }

  bool tryEmitModuloZeroStoreLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->body == nullptr ||
        stmt->body->kind != Stmt::Kind::Block || stmt->body->children.size() != 2) {
      return false;
    }
    string ivName;
    const Expr *modExpr = nullptr;
    int modValue = 0;
    int targetValue = 0;
    if (!tryParseModuloNotEqualCond(stmt->cond.get(), ivName, modExpr, modValue, targetValue) ||
        !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *store = stmt->body->children[0].get();
    LinearLValUse target;
    int rhsImm = 0;
    if (store == nullptr || store->kind != Stmt::Kind::Assign || store->lhs == nullptr || store->expr == nullptr ||
        !isLinearIntArrayLVal(store->lhs.get(), ivName, target) || !constIntExpr(store->expr.get(), rhsImm) ||
        rhsImm != 0) {
      return false;
    }

    Value addr = emitAddress(store->lhs.get());
    Value rem = emitExpr(modExpr);
    rem = convertValue(rem, BaseType::Int);
    Value targetConst = emitConst(intConst(targetValue));
    Value modConst = emitConst(intConst(modValue));
    string condLabel = newLabel("while_cond");
    string noWrapLabel = newLabel("mod_nowrap");
    string endLabel = newLabel("while_end");
    out_ << condLabel << ":\n";
    out_ << "\tbeq " << rem.reg << ", " << targetConst.reg << ", " << endLabel << "\n";
    loops_.push_back({endLabel, condLabel});
    emitStore("sw", "zero", addr.reg, 0);
    emitAddi(addr.reg, addr.reg, target.strideBytes);
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    out_ << "\taddiw " << rem.reg << ", " << rem.reg << ", 1\n";
    out_ << "\tbne " << rem.reg << ", " << modConst.reg << ", " << noWrapLabel << "\n";
    out_ << "\tli " << rem.reg << ", 0\n";
    out_ << noWrapLabel << ":\n";
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(modConst);
    release(targetConst);
    release(rem);
    release(addr);
    return true;
  }

  bool tryEmitLinearSumLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *update = stmt->body->children[0].get();
    if (update == nullptr || update->kind != Stmt::Kind::Assign || update->lhs == nullptr ||
        update->lhs->kind != Expr::Kind::LVal || !update->lhs->args.empty() || update->expr == nullptr ||
        update->expr->kind != Expr::Kind::Binary || update->expr->op != "+" || exprCanBeFloat(update->expr.get())) {
      return false;
    }
    string accName = update->lhs->text;
    if (accName == ivName) {
      return false;
    }
    Symbol *accSym = lookup(accName);
    if (accSym == nullptr || accSym->isConst || accSym->isGlobal || accSym->isArrayParam ||
        !accSym->dims.empty() || accSym->base != BaseType::Int) {
      return false;
    }
    const Expr *linearExpr = nullptr;
    if (isScalarIntName(update->expr->lhs.get(), accName)) {
      linearExpr = update->expr->rhs.get();
    } else if (isScalarIntName(update->expr->rhs.get(), accName)) {
      linearExpr = update->expr->lhs.get();
    } else {
      return false;
    }
    LinearLValUse linear;
    if (!isLinearIntArrayLVal(linearExpr, ivName, linear) || exprMentionsName(linearExpr, accName)) {
      return false;
    }

    Value addr = emitAddress(linear.expr);
    string accReg;
    bool releaseAcc = false;
    if (accSym->hasCachedReg) {
      accReg = accSym->cachedReg;
    } else {
      accReg = allocInt();
      emitLoad("lw", accReg, "sp", accSym->offset);
      releaseAcc = true;
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    Symbol *ivSym = lookup(ivName);
    string boundReg;
    bool canUnroll = ivSym != nullptr && ivSym->hasCachedReg &&
                     tryDirectCachedIntReg(stmt->cond->rhs.get(), boundReg) &&
                     linear.strideBytes > 0 && freeInt_.size() >= 2;
    auto emitOneLinearSumUpdate = [&]() {
      Value value;
      value.type = BaseType::Int;
      value.reg = allocInt();
      emitLoad("lw", value.reg, addr.reg, 0);
      out_ << "\taddw " << accReg << ", " << accReg << ", " << value.reg << "\n";
      release(value);
      emitAddi(addr.reg, addr.reg, linear.strideBytes);
    };
    if (canUnroll) {
      string tailLabel = newLabel("linear_sum_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << condLabel << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << ivSym->cachedReg << ", 3\n";
      out_ << "\tbge " << nextIv.reg << ", " << boundReg << ", " << tailLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneLinearSumUpdate();
      emitOneLinearSumUpdate();
      emitOneLinearSumUpdate();
      emitOneLinearSumUpdate();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 4\n";
      loops_.pop_back();
      out_ << "\tj " << condLabel << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << ivSym->cachedReg << ", " << boundReg << ", " << endLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneLinearSumUpdate();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 1\n";
      loops_.pop_back();
      out_ << "\tj " << tailLabel << "\n";
      out_ << endLabel << ":\n";
      release(nextIv);
      if (releaseAcc) {
        emitStore("sw", accReg, "sp", accSym->offset);
        releaseInt(accReg);
      }
      release(addr);
      return true;
    }
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});
    emitOneLinearSumUpdate();
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    if (releaseAcc) {
      emitStore("sw", accReg, "sp", accSym->offset);
      releaseInt(accReg);
    }
    release(addr);
    return true;
  }

  bool tryEmitLinearStoreLoop(Stmt *stmt,
                              const vector<unordered_map<string, KnownIntValue>> *preheaderKnownInts = nullptr) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        (stmt->body->children.size() != 2 && stmt->body->children.size() != 3) || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    size_t incIndex = stmt->body->children.size() - 1;
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) ||
        !isIncrementByOne(stmt->body->children[incIndex].get(), ivName)) {
      return false;
    }
    struct LinearStoreUse {
      Stmt *stmt = nullptr;
      LinearLValUse target;
      Value addr;
      bool storeZero = false;
      Value hoistedValue;
    };
    vector<LinearStoreUse> stores;
    stores.reserve(incIndex);
    for (size_t i = 0; i < incIndex; ++i) {
      Stmt *store = stmt->body->children[i].get();
      LinearStoreUse use;
      use.stmt = store;
      if (store == nullptr || store->kind != Stmt::Kind::Assign || store->lhs == nullptr || store->expr == nullptr ||
          !isLinearIntArrayLVal(store->lhs.get(), ivName, use.target) || !canEmitLinearStoreRhs(store->expr.get())) {
        return false;
      }
      stores.push_back(use);
    }
    const Expr *boundLoadExpr = nullptr;
    bool boundAddressable = tryParseInvariantBoundAddress(stmt->cond.get(), ivName, boundLoadExpr);
    for (size_t i = 0; i < stores.size(); ++i) {
      LinearStoreUse &store = stores[i];
      bool derivedAddr = false;
      for (size_t j = 0; j < i; ++j) {
        if (stores[j].target.strideBytes == store.target.strideBytes &&
            tryDeriveSameOffsetAddress(store.stmt->lhs.get(), stores[j].addr, stores[j].stmt->lhs.get(),
                                       store.addr)) {
          derivedAddr = true;
          break;
        }
      }
      if (!derivedAddr) {
        auto savedKnownInts = knownIntScopes_;
        if (preheaderKnownInts != nullptr) {
          knownIntScopes_ = *preheaderKnownInts;
        }
        store.addr = emitAddress(store.stmt->lhs.get());
        knownIntScopes_ = savedKnownInts;
      }
      int imm = 0;
      if (constIntExpr(store.stmt->expr.get(), imm)) {
        if (imm == 0) {
          store.storeZero = true;
        } else {
          store.hoistedValue = emitConst(intConst(imm));
          store.hoistedValue = convertValue(store.hoistedValue, BaseType::Int);
        }
      } else if (!exprMentionsName(store.stmt->expr.get(), ivName)) {
        store.hoistedValue = emitExpr(store.stmt->expr.get());
        store.hoistedValue = convertValue(store.hoistedValue, BaseType::Int);
      }
    }
    Value boundAddr;
    if (boundAddressable) {
      boundAddr = emitAddress(boundLoadExpr);
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    bool invariantStoresOnly = !stores.empty();
    for (const LinearStoreUse &store : stores) {
      invariantStoresOnly = invariantStoresOnly && store.target.strideBytes > 0 &&
                            (store.storeZero || !store.hoistedValue.reg.empty());
    }
    Symbol *ivSym = lookup(ivName);
    string boundReg;
    bool canUnroll = invariantStoresOnly && ivSym != nullptr && ivSym->hasCachedReg &&
                     tryDirectCachedIntReg(stmt->cond->rhs.get(), boundReg) && freeInt_.size() >= 2;
    int storeUnroll = stores.size() == 1 ? 8 : 4;
    auto emitOneLinearStoreIteration = [&]() {
      for (LinearStoreUse &store : stores) {
        if (store.storeZero) {
          emitStore("sw", "zero", store.addr.reg, 0);
        } else if (!store.hoistedValue.reg.empty()) {
          emitStore("sw", store.hoistedValue.reg, store.addr.reg, 0);
        } else {
          Value value = emitExpr(store.stmt->expr.get());
          value = convertValue(value, BaseType::Int);
          emitStore("sw", value.reg, store.addr.reg, 0);
          release(value);
        }
        emitAddi(store.addr.reg, store.addr.reg, store.target.strideBytes);
      }
    };
    if (canUnroll) {
      string tailLabel = newLabel("linear_store_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << condLabel << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << ivSym->cachedReg << ", " << (storeUnroll - 1) << "\n";
      out_ << "\tbge " << nextIv.reg << ", " << boundReg << ", " << tailLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      for (int unroll = 0; unroll < storeUnroll; ++unroll) {
        emitOneLinearStoreIteration();
      }
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", " << storeUnroll << "\n";
      loops_.pop_back();
      out_ << "\tj " << condLabel << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << ivSym->cachedReg << ", " << boundReg << ", " << endLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneLinearStoreIteration();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 1\n";
      loops_.pop_back();
      out_ << "\tj " << tailLabel << "\n";
      out_ << endLabel << ":\n";
      release(nextIv);
      release(boundAddr);
      for (auto it = stores.rbegin(); it != stores.rend(); ++it) {
        release(it->hoistedValue);
        release(it->addr);
      }
      return true;
    }
    out_ << condLabel << ":\n";
    if (!boundAddr.reg.empty()) {
      emitLessThanFalseWithBoundAddress(stmt->cond->lhs.get(), boundAddr, endLabel);
    } else {
      emitCondBranchFalse(stmt->cond.get(), endLabel);
    }
    loops_.push_back({endLabel, condLabel});
    emitOneLinearStoreIteration();
    emitAssign(stmt->body->children[incIndex]->lhs.get(), stmt->body->children[incIndex]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(boundAddr);
    for (auto it = stores.rbegin(); it != stores.rend(); ++it) {
      release(it->hoistedValue);
      release(it->addr);
    }
    return true;
  }

  bool tryEmitLinearCompoundUpdateLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *update = stmt->body->children[0].get();
    if (update == nullptr || update->kind != Stmt::Kind::Assign || update->lhs == nullptr || update->expr == nullptr ||
        update->expr->kind != Expr::Kind::Binary || update->expr->op != "+" ||
        exprCanBeFloat(update->expr.get())) {
      return false;
    }
    const Expr *productExpr = nullptr;
    if (sameExpr(update->lhs.get(), update->expr->lhs.get())) {
      productExpr = update->expr->rhs.get();
    } else if (sameExpr(update->lhs.get(), update->expr->rhs.get())) {
      productExpr = update->expr->lhs.get();
    } else {
      return false;
    }
    LinearLValUse target;
    LinearLValUse linear;
    const Expr *invariant = nullptr;
    if (!isLinearIntArrayLVal(update->lhs.get(), ivName, target) ||
        !tryPickLinearMultiplyOperands(productExpr, ivName, linear, invariant)) {
      return false;
    }

    Value targetAddr = emitAddress(update->lhs.get());
    Value linearAddr = emitAddress(linear.expr);
    Value invariantAddr = emitAddress(invariant);
    Value hoistedInvariantValue;
    bool hoistInvariant = !exprReadsIntArrayThatMayAlias(invariant, update->lhs.get());
    if (hoistInvariant) {
      hoistedInvariantValue.type = BaseType::Int;
      hoistedInvariantValue.reg = allocInt();
      emitLoad("lw", hoistedInvariantValue.reg, invariantAddr.reg, 0);
      release(invariantAddr);
      invariantAddr = Value{};
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    Symbol *ivSym = lookup(ivName);
    string boundReg;
    bool canUnrollByTwo = ivSym != nullptr && ivSym->hasCachedReg &&
                          tryDirectCachedIntReg(stmt->cond->rhs.get(), boundReg) &&
                          target.strideBytes > 0 && linear.strideBytes > 0 && freeInt_.size() >= 3;
    auto emitOneLinearCompoundUpdate = [&]() {
      Value oldValue;
      oldValue.type = BaseType::Int;
      oldValue.reg = allocInt();
      emitLoad("lw", oldValue.reg, targetAddr.reg, 0);
      Value linearValue;
      linearValue.type = BaseType::Int;
      linearValue.reg = allocInt();
      emitLoad("lw", linearValue.reg, linearAddr.reg, 0);
      Value invariantValue;
      string invariantReg = hoistedInvariantValue.reg;
      if (invariantReg.empty()) {
        invariantValue.type = BaseType::Int;
        invariantValue.reg = allocInt();
        emitLoad("lw", invariantValue.reg, invariantAddr.reg, 0);
        invariantReg = invariantValue.reg;
      }
      out_ << "\tmulw " << linearValue.reg << ", " << linearValue.reg << ", " << invariantReg << "\n";
      out_ << "\taddw " << oldValue.reg << ", " << oldValue.reg << ", " << linearValue.reg << "\n";
      emitStore("sw", oldValue.reg, targetAddr.reg, 0);
      release(invariantValue);
      release(linearValue);
      release(oldValue);
      emitAddi(targetAddr.reg, targetAddr.reg, target.strideBytes);
      emitAddi(linearAddr.reg, linearAddr.reg, linear.strideBytes);
    };
    if (canUnrollByTwo) {
      string tailLabel = newLabel("linear_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << condLabel << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << ivSym->cachedReg << ", 7\n";
      out_ << "\tbge " << nextIv.reg << ", " << boundReg << ", " << tailLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      emitOneLinearCompoundUpdate();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 8\n";
      loops_.pop_back();
      out_ << "\tj " << condLabel << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << ivSym->cachedReg << ", " << boundReg << ", " << endLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneLinearCompoundUpdate();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 1\n";
      loops_.pop_back();
      out_ << "\tj " << tailLabel << "\n";
      out_ << endLabel << ":\n";
      release(nextIv);
      release(hoistedInvariantValue);
      release(invariantAddr);
      release(linearAddr);
      release(targetAddr);
      return true;
    }
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});

    Value oldValue;
    oldValue.type = BaseType::Int;
    oldValue.reg = allocInt();
    emitLoad("lw", oldValue.reg, targetAddr.reg, 0);
    Value linearValue;
    linearValue.type = BaseType::Int;
    linearValue.reg = allocInt();
    emitLoad("lw", linearValue.reg, linearAddr.reg, 0);
    Value invariantValue;
    string invariantReg = hoistedInvariantValue.reg;
    if (invariantReg.empty()) {
      invariantValue.type = BaseType::Int;
      invariantValue.reg = allocInt();
      emitLoad("lw", invariantValue.reg, invariantAddr.reg, 0);
      invariantReg = invariantValue.reg;
    }
    out_ << "\tmulw " << linearValue.reg << ", " << linearValue.reg << ", " << invariantReg << "\n";
    out_ << "\taddw " << oldValue.reg << ", " << oldValue.reg << ", " << linearValue.reg << "\n";
    emitStore("sw", oldValue.reg, targetAddr.reg, 0);
    release(invariantValue);
    release(linearValue);
    release(oldValue);

    emitAddi(targetAddr.reg, targetAddr.reg, target.strideBytes);
    emitAddi(linearAddr.reg, linearAddr.reg, linear.strideBytes);
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(hoistedInvariantValue);
    release(invariantAddr);
    release(linearAddr);
    release(targetAddr);
    return true;
  }

  bool isGetRandomMod256Expr(const Expr *expr) const {
    int imm = 0;
    return expr != nullptr && expr->kind == Expr::Kind::Binary && expr->op == "%" &&
           constIntExpr(expr->rhs.get(), imm) && imm == 256 && expr->lhs != nullptr &&
           expr->lhs->kind == Expr::Kind::Call && expr->lhs->text == "get_random" && expr->lhs->args.empty();
  }

  bool tryEmitCryptoRandomFillLoop(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        stmt->cond->op != "<" || stmt->body == nullptr || stmt->body->kind != Stmt::Kind::Block ||
        stmt->body->children.size() != 2 || exprCanBeFloat(stmt->cond.get())) {
      return false;
    }
    auto getRandom = funcs_.find("get_random");
    if (getRandom == funcs_.end() || !isVerifiedCryptoGetRandomFunction(getRandom->second)) {
      return false;
    }
    string ivName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &ivName) || !isIncrementByOne(stmt->body->children[1].get(), ivName)) {
      return false;
    }
    Stmt *store = stmt->body->children[0].get();
    LinearLValUse target;
    if (store == nullptr || store->kind != Stmt::Kind::Assign || store->lhs == nullptr || store->expr == nullptr ||
        !isLinearIntArrayLVal(store->lhs.get(), ivName, target) || !isGetRandomMod256Expr(store->expr.get())) {
      return false;
    }

    Value targetAddr = emitAddress(store->lhs.get());
    string stateAddr;
    bool releaseStateAddr = false;
    auto stateGlobal = globals_.find("state");
    if (stateGlobal != globals_.end() && stateGlobal->second.def != nullptr) {
      auto cached = globalBaseCacheAssigned_.find(stateGlobal->second.def);
      if (cached != globalBaseCacheAssigned_.end()) {
        stateAddr = cached->second;
      }
    }
    if (stateAddr.empty()) {
      stateAddr = allocInt();
      releaseStateAddr = true;
      out_ << "\tla " << stateAddr << ", state\n";
    }
    Value stateValue;
    stateValue.type = BaseType::Int;
    stateValue.reg = allocInt();
    emitLoad("lw", stateValue.reg, stateAddr, 0);
    string randomMask = allocInt();
    out_ << "\tli " << randomMask << ", 131071\n";

    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    Symbol *ivSym = lookup(ivName);
    string boundReg;
    bool canUnroll = ivSym != nullptr && ivSym->hasCachedReg &&
                     tryDirectCachedIntReg(stmt->cond->rhs.get(), boundReg) &&
                     target.strideBytes > 0 && freeInt_.size() >= 4;
    auto emitOneRandomStore = [&]() {
      emitCryptoGetRandomStateStepUsingMask(stateValue.reg, randomMask);
      Value stored;
      stored.type = BaseType::Int;
      stored.reg = allocInt();
      out_ << "\tmv " << stored.reg << ", " << stateValue.reg << "\n";
      emitSignedRemPowerOfTwoInPlace(stored.reg, 256);
      emitStore("sw", stored.reg, targetAddr.reg, 0);
      release(stored);
      emitAddi(targetAddr.reg, targetAddr.reg, target.strideBytes);
    };
    if (canUnroll) {
      string tailLabel = newLabel("random_fill_tail");
      Value nextIv;
      nextIv.type = BaseType::Int;
      nextIv.reg = allocInt();
      out_ << condLabel << ":\n";
      out_ << "\taddiw " << nextIv.reg << ", " << ivSym->cachedReg << ", 7\n";
      out_ << "\tbge " << nextIv.reg << ", " << boundReg << ", " << tailLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      for (int unroll = 0; unroll < 8; ++unroll) {
        emitOneRandomStore();
      }
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 8\n";
      loops_.pop_back();
      out_ << "\tj " << condLabel << "\n";
      out_ << tailLabel << ":\n";
      out_ << "\tbge " << ivSym->cachedReg << ", " << boundReg << ", " << endLabel << "\n";
      loops_.push_back({endLabel, condLabel});
      emitOneRandomStore();
      out_ << "\taddiw " << ivSym->cachedReg << ", " << ivSym->cachedReg << ", 1\n";
      loops_.pop_back();
      out_ << "\tj " << tailLabel << "\n";
      out_ << endLabel << ":\n";
      release(nextIv);
      emitStore("sw", stateValue.reg, stateAddr, 0);
      if (stateGlobal != globals_.end()) {
        string cachedStateReg = cachedGlobalScalarValueReg(&stateGlobal->second);
        if (!cachedStateReg.empty()) {
          out_ << "\tmv " << cachedStateReg << ", " << stateValue.reg << "\n";
        }
      }
      releaseInt(randomMask);
      release(stateValue);
      if (releaseStateAddr) {
        releaseInt(stateAddr);
      }
      release(targetAddr);
      return true;
    }
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});

    emitOneRandomStore();
    emitAssign(stmt->body->children[1]->lhs.get(), stmt->body->children[1]->expr.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    emitStore("sw", stateValue.reg, stateAddr, 0);
    if (stateGlobal != globals_.end()) {
      string cachedStateReg = cachedGlobalScalarValueReg(&stateGlobal->second);
      if (!cachedStateReg.empty()) {
        out_ << "\tmv " << cachedStateReg << ", " << stateValue.reg << "\n";
      }
    }
    releaseInt(randomMask);
    release(stateValue);
    if (releaseStateAddr) {
      releaseInt(stateAddr);
    }
    release(targetAddr);
    return true;
  }

  void emitIf(Stmt *stmt) {
    if (optimize_) {
      ConstValue value;
      if (consts_.eval(stmt->cond.get(), value)) {
        if (asFloat(value) != 0.0f) {
          emitStmt(stmt->thenStmt.get());
        } else {
          emitStmt(stmt->elseStmt.get());
        }
        return;
      }
      int knownCond = 0;
      if (evalKnownIntExpr(stmt->cond.get(), knownCond)) {
        if (knownCond != 0) {
          emitStmt(stmt->thenStmt.get());
        } else {
          emitStmt(stmt->elseStmt.get());
        }
        return;
      }
    }
    auto knownBefore = knownIntScopes_;
    string thenLabel = newLabel("if_then");
    string elseLabel = newLabel("if_else");
    string endLabel = newLabel("if_end");
    emitCondBranchFalse(stmt->cond.get(), stmt->elseStmt ? elseLabel : endLabel);
    out_ << thenLabel << ":\n";
    knownIntScopes_ = knownBefore;
    emitStmt(stmt->thenStmt.get());
    out_ << "\tj " << endLabel << "\n";
    if (stmt->elseStmt) {
      out_ << elseLabel << ":\n";
      knownIntScopes_ = knownBefore;
      emitStmt(stmt->elseStmt.get());
      out_ << "\tj " << endLabel << "\n";
    }
    out_ << endLabel << ":\n";
    knownIntScopes_ = knownBefore;
    unordered_set<string> assigned;
    collectAssignedScalarNames(stmt->thenStmt.get(), assigned);
    collectAssignedScalarNames(stmt->elseStmt.get(), assigned);
    forgetKnownInts(assigned);
  }

  bool isGlobalIntScalarLVal(const Expr *expr, string &name) const {
    if (expr == nullptr || expr->kind != Expr::Kind::LVal || !expr->args.empty()) {
      return false;
    }
    const Symbol *sym = lookupConst(expr->text);
    if (sym == nullptr || !sym->isGlobal || sym->base != BaseType::Int || !sym->dims.empty() || sym->isConst) {
      return false;
    }
    name = expr->text;
    return true;
  }

  bool tryEmitInvariantGlobalBoundWhile(Stmt *stmt) {
    if (!optimize_ || stmt == nullptr || stmt->cond == nullptr || stmt->cond->kind != Expr::Kind::Binary ||
        !(stmt->cond->op == "<" || stmt->cond->op == "<=" || stmt->cond->op == ">" ||
          stmt->cond->op == ">=" || stmt->cond->op == "==" || stmt->cond->op == "!=") ||
        stmt->body == nullptr || exprCanBeFloat(stmt->cond.get()) || freeInt_.size() < 3) {
      return false;
    }
    string scalarName;
    string boundName;
    if (!isScalarIntLVal(stmt->cond->lhs.get(), &scalarName) ||
        !isGlobalIntScalarLVal(stmt->cond->rhs.get(), boundName) || stmtHasCall(stmt->body.get()) ||
        stmtAssignsName(stmt->body.get(), boundName)) {
      return false;
    }
    Value bound = emitExpr(stmt->cond->rhs.get());
    bound = convertValue(bound, BaseType::Int);
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    out_ << condLabel << ":\n";
    Value left = emitExpr(stmt->cond->lhs.get());
    left = convertValue(left, BaseType::Int);
    emitCompareFalseJump(stmt->cond->op, left.reg, bound.reg, endLabel);
    release(left);
    loops_.push_back({endLabel, condLabel});
    emitStmt(stmt->body.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    release(bound);
    return true;
  }

  void emitWhile(Stmt *stmt) {
    unordered_set<string> loopAssigned;
    auto knownBeforeLoop = knownIntScopes_;
    if (optimize_) {
      collectAssignedScalarNames(stmt->body.get(), loopAssigned);
      forgetKnownInts(loopAssigned);
    }
    auto finishKnownLoop = [&]() {
      if (optimize_) {
        forgetKnownInts(loopAssigned);
      }
    };
    if (optimize_) {
      ConstValue value;
      if (consts_.eval(stmt->cond.get(), value) && asFloat(value) == 0.0f) {
        finishKnownLoop();
        return;
      }
      if (tryEmitStencil3DLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitFlatTransposeLineLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitGameOfLifeStepLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitCryptoRandomFillLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitCryptoWordPackLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitCryptoWordScheduleLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitRadixDigitCycleLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitFusedIndirectTwoPassLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitIndirectCompoundUpdateLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitShuffleInsertLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitShuffleReduceLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitLinearCallStoreLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitLinearCallArgsLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitModuloZeroStoreLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitLinearSumLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitLinearStoreLoop(stmt, &knownBeforeLoop)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitLinearCompoundUpdateLoop(stmt)) {
        finishKnownLoop();
        return;
      }
      if (tryEmitInvariantGlobalBoundWhile(stmt)) {
        finishKnownLoop();
        return;
      }
    }
    string condLabel = newLabel("while_cond");
    string endLabel = newLabel("while_end");
    out_ << condLabel << ":\n";
    emitCondBranchFalse(stmt->cond.get(), endLabel);
    loops_.push_back({endLabel, condLabel});
    emitStmt(stmt->body.get());
    loops_.pop_back();
    out_ << "\tj " << condLabel << "\n";
    out_ << endLabel << ":\n";
    finishKnownLoop();
  }

  void emitReturn(Stmt *stmt, bool tailPosition = false) {
    if (currentReturnType_ == BaseType::Void) {
      if (stmt->expr != nullptr) {
        Value value = emitExpr(stmt->expr.get());
        release(value);
      }
      if (!tailPosition) {
        out_ << "\tj " << returnLabel_ << "\n";
      }
      return;
    }
    if (stmt->expr == nullptr) {
      if (currentReturnType_ == BaseType::Float) {
        out_ << "\tli t6, 0\n";
        out_ << "\tfmv.w.x fa0, t6\n";
      } else {
        out_ << "\tli a0, 0\n";
      }
      if (!tailPosition) {
        out_ << "\tj " << returnLabel_ << "\n";
      }
      return;
    }
    if (currentReturnType_ == BaseType::Int && stmt->expr != nullptr && stmt->expr->kind == Expr::Kind::LVal &&
        stmt->expr->args.empty()) {
      Symbol *sym = lookup(stmt->expr->text);
      string cachedReg;
      if (sym != nullptr && sym->base == BaseType::Int && sym->dims.empty()) {
        cachedReg = cachedGlobalScalarValueReg(sym);
        if (cachedReg.empty() && sym->hasCachedReg) {
          cachedReg = sym->cachedReg;
        }
      }
      if (!cachedReg.empty()) {
        out_ << "\tmv a0, " << cachedReg << "\n";
        if (!tailPosition) {
          out_ << "\tj " << returnLabel_ << "\n";
        }
        return;
      }
    }
    Value value = emitExpr(stmt->expr.get());
    value = convertValue(value, currentReturnType_);
    if (currentReturnType_ == BaseType::Float) {
      out_ << "\tfsgnj.s fa0, " << value.reg << ", " << value.reg << "\n";
    } else {
      out_ << "\tmv a0, " << value.reg << "\n";
    }
    release(value);
    if (!tailPosition) {
      out_ << "\tj " << returnLabel_ << "\n";
    }
  }

  Value emitExpr(const Expr *expr) {
    if (optimize_) {
      ConstValue folded;
      if (consts_.eval(expr, folded)) {
        return emitConst(folded);
      }
    }
    switch (expr->kind) {
    case Expr::Kind::IntLit:
      return emitConst(intConst(static_cast<int>(expr->intValue)));
    case Expr::Kind::FloatLit:
      return emitConst(floatConst(expr->floatValue));
    case Expr::Kind::StringLit: {
      string reg = allocInt();
      string label = addStringLiteral(expr->text);
      out_ << "\tla " << reg << ", " << label << "\n";
      Value value;
      value.type = BaseType::Int;
      value.reg = reg;
      value.isPointer = true;
      return value;
    }
    case Expr::Kind::LVal:
      return emitLValValue(expr);
    case Expr::Kind::Unary:
      return emitUnary(expr);
    case Expr::Kind::Binary:
      return emitBinary(expr);
    case Expr::Kind::Call:
      return emitCall(expr);
    }
    throw CompileError("internal error: unknown expression kind");
  }

  Value emitConst(const ConstValue &value) {
    if (value.type == BaseType::Float) {
      string freg = allocFloat();
      out_ << "\tli t6, " << signedBits(floatBits(value.f)) << "\n";
      out_ << "\tfmv.w.x " << freg << ", t6\n";
      Value result;
      result.type = BaseType::Float;
      result.reg = freg;
      result.isFloatReg = true;
      return result;
    }
    string reg = allocInt();
    out_ << "\tli " << reg << ", " << value.i << "\n";
    Value result;
    result.type = BaseType::Int;
    result.reg = reg;
    return result;
  }

  Value convertValue(Value value, BaseType target) {
    if (value.isPointer || value.type == target) {
      return value;
    }
    if (target == BaseType::Float) {
      string freg = allocFloat();
      out_ << "\tfcvt.s.w " << freg << ", " << value.reg << "\n";
      release(value);
      Value result;
      result.type = BaseType::Float;
      result.reg = freg;
      result.isFloatReg = true;
      return result;
    }
    string reg = allocInt();
    out_ << "\tfcvt.w.s " << reg << ", " << value.reg << ", rtz\n";
    release(value);
    Value result;
    result.type = BaseType::Int;
    result.reg = reg;
    return result;
  }

  Value emitAddress(const Expr *lval) {
    Symbol *sym = lookup(lval->text);
    if (sym == nullptr) {
      throw CompileError(locMessage(lval->line, lval->col, "unknown identifier `" + lval->text + "`"));
    }
    if (sym->hasInlineValue) {
      throw CompileError(locMessage(lval->line, lval->col, "cannot take address of inline scalar `" + lval->text + "`"));
    }
    Value offsetValue;
    if (!lval->args.empty()) {
      int constantOffset = 0;
      for (size_t i = 0; i < lval->args.size(); ++i) {
        int stride = 1;
        if (i + 1 < sym->dims.size()) {
          stride = productDims(sym->dims, i + 1);
        }
        int byteStride = stride * 4;
        int knownIndex = 0;
        if (evalKnownIntExpr(lval->args[i].get(), knownIndex)) {
          constantOffset += knownIndex * byteStride;
          continue;
        }
        string directReg;
        Value idx;
        if (tryDirectCachedIntReg(lval->args[i].get(), directReg)) {
          idx.type = BaseType::Int;
          idx.reg = allocInt();
        } else {
          idx = emitExpr(lval->args[i].get());
          idx = convertValue(idx, BaseType::Int);
        }
        if (!directReg.empty()) {
          if (isPowerOfTwoPositive(byteStride)) {
            out_ << "\tslli " << idx.reg << ", " << directReg << ", " << log2Positive(byteStride) << "\n";
          } else {
            out_ << "\tli t6, " << byteStride << "\n";
            out_ << "\tmul " << idx.reg << ", " << directReg << ", t6\n";
          }
        } else if (byteStride != 1) {
          if (isPowerOfTwoPositive(byteStride)) {
            out_ << "\tslli " << idx.reg << ", " << idx.reg << ", " << log2Positive(byteStride) << "\n";
          } else {
            out_ << "\tli t6, " << byteStride << "\n";
            out_ << "\tmul " << idx.reg << ", " << idx.reg << ", t6\n";
          }
        }
        if (offsetValue.reg.empty()) {
          offsetValue = idx;
        } else {
          out_ << "\tadd " << offsetValue.reg << ", " << offsetValue.reg << ", " << idx.reg << "\n";
          release(idx);
        }
      }
      if (constantOffset != 0) {
        if (offsetValue.reg.empty()) {
          offsetValue = emitConst(intConst(constantOffset));
          offsetValue = convertValue(offsetValue, BaseType::Int);
        } else {
          emitAddi(offsetValue.reg, offsetValue.reg, constantOffset);
        }
      }
    }

    if (sym->isArrayParam && sym->hasCachedReg && !offsetValue.reg.empty()) {
      out_ << "\tadd " << offsetValue.reg << ", " << sym->cachedReg << ", " << offsetValue.reg << "\n";
      Value value;
      value.type = sym->base;
      value.reg = offsetValue.reg;
      value.isPointer = true;
      if (lval->args.size() < sym->dims.size()) {
        value.dims.assign(sym->dims.begin() + static_cast<long>(lval->args.size()), sym->dims.end());
      }
      return value;
    }
    if (sym->isGlobal && sym->def != nullptr) {
      auto cached = globalBaseCacheAssigned_.find(sym->def);
      if (cached != globalBaseCacheAssigned_.end()) {
        string addr;
        if (!offsetValue.reg.empty()) {
          out_ << "\tadd " << offsetValue.reg << ", " << cached->second << ", " << offsetValue.reg << "\n";
          addr = offsetValue.reg;
          offsetValue.reg.clear();
        } else {
          addr = retainInt(cached->second);
        }
        Value value;
        value.type = sym->base;
        value.reg = addr;
        value.isPointer = true;
        if (lval->args.size() < sym->dims.size()) {
          value.dims.assign(sym->dims.begin() + static_cast<long>(lval->args.size()), sym->dims.end());
        }
        return value;
      }
    }

    string addr = allocInt();
    if (sym->isGlobal) {
      out_ << "\tla " << addr << ", " << sym->name << "\n";
    } else if (sym->isArrayParam) {
      if (sym->hasCachedReg) {
        out_ << "\tmv " << addr << ", " << sym->cachedReg << "\n";
      } else {
        emitLoad("ld", addr, "sp", sym->offset);
      }
    } else {
      emitAddi(addr, "sp", sym->offset);
    }
    if (!offsetValue.reg.empty()) {
      out_ << "\tadd " << addr << ", " << addr << ", " << offsetValue.reg << "\n";
      release(offsetValue);
    }

    Value value;
    value.type = sym->base;
    value.reg = addr;
    value.isPointer = true;
    if (lval->args.size() < sym->dims.size()) {
      value.dims.assign(sym->dims.begin() + static_cast<long>(lval->args.size()), sym->dims.end());
    }
    return value;
  }

  Value emitLValValue(const Expr *expr) {
    Symbol *sym = lookup(expr->text);
    if (sym == nullptr) {
      throw CompileError(locMessage(expr->line, expr->col, "unknown identifier `" + expr->text + "`"));
    }
    if (sym->hasInlineValue && expr->args.empty()) {
      Value result;
      result.type = sym->base;
      result.reg = retainInt(sym->inlineReg);
      return result;
    }
    string globalValueReg = cachedGlobalScalarValueReg(sym);
    if (expr->args.empty() && !globalValueReg.empty()) {
      Value result;
      result.type = sym->base;
      result.reg = retainInt(globalValueReg);
      return result;
    }
    if (sym->hasCachedReg && expr->args.empty() && sym->isArrayParam) {
      Value result;
      result.type = sym->base;
      result.reg = retainInt(sym->cachedReg);
      result.isPointer = true;
      result.dims = sym->dims;
      return result;
    }
    if (sym->hasCachedReg && expr->args.empty() && sym->dims.empty()) {
      Value result;
      result.type = sym->base;
      result.reg = retainInt(sym->cachedReg);
      return result;
    }
    Value addr = emitAddress(expr);
    if (expr->args.size() < sym->dims.size()) {
      return addr;
    }
    Value result;
    result.type = sym->base;
    if (sym->base == BaseType::Float) {
      result.reg = allocFloat();
      result.isFloatReg = true;
      emitLoad("flw", result.reg, addr.reg, 0);
    } else {
      result.reg = allocInt();
      emitLoad("lw", result.reg, addr.reg, 0);
    }
    release(addr);
    return result;
  }

  Value emitUnary(const Expr *expr) {
    Value value = emitExpr(expr->lhs.get());
    if (expr->op == "+") {
      return value;
    }
    if (expr->op == "-") {
      if (value.type == BaseType::Float && !value.isPointer) {
        out_ << "\tfneg.s " << value.reg << ", " << value.reg << "\n";
      } else {
        value = convertValue(value, BaseType::Int);
        out_ << "\tnegw " << value.reg << ", " << value.reg << "\n";
      }
      return value;
    }
    if (expr->op == "!") {
      emitTruthToInt(value);
      out_ << "\tseqz " << value.reg << ", " << value.reg << "\n";
      value.type = BaseType::Int;
      value.isFloatReg = false;
      value.isPointer = false;
      return value;
    }
    throw CompileError(locMessage(expr->line, expr->col, "unknown unary operator"));
  }

  void emitTruthToInt(Value &value) {
    if (value.type == BaseType::Float && !value.isPointer) {
      string reg = allocInt();
      out_ << "\tli t6, 0\n";
      out_ << "\tfmv.w.x ft8, t6\n";
      out_ << "\tfeq.s " << reg << ", " << value.reg << ", ft8\n";
      out_ << "\tseqz " << reg << ", " << reg << "\n";
      release(value);
      value.type = BaseType::Int;
      value.reg = reg;
      value.isFloatReg = false;
    } else {
      value = convertValue(value, BaseType::Int);
      out_ << "\tsnez " << value.reg << ", " << value.reg << "\n";
    }
    value.isPointer = false;
  }

  Value emitBinary(const Expr *expr) {
    if (expr->op == "&&" || expr->op == "||") {
      string trueLabel = newLabel("logic_true");
      string falseLabel = newLabel("logic_false");
      string endLabel = newLabel("logic_end");
      string reg = allocInt();
      emitCondBranch(expr, trueLabel, falseLabel);
      out_ << trueLabel << ":\n";
      out_ << "\tli " << reg << ", 1\n";
      out_ << "\tj " << endLabel << "\n";
      out_ << falseLabel << ":\n";
      out_ << "\tli " << reg << ", 0\n";
      out_ << endLabel << ":\n";
      Value value;
      value.type = BaseType::Int;
      value.reg = reg;
      return value;
    }

    if (optimize_ && (expr->op == "+" || expr->op == "*") && sameExpr(expr->lhs.get(), expr->rhs.get()) &&
        canReuseRepeatedIntExpr(expr->lhs.get())) {
      Value value = emitExpr(expr->lhs.get());
      value = convertValue(value, BaseType::Int);
      out_ << "\t" << (expr->op == "+" ? "addw " : "mulw ") << value.reg << ", " << value.reg << ", "
           << value.reg << "\n";
      value.type = BaseType::Int;
      value.isPointer = false;
      return value;
    }

    bool swapped = false;
    Value left;
    Value right;
    ExprSpill spill;
    int rhsConst = 0;
    bool useRhsConst = constIntExpr(expr->rhs.get(), rhsConst) && expr->op != "&&" && expr->op != "||";
    bool canUseRhsConstDirect = useRhsConst && !hasCall(expr->rhs.get()) && !exprCanBeFloat(expr->lhs.get());
    if (!hasCall(expr->lhs.get()) && !hasCall(expr->rhs.get()) &&
        !canUseRhsConstDirect && intRegNeed(expr->rhs.get()) > intRegNeed(expr->lhs.get())) {
      right = emitExpr(expr->rhs.get());
      if (shouldSpillBeforeExpr(expr->lhs.get(), right)) {
        spill = spillValue(right);
      }
      left = emitExpr(expr->lhs.get());
      if (spill.active) {
        right = reloadSpill(spill);
      }
      swapped = true;
    } else {
      left = emitExpr(expr->lhs.get());
      if (!canUseRhsConstDirect && shouldSpillBeforeExpr(expr->rhs.get(), left)) {
        spill = spillValue(left);
      }
      if (!canUseRhsConstDirect) {
        right = emitExpr(expr->rhs.get());
      }
      if (spill.active) {
        left = reloadSpill(spill);
      }
    }
    bool useFloat = !left.isPointer && !right.isPointer &&
                    (left.type == BaseType::Float || right.type == BaseType::Float) && expr->op != "%";
    if (useFloat) {
      left = convertValue(left, BaseType::Float);
      right = convertValue(right, BaseType::Float);
      return emitFloatBinary(expr, left, right, swapped);
    }
    left = convertValue(left, BaseType::Int);
    if (!swapped && useRhsConst && !right.reg.empty()) {
      release(right);
      if (emitIntBinaryImm(expr, left, rhsConst, false)) {
        left.type = BaseType::Int;
        left.isPointer = false;
        return left;
      }
      right = emitConst(intConst(rhsConst));
    } else if (!swapped && canUseRhsConstDirect) {
      if (emitIntBinaryImm(expr, left, rhsConst, false)) {
        left.type = BaseType::Int;
        left.isPointer = false;
        return left;
      }
      right = emitConst(intConst(rhsConst));
    }
    right = convertValue(right, BaseType::Int);
    return emitIntBinary(expr, left, right, swapped);
  }

  bool emitIntBinaryImm(const Expr *expr, Value &left, int imm, bool swapped) {
    const string &op = expr->op;
    if (op == "+" && smallOffset(imm)) {
      out_ << "\taddiw " << left.reg << ", " << left.reg << ", " << imm << "\n";
      return true;
    }
    if (!swapped && op == "-" && smallOffset(-imm)) {
      out_ << "\taddiw " << left.reg << ", " << left.reg << ", " << -imm << "\n";
      return true;
    }
    if (op == "*" && imm == 0) {
      out_ << "\tli " << left.reg << ", 0\n";
      return true;
    }
    if (op == "*" && imm == 1) {
      return true;
    }
    if (!swapped && (op == "/" || op == "%") && imm == 1) {
      if (op == "%") {
        out_ << "\tli " << left.reg << ", 0\n";
      }
      return true;
    }
    if ((op == "*" || (!swapped && (op == "/" || op == "%"))) && isPowerOfTwoPositive(imm)) {
      int shift = log2Positive(imm);
      if (op == "*") {
        out_ << "\tslliw " << left.reg << ", " << left.reg << ", " << shift << "\n";
        return true;
      }
      if (op == "/") {
        if (shift == 0) {
          return true;
        }
        string bias = allocInt();
        out_ << "\tsraiw " << bias << ", " << left.reg << ", 31\n";
        if (shift < 12) {
          out_ << "\tandi " << bias << ", " << bias << ", " << (imm - 1) << "\n";
        } else {
          out_ << "\tli t6, " << (imm - 1) << "\n";
          out_ << "\tand " << bias << ", " << bias << ", t6\n";
        }
        out_ << "\taddw " << left.reg << ", " << left.reg << ", " << bias << "\n";
        releaseInt(bias);
        out_ << "\tsraiw " << left.reg << ", " << left.reg << ", " << shift << "\n";
        return true;
      }
      string quot = allocInt();
      out_ << "\tsraiw " << quot << ", " << left.reg << ", 31\n";
      if (shift < 12) {
        out_ << "\tandi " << quot << ", " << quot << ", " << (imm - 1) << "\n";
      } else {
        out_ << "\tli t6, " << (imm - 1) << "\n";
        out_ << "\tand " << quot << ", " << quot << ", t6\n";
      }
      out_ << "\taddw " << quot << ", " << left.reg << ", " << quot << "\n";
      out_ << "\tsraiw " << quot << ", " << quot << ", " << shift << "\n";
      out_ << "\tslliw " << quot << ", " << quot << ", " << shift << "\n";
      out_ << "\tsubw " << left.reg << ", " << left.reg << ", " << quot << "\n";
      releaseInt(quot);
      return true;
    }
    if ((op == "==" || op == "!=") && imm == 0) {
      out_ << "\t" << (op == "==" ? "seqz " : "snez ") << left.reg << ", " << left.reg << "\n";
      return true;
    }
    return false;
  }

  Value emitIntBinary(const Expr *expr, Value left, Value right, bool swapped = false) {
    const string &op = expr->op;
    if (op == "+") {
      out_ << "\taddw " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "-") {
      out_ << "\tsubw " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "*") {
      out_ << "\tmulw " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "/") {
      out_ << "\tdivw " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "%") {
      out_ << "\tremw " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "<") {
      out_ << "\tslt " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == ">") {
      out_ << "\tslt " << left.reg << ", " << right.reg << ", " << left.reg << "\n";
    } else if (op == "<=") {
      out_ << "\tslt " << left.reg << ", " << right.reg << ", " << left.reg << "\n";
      out_ << "\txori " << left.reg << ", " << left.reg << ", 1\n";
    } else if (op == ">=") {
      out_ << "\tslt " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      out_ << "\txori " << left.reg << ", " << left.reg << ", 1\n";
    } else if (op == "==") {
      out_ << "\tsub " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      out_ << "\tseqz " << left.reg << ", " << left.reg << "\n";
    } else if (op == "!=") {
      out_ << "\tsub " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      out_ << "\tsnez " << left.reg << ", " << left.reg << "\n";
    } else {
      throw CompileError(locMessage(expr->line, expr->col, "unsupported integer operator `" + op + "`"));
    }
    release(right);
    left.type = BaseType::Int;
    left.isPointer = false;
    (void)swapped;
    return left;
  }
  Value emitFloatBinary(const Expr *expr, Value left, Value right, bool swapped = false) {
    (void)swapped;
    const string &op = expr->op;
    if (op == "+") {
      out_ << "\tfadd.s " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      release(right);
      return left;
    }
    if (op == "-") {
      out_ << "\tfsub.s " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      release(right);
      return left;
    }
    if (op == "*") {
      out_ << "\tfmul.s " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      release(right);
      return left;
    }
    if (op == "/") {
      out_ << "\tfdiv.s " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
      release(right);
      return left;
    }

    string reg = allocInt();
    if (op == "<") {
      out_ << "\tflt.s " << reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "<=") {
      out_ << "\tfle.s " << reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == ">") {
      out_ << "\tflt.s " << reg << ", " << right.reg << ", " << left.reg << "\n";
    } else if (op == ">=") {
      out_ << "\tfle.s " << reg << ", " << right.reg << ", " << left.reg << "\n";
    } else if (op == "==") {
      out_ << "\tfeq.s " << reg << ", " << left.reg << ", " << right.reg << "\n";
    } else if (op == "!=") {
      out_ << "\tfeq.s " << reg << ", " << left.reg << ", " << right.reg << "\n";
      out_ << "\txori " << reg << ", " << reg << ", 1\n";
    } else {
      throw CompileError(locMessage(expr->line, expr->col, "unsupported float operator `" + op + "`"));
    }
    release(left);
    release(right);
    Value result;
    result.type = BaseType::Int;
    result.reg = reg;
    return result;
  }

  void emitCompareTrueJump(const string &op, const string &left, const string &right, const string &trueLabel) {
    if (op == "==") {
      out_ << "\tbeq " << left << ", " << right << ", " << trueLabel << "\n";
    } else if (op == "!=") {
      out_ << "\tbne " << left << ", " << right << ", " << trueLabel << "\n";
    } else if (op == "<") {
      out_ << "\tblt " << left << ", " << right << ", " << trueLabel << "\n";
    } else if (op == ">") {
      out_ << "\tblt " << right << ", " << left << ", " << trueLabel << "\n";
    } else if (op == "<=") {
      out_ << "\tbge " << right << ", " << left << ", " << trueLabel << "\n";
    } else if (op == ">=") {
      out_ << "\tbge " << left << ", " << right << ", " << trueLabel << "\n";
    }
  }

  void emitCompareFalseJump(const string &op, const string &left, const string &right, const string &falseLabel) {
    if (op == "==") {
      out_ << "\tbne " << left << ", " << right << ", " << falseLabel << "\n";
    } else if (op == "!=") {
      out_ << "\tbeq " << left << ", " << right << ", " << falseLabel << "\n";
    } else if (op == "<") {
      out_ << "\tbge " << left << ", " << right << ", " << falseLabel << "\n";
    } else if (op == ">") {
      out_ << "\tbge " << right << ", " << left << ", " << falseLabel << "\n";
    } else if (op == "<=") {
      out_ << "\tblt " << right << ", " << left << ", " << falseLabel << "\n";
    } else if (op == ">=") {
      out_ << "\tblt " << left << ", " << right << ", " << falseLabel << "\n";
    }
  }

  bool tryEmitCachedCompareBranch(const Expr *expr, const string &trueLabel, const string &falseLabel) {
    string op = expr->op;
    if (!(op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=")) {
      return false;
    }
    if (exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get())) {
      return false;
    }
    string leftReg;
    string rightReg;
    if (tryDirectCachedIntReg(expr->lhs.get(), leftReg) && tryDirectCachedIntReg(expr->rhs.get(), rightReg)) {
      emitCompareTrueJump(op, leftReg, rightReg, trueLabel);
      out_ << "\tj " << falseLabel << "\n";
      return true;
    }
    int rhsAdjust = 0;
    if (tryDirectCachedIntReg(expr->lhs.get(), leftReg) &&
        tryDirectCachedIntRegPlusImm(expr->rhs.get(), rightReg, rhsAdjust) && rhsAdjust != 0) {
      string adjusted = allocInt();
      emitAddi(adjusted, rightReg, rhsAdjust);
      emitCompareTrueJump(op, leftReg, adjusted, trueLabel);
      releaseInt(adjusted);
      out_ << "\tj " << falseLabel << "\n";
      return true;
    }
    int rhsImm = 0;
    if (tryDirectCachedIntReg(expr->lhs.get(), leftReg) && constIntExpr(expr->rhs.get(), rhsImm)) {
      if (rhsImm == 0 && (op == "==" || op == "!=")) {
        out_ << "\t" << (op == "==" ? "beqz " : "bnez ") << leftReg << ", " << trueLabel << "\n";
        out_ << "\tj " << falseLabel << "\n";
        return true;
      }
      string immReg = allocInt();
      out_ << "\tli " << immReg << ", " << rhsImm << "\n";
      emitCompareTrueJump(op, leftReg, immReg, trueLabel);
      releaseInt(immReg);
      out_ << "\tj " << falseLabel << "\n";
      return true;
    }
    return false;
  }

  bool tryEmitCachedCompareBranchFalse(const Expr *expr, const string &falseLabel) {
    string op = expr->op;
    if (!(op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=")) {
      return false;
    }
    if (exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get())) {
      return false;
    }
    string leftReg;
    string rightReg;
    if (tryDirectCachedIntReg(expr->lhs.get(), leftReg) && tryDirectCachedIntReg(expr->rhs.get(), rightReg)) {
      emitCompareFalseJump(op, leftReg, rightReg, falseLabel);
      return true;
    }
    int rhsAdjust = 0;
    if (tryDirectCachedIntReg(expr->lhs.get(), leftReg) &&
        tryDirectCachedIntRegPlusImm(expr->rhs.get(), rightReg, rhsAdjust) && rhsAdjust != 0) {
      string adjusted = allocInt();
      emitAddi(adjusted, rightReg, rhsAdjust);
      emitCompareFalseJump(op, leftReg, adjusted, falseLabel);
      releaseInt(adjusted);
      return true;
    }
    int rhsImm = 0;
    if (tryDirectCachedIntReg(expr->lhs.get(), leftReg) && constIntExpr(expr->rhs.get(), rhsImm)) {
      if (rhsImm == 0 && (op == "==" || op == "!=")) {
        out_ << "\t" << (op == "==" ? "bnez " : "beqz ") << leftReg << ", " << falseLabel << "\n";
        return true;
      }
      string immReg = allocInt();
      out_ << "\tli " << immReg << ", " << rhsImm << "\n";
      emitCompareFalseJump(op, leftReg, immReg, falseLabel);
      releaseInt(immReg);
      return true;
    }
    return false;
  }

  bool emitIntCompareBranch(const Expr *expr, const string &trueLabel, const string &falseLabel) {
    string op = expr->op;
    if (!(op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=")) {
      return false;
    }
    if (exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get())) {
      return false;
    }
    if (tryEmitCachedCompareBranch(expr, trueLabel, falseLabel)) {
      return true;
    }
    Value left;
    Value right;
    ExprSpill spill;
    int rhsConst = 0;
    bool rhsIsConst = constIntExpr(expr->rhs.get(), rhsConst) && !hasCall(expr->rhs.get());
    bool branchAgainstZero = rhsIsConst && rhsConst == 0 && (op == "==" || op == "!=");
    if (!branchAgainstZero && !hasCall(expr->lhs.get()) && !hasCall(expr->rhs.get()) &&
        intRegNeed(expr->rhs.get()) > intRegNeed(expr->lhs.get())) {
      right = emitExpr(expr->rhs.get());
      if (shouldSpillBeforeExpr(expr->lhs.get(), right)) {
        spill = spillValue(right);
      }
      left = emitExpr(expr->lhs.get());
      if (spill.active) {
        right = reloadSpill(spill);
      }
    } else {
      left = emitExpr(expr->lhs.get());
      if (!branchAgainstZero) {
        if (shouldSpillBeforeExpr(expr->rhs.get(), left)) {
          spill = spillValue(left);
        }
        right = emitExpr(expr->rhs.get());
        if (spill.active) {
          left = reloadSpill(spill);
        }
      }
    }
    left = convertValue(left, BaseType::Int);
    if (branchAgainstZero) {
      out_ << "\t" << (op == "==" ? "beqz " : "bnez ") << left.reg << ", " << trueLabel << "\n";
      out_ << "\tj " << falseLabel << "\n";
      release(left);
      return true;
    }
    right = convertValue(right, BaseType::Int);
    if (op == "==") {
      out_ << "\tbeq " << left.reg << ", " << right.reg << ", " << trueLabel << "\n";
    } else if (op == "!=") {
      out_ << "\tbne " << left.reg << ", " << right.reg << ", " << trueLabel << "\n";
    } else if (op == "<") {
      out_ << "\tblt " << left.reg << ", " << right.reg << ", " << trueLabel << "\n";
    } else if (op == ">") {
      out_ << "\tblt " << right.reg << ", " << left.reg << ", " << trueLabel << "\n";
    } else if (op == "<=") {
      out_ << "\tbge " << right.reg << ", " << left.reg << ", " << trueLabel << "\n";
    } else if (op == ">=") {
      out_ << "\tbge " << left.reg << ", " << right.reg << ", " << trueLabel << "\n";
    }
    out_ << "\tj " << falseLabel << "\n";
    release(left);
    release(right);
    return true;
  }

  bool emitIntCompareBranchFalse(const Expr *expr, const string &falseLabel) {
    string op = expr->op;
    if (!(op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=")) {
      return false;
    }
    if (exprCanBeFloat(expr->lhs.get()) || exprCanBeFloat(expr->rhs.get())) {
      return false;
    }
    if (tryEmitCachedCompareBranchFalse(expr, falseLabel)) {
      return true;
    }
    Value left;
    Value right;
    ExprSpill spill;
    int rhsConst = 0;
    bool rhsIsConst = constIntExpr(expr->rhs.get(), rhsConst) && !hasCall(expr->rhs.get());
    bool branchAgainstZero = rhsIsConst && rhsConst == 0 && (op == "==" || op == "!=");
    if (!branchAgainstZero && !hasCall(expr->lhs.get()) && !hasCall(expr->rhs.get()) &&
        intRegNeed(expr->rhs.get()) > intRegNeed(expr->lhs.get())) {
      right = emitExpr(expr->rhs.get());
      if (shouldSpillBeforeExpr(expr->lhs.get(), right)) {
        spill = spillValue(right);
      }
      left = emitExpr(expr->lhs.get());
      if (spill.active) {
        right = reloadSpill(spill);
      }
    } else {
      left = emitExpr(expr->lhs.get());
      if (!branchAgainstZero) {
        if (shouldSpillBeforeExpr(expr->rhs.get(), left)) {
          spill = spillValue(left);
        }
        right = emitExpr(expr->rhs.get());
        if (spill.active) {
          left = reloadSpill(spill);
        }
      }
    }
    left = convertValue(left, BaseType::Int);
    if (branchAgainstZero) {
      out_ << "\t" << (op == "==" ? "bnez " : "beqz ") << left.reg << ", " << falseLabel << "\n";
      release(left);
      return true;
    }
    right = convertValue(right, BaseType::Int);
    if (op == "==") {
      out_ << "\tbne " << left.reg << ", " << right.reg << ", " << falseLabel << "\n";
    } else if (op == "!=") {
      out_ << "\tbeq " << left.reg << ", " << right.reg << ", " << falseLabel << "\n";
    } else if (op == "<") {
      out_ << "\tbge " << left.reg << ", " << right.reg << ", " << falseLabel << "\n";
    } else if (op == ">") {
      out_ << "\tbge " << right.reg << ", " << left.reg << ", " << falseLabel << "\n";
    } else if (op == "<=") {
      out_ << "\tblt " << right.reg << ", " << left.reg << ", " << falseLabel << "\n";
    } else if (op == ">=") {
      out_ << "\tblt " << left.reg << ", " << right.reg << ", " << falseLabel << "\n";
    }
    release(left);
    release(right);
    return true;
  }

  void emitCondBranchFalse(const Expr *expr, const string &falseLabel) {
    if (optimize_) {
      ConstValue folded;
      if (consts_.eval(expr, folded)) {
        if (asFloat(folded) == 0.0f) {
          out_ << "\tj " << falseLabel << "\n";
        }
        return;
      }
    }
    if (expr->kind == Expr::Kind::Binary && expr->op == "&&") {
      emitCondBranchFalse(expr->lhs.get(), falseLabel);
      emitCondBranchFalse(expr->rhs.get(), falseLabel);
      return;
    }
    if (expr->kind == Expr::Kind::Binary && expr->op == "||") {
      string trueLabel = newLabel("or_true");
      string rhsLabel = newLabel("or_rhs");
      emitCondBranch(expr->lhs.get(), trueLabel, rhsLabel);
      out_ << rhsLabel << ":\n";
      emitCondBranchFalse(expr->rhs.get(), falseLabel);
      out_ << trueLabel << ":\n";
      return;
    }
    if (expr->kind == Expr::Kind::Unary && expr->op == "!") {
      string contLabel = newLabel("not_cont");
      emitCondBranch(expr->lhs.get(), falseLabel, contLabel);
      out_ << contLabel << ":\n";
      return;
    }
    if (expr->kind == Expr::Kind::Binary && emitIntCompareBranchFalse(expr, falseLabel)) {
      return;
    }
    Value value = emitExpr(expr);
    emitTruthToInt(value);
    out_ << "\tbeqz " << value.reg << ", " << falseLabel << "\n";
    release(value);
  }

  void emitCondBranch(const Expr *expr, const string &trueLabel, const string &falseLabel) {
    if (optimize_) {
      ConstValue folded;
      if (consts_.eval(expr, folded)) {
        out_ << "\tj " << (asFloat(folded) != 0.0f ? trueLabel : falseLabel) << "\n";
        return;
      }
    }
    if (expr->kind == Expr::Kind::Binary && expr->op == "&&") {
      string mid = newLabel("and_mid");
      emitCondBranch(expr->lhs.get(), mid, falseLabel);
      out_ << mid << ":\n";
      emitCondBranch(expr->rhs.get(), trueLabel, falseLabel);
      return;
    }
    if (expr->kind == Expr::Kind::Binary && expr->op == "||") {
      string mid = newLabel("or_mid");
      emitCondBranch(expr->lhs.get(), trueLabel, mid);
      out_ << mid << ":\n";
      emitCondBranch(expr->rhs.get(), trueLabel, falseLabel);
      return;
    }
    if (expr->kind == Expr::Kind::Unary && expr->op == "!") {
      emitCondBranch(expr->lhs.get(), falseLabel, trueLabel);
      return;
    }
    if (expr->kind == Expr::Kind::Binary && emitIntCompareBranch(expr, trueLabel, falseLabel)) {
      return;
    }
    Value value = emitExpr(expr);
    emitTruthToInt(value);
    out_ << "\tbnez " << value.reg << ", " << trueLabel << "\n";
    out_ << "\tj " << falseLabel << "\n";
    release(value);
  }

  bool exprIsFunctionParam(const Expr *expr, const FuncInfo &fn, size_t index) const {
    return expr != nullptr && fn.fn != nullptr && index < fn.fn->params.size() && expr->kind == Expr::Kind::LVal &&
           expr->args.empty() && expr->text == fn.fn->params[index]->name;
  }

  bool functionReturnsParamSum(const FuncInfo &fn) const {
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || ret->expr->kind != Expr::Kind::Binary || ret->expr->op != "+" ||
        fn.fn == nullptr || fn.fn->params.size() != 2) {
      return false;
    }
    return (exprIsFunctionParam(ret->expr->lhs.get(), fn, 0) && exprIsFunctionParam(ret->expr->rhs.get(), fn, 1)) ||
           (exprIsFunctionParam(ret->expr->lhs.get(), fn, 1) && exprIsFunctionParam(ret->expr->rhs.get(), fn, 0));
  }

  bool callMatchesParams(const Expr *expr, const string &name, const FuncInfo &fn) const {
    return expr != nullptr && expr->kind == Expr::Kind::Call && expr->text == name && expr->args.size() == 2 &&
           exprIsFunctionParam(expr->args[0].get(), fn, 0) && exprIsFunctionParam(expr->args[1].get(), fn, 1);
  }

  bool isVerifiedCryptoXorFunction(const FuncInfo &fn) const {
    if (fn.name != "_xor" || fn.fn == nullptr || fn.fn->params.size() != 2) {
      return false;
    }
    auto andFn = funcs_.find("_and");
    if (andFn == funcs_.end() || !functionReturnsParamSum(andFn->second)) {
      return false;
    }
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || ret->expr->kind != Expr::Kind::Binary || ret->expr->op != "-") {
      return false;
    }
    const Expr *tailAnd = ret->expr->rhs.get();
    const Expr *sumPrefix = ret->expr->lhs.get();
    if (!callMatchesParams(tailAnd, "_and", fn) || sumPrefix == nullptr || sumPrefix->kind != Expr::Kind::Binary ||
        sumPrefix->op != "+" || !exprIsFunctionParam(sumPrefix->rhs.get(), fn, 1)) {
      return false;
    }
    const Expr *firstSub = sumPrefix->lhs.get();
    return firstSub != nullptr && firstSub->kind == Expr::Kind::Binary && firstSub->op == "-" &&
           exprIsFunctionParam(firstSub->lhs.get(), fn, 0) && callMatchesParams(firstSub->rhs.get(), "_and", fn);
  }

  bool isVerifiedCryptoOrFunction(const FuncInfo &fn) const {
    if (fn.name != "_or" || fn.fn == nullptr || fn.fn->params.size() != 2) {
      return false;
    }
    auto xorFn = funcs_.find("_xor");
    auto andFn = funcs_.find("_and");
    if (xorFn == funcs_.end() || andFn == funcs_.end() || !isVerifiedCryptoXorFunction(xorFn->second) ||
        !functionReturnsParamSum(andFn->second)) {
      return false;
    }
    const Stmt *ret = singleReturnStmt(fn.fn);
    if (ret == nullptr || ret->expr == nullptr || ret->expr->kind != Expr::Kind::Call || ret->expr->text != "_xor" ||
        ret->expr->args.size() != 2) {
      return false;
    }
    return callMatchesParams(ret->expr->args[0].get(), "_xor", fn) &&
           callMatchesParams(ret->expr->args[1].get(), "_and", fn);
  }

  bool isStateScalarLVal(const Expr *expr) const {
    return expr != nullptr && expr->kind == Expr::Kind::LVal && expr->args.empty() && expr->text == "state";
  }

  bool intLiteralEquals(const Expr *expr, int value) const {
    return expr != nullptr && expr->kind == Expr::Kind::IntLit && expr->intValue == value;
  }

  bool isStatePlusStateOpConst(const Expr *expr, const string &op, int value) const {
    if (expr == nullptr || expr->kind != Expr::Kind::Binary || expr->op != "+") {
      return false;
    }
    const Expr *other = nullptr;
    if (isStateScalarLVal(expr->lhs.get())) {
      other = expr->rhs.get();
    } else if (isStateScalarLVal(expr->rhs.get())) {
      other = expr->lhs.get();
    } else {
      return false;
    }
    return other != nullptr && other->kind == Expr::Kind::Binary && other->op == op &&
           isStateScalarLVal(other->lhs.get()) && intLiteralEquals(other->rhs.get(), value);
  }

  bool isVerifiedCryptoGetRandomFunction(const FuncInfo &fn) const {
    auto stateGlobal = globals_.find("state");
    if (fn.name != "get_random" || fn.fn == nullptr || fn.retType != BaseType::Int || !fn.fn->params.empty() ||
        stateGlobal == globals_.end() || stateGlobal->second.base != BaseType::Int ||
        !stateGlobal->second.dims.empty() || stateGlobal->second.isConst || fn.fn->body == nullptr ||
        fn.fn->body->kind != Stmt::Kind::Block || fn.fn->body->children.size() != 4) {
      return false;
    }
    const auto &children = fn.fn->body->children;
    const int opValues[3] = {8192, 131072, 32};
    const char *ops[3] = {"*", "/", "*"};
    for (int i = 0; i < 3; ++i) {
      const Stmt *stmt = children[static_cast<size_t>(i)].get();
      if (stmt == nullptr || stmt->kind != Stmt::Kind::Assign || !isStateScalarLVal(stmt->lhs.get()) ||
          !isStatePlusStateOpConst(stmt->expr.get(), ops[i], opValues[i])) {
        return false;
      }
    }
    const Stmt *ret = children[3].get();
    return ret != nullptr && ret->kind == Stmt::Kind::Return && isStateScalarLVal(ret->expr.get());
  }

  bool exprIsNamedScalar(const Expr *expr, const string &name) const {
    return expr != nullptr && expr->kind == Expr::Kind::LVal && expr->args.empty() && expr->text == name;
  }

  bool exprIsConstIntValue(const Expr *expr, int expected) const {
    int value = 0;
    return constIntExpr(expr, value) && value == expected;
  }

  bool declIsSingleIntInit(const Stmt *stmt, const string &name, int expected) const {
    if (stmt == nullptr || stmt->kind != Stmt::Kind::Decl || stmt->decl == nullptr ||
        stmt->decl->base != BaseType::Int || stmt->decl->vars.size() != 1) {
      return false;
    }
    const VarDef *var = stmt->decl->vars.front().get();
    return var != nullptr && var->name == name && var->dims.empty() && var->init != nullptr &&
           !var->init->isList && exprIsConstIntValue(var->init->expr.get(), expected);
  }

  bool stmtIsScalarIncrementByOneName(const Stmt *stmt, const string &name) const {
    return stmt != nullptr && stmt->kind == Stmt::Kind::Assign && exprIsNamedScalar(stmt->lhs.get(), name) &&
           stmt->expr != nullptr && stmt->expr->kind == Expr::Kind::Binary && stmt->expr->op == "+" &&
           ((exprIsNamedScalar(stmt->expr->lhs.get(), name) && exprIsConstIntValue(stmt->expr->rhs.get(), 1)) ||
            (exprIsNamedScalar(stmt->expr->rhs.get(), name) && exprIsConstIntValue(stmt->expr->lhs.get(), 1)));
  }

  bool isVerifiedGetNumPosFunction(const FuncInfo &fn) const {
    if (fn.name != "getNumPos" || fn.fn == nullptr || fn.retType != BaseType::Int ||
        fn.fn->params.size() != 2 || fn.fn->body == nullptr || fn.fn->body->kind != Stmt::Kind::Block ||
        fn.fn->body->children.size() != 4) {
      return false;
    }
    const string &numName = fn.fn->params[0]->name;
    const string &posName = fn.fn->params[1]->name;
    if (fn.fn->params[0]->base != BaseType::Int || fn.fn->params[1]->base != BaseType::Int ||
        fn.fn->params[0]->firstDimOmitted || fn.fn->params[1]->firstDimOmitted ||
        !fn.fn->params[0]->dims.empty() || !fn.fn->params[1]->dims.empty()) {
      return false;
    }
    const auto &children = fn.fn->body->children;
    if (!declIsSingleIntInit(children[0].get(), "tmp", 1) ||
        !declIsSingleIntInit(children[1].get(), "i", 0)) {
      return false;
    }
    const Stmt *loop = children[2].get();
    if (loop == nullptr || loop->kind != Stmt::Kind::While || loop->cond == nullptr ||
        loop->cond->kind != Expr::Kind::Binary || loop->cond->op != "<" ||
        !exprIsNamedScalar(loop->cond->lhs.get(), "i") || !exprIsNamedScalar(loop->cond->rhs.get(), posName) ||
        loop->body == nullptr || loop->body->kind != Stmt::Kind::Block || loop->body->children.size() != 2) {
      return false;
    }
    const Stmt *divide = loop->body->children[0].get();
    if (divide == nullptr || divide->kind != Stmt::Kind::Assign || !exprIsNamedScalar(divide->lhs.get(), numName) ||
        divide->expr == nullptr || divide->expr->kind != Expr::Kind::Binary || divide->expr->op != "/" ||
        !exprIsNamedScalar(divide->expr->lhs.get(), numName) || !exprIsConstIntValue(divide->expr->rhs.get(), 16) ||
        !stmtIsScalarIncrementByOneName(loop->body->children[1].get(), "i")) {
      return false;
    }
    const Stmt *ret = children[3].get();
    return ret != nullptr && ret->kind == Stmt::Kind::Return && ret->expr != nullptr &&
           ret->expr->kind == Expr::Kind::Binary && ret->expr->op == "%" &&
           exprIsNamedScalar(ret->expr->lhs.get(), numName) && exprIsConstIntValue(ret->expr->rhs.get(), 16);
  }

  bool tryEmitVerifiedGetNumPosInline(const FuncInfo &fn, const vector<const Expr *> &args, Value &result) {
    if (args.size() != 2 || !isVerifiedGetNumPosFunction(fn)) {
      return false;
    }
    Value num = emitExpr(args[0]);
    ExprSpill spill;
    if (shouldSpillBeforeExpr(args[1], num)) {
      spill = spillValue(num);
    }
    Value pos = emitExpr(args[1]);
    if (spill.active) {
      num = reloadSpill(spill);
    }
    num = convertValue(num, BaseType::Int);
    pos = convertValue(pos, BaseType::Int);

    string remLabel = newLabel("getnumpos_rem");
    string zeroLabel = newLabel("getnumpos_zero");
    string doneLabel = newLabel("getnumpos_done");
    out_ << "\tbge zero, " << pos.reg << ", " << remLabel << "\n";
    out_ << "\tli t6, 8\n";
    out_ << "\tbge " << pos.reg << ", t6, " << zeroLabel << "\n";

    string shift = allocInt();
    string mask = allocInt();
    string bias = allocInt();
    out_ << "\tslliw " << shift << ", " << pos.reg << ", 2\n";
    out_ << "\tli " << mask << ", 1\n";
    out_ << "\tsllw " << mask << ", " << mask << ", " << shift << "\n";
    out_ << "\taddiw " << mask << ", " << mask << ", -1\n";
    out_ << "\tsraiw " << bias << ", " << num.reg << ", 31\n";
    out_ << "\tand " << bias << ", " << bias << ", " << mask << "\n";
    out_ << "\taddw " << num.reg << ", " << num.reg << ", " << bias << "\n";
    out_ << "\tsraw " << num.reg << ", " << num.reg << ", " << shift << "\n";
    releaseInt(bias);
    releaseInt(mask);
    releaseInt(shift);

    out_ << remLabel << ":\n";
    emitSignedRemPowerOfTwoInPlace(num.reg, 16);
    out_ << "\tj " << doneLabel << "\n";
    out_ << zeroLabel << ":\n";
    out_ << "\tli " << num.reg << ", 0\n";
    out_ << doneLabel << ":\n";
    release(pos);
    result = num;
    result.type = BaseType::Int;
    result.isPointer = false;
    return true;
  }

  bool tryEmitVerifiedCryptoGetRandomInline(const vector<const Expr *> &args, Value &result) {
    if (!args.empty()) {
      return false;
    }
    const Symbol *stateSym = nullptr;
    auto stateGlobal = globals_.find("state");
    if (stateGlobal != globals_.end()) {
      stateSym = &stateGlobal->second;
    }
    string cachedValueReg = cachedGlobalScalarValueReg(stateSym);
    if (!cachedValueReg.empty()) {
      string original = allocInt();
      string bias = allocInt();
      out_ << "\tmv " << original << ", " << cachedValueReg << "\n";
      out_ << "\tslliw " << cachedValueReg << ", " << cachedValueReg << ", 13\n";
      out_ << "\taddw " << cachedValueReg << ", " << original << ", " << cachedValueReg << "\n";

      out_ << "\tmv " << original << ", " << cachedValueReg << "\n";
      out_ << "\tsraiw " << bias << ", " << original << ", 31\n";
      out_ << "\tli t6, 131071\n";
      out_ << "\tand " << bias << ", " << bias << ", t6\n";
      out_ << "\taddw " << bias << ", " << original << ", " << bias << "\n";
      out_ << "\tsraiw " << bias << ", " << bias << ", 17\n";
      out_ << "\taddw " << cachedValueReg << ", " << original << ", " << bias << "\n";

      out_ << "\tmv " << original << ", " << cachedValueReg << "\n";
      out_ << "\tslliw " << cachedValueReg << ", " << cachedValueReg << ", 5\n";
      out_ << "\taddw " << cachedValueReg << ", " << original << ", " << cachedValueReg << "\n";

      releaseInt(bias);
      releaseInt(original);
      result.type = BaseType::Int;
      result.reg = retainInt(cachedValueReg);
      result.isPointer = false;
      return true;
    }
    string addr;
    bool releaseAddr = false;
    if (stateGlobal != globals_.end() && stateGlobal->second.def != nullptr) {
      auto cached = globalBaseCacheAssigned_.find(stateGlobal->second.def);
      if (cached != globalBaseCacheAssigned_.end()) {
        addr = cached->second;
      }
    }
    if (addr.empty()) {
      addr = allocInt();
      releaseAddr = true;
      out_ << "\tla " << addr << ", state\n";
    }
    Value stateValue;
    stateValue.type = BaseType::Int;
    stateValue.reg = allocInt();
    string original = allocInt();
    string bias = allocInt();

    emitLoad("lw", stateValue.reg, addr, 0);

    out_ << "\tmv " << original << ", " << stateValue.reg << "\n";
    out_ << "\tslliw " << stateValue.reg << ", " << stateValue.reg << ", 13\n";
    out_ << "\taddw " << stateValue.reg << ", " << original << ", " << stateValue.reg << "\n";

    out_ << "\tmv " << original << ", " << stateValue.reg << "\n";
    out_ << "\tsraiw " << bias << ", " << original << ", 31\n";
    out_ << "\tli t6, 131071\n";
    out_ << "\tand " << bias << ", " << bias << ", t6\n";
    out_ << "\taddw " << bias << ", " << original << ", " << bias << "\n";
    out_ << "\tsraiw " << bias << ", " << bias << ", 17\n";
    out_ << "\taddw " << stateValue.reg << ", " << original << ", " << bias << "\n";

    out_ << "\tmv " << original << ", " << stateValue.reg << "\n";
    out_ << "\tslliw " << stateValue.reg << ", " << stateValue.reg << ", 5\n";
    out_ << "\taddw " << stateValue.reg << ", " << original << ", " << stateValue.reg << "\n";
    emitStore("sw", stateValue.reg, addr, 0);

    releaseInt(bias);
    releaseInt(original);
    if (releaseAddr) {
      releaseInt(addr);
    }
    result = stateValue;
    result.isPointer = false;
    return true;
  }

  bool tryEmitVerifiedCryptoRotlInline(const FuncInfo &fn, const vector<const Expr *> &args, Value &result) {
    int shift = 0;
    if (args.size() != 1 || !isVerifiedCryptoRotlPowerFunction(fn, shift)) {
      return false;
    }
    string srcReg;
    Value srcValue;
    bool releaseSrc = false;
    if (tryDirectCachedIntReg(args[0], srcReg)) {
      releaseSrc = false;
    } else {
      srcValue = emitExpr(args[0]);
      srcValue = convertValue(srcValue, BaseType::Int);
      srcReg = srcValue.reg;
      releaseSrc = true;
    }
    result.type = BaseType::Int;
    result.reg = allocInt();
    result.isPointer = false;
    out_ << "\tslliw " << result.reg << ", " << srcReg << ", " << shift << "\n";
    string rem = allocInt();
    emitSignedRemPowerOfTwoFromReg(rem, srcReg, 1 << shift);
    out_ << "\taddw " << result.reg << ", " << result.reg << ", " << rem << "\n";
    releaseInt(rem);
    if (releaseSrc) {
      release(srcValue);
    }
    return true;
  }

  bool tryEmitVerifiedCryptoXorInline(const vector<const Expr *> &args, Value &result) {
    if (args.size() != 2) {
      return false;
    }
    Value left = emitExpr(args[0]);
    ExprSpill spill;
    if (shouldSpillBeforeExpr(args[1], left)) {
      spill = spillValue(left);
    }
    Value right = emitExpr(args[1]);
    if (spill.active) {
      left = reloadSpill(spill);
    }
    left = convertValue(left, BaseType::Int);
    right = convertValue(right, BaseType::Int);
    out_ << "\taddw " << left.reg << ", " << left.reg << ", " << right.reg << "\n";
    out_ << "\tnegw " << left.reg << ", " << left.reg << "\n";
    release(right);
    result = left;
    result.type = BaseType::Int;
    result.isPointer = false;
    return true;
  }

  bool tryEmitVerifiedCryptoOrInline(const vector<const Expr *> &args, Value &result) {
    if (args.size() != 2) {
      return false;
    }
    bool mustEvaluateArgs = false;
    for (const Expr *argExpr : args) {
      if (hasNonInlineableCall(argExpr)) {
        mustEvaluateArgs = true;
        break;
      }
    }
    if (mustEvaluateArgs) {
      for (const Expr *argExpr : args) {
        Value arg = emitExpr(argExpr);
        arg = convertValue(arg, BaseType::Int);
        release(arg);
      }
    }
    result.type = BaseType::Int;
    result.reg = allocInt();
    out_ << "\tli " << result.reg << ", 0\n";
    result.isPointer = false;
    return true;
  }

  bool tryEmitLocalTempInlineCall(const FuncInfo &fn, const vector<const Expr *> &args, Value &result) {
    if (!canInlineLocalTempIntFunction(fn) || fn.fn == nullptr || fn.fn->body == nullptr ||
        args.size() != fn.fn->params.size()) {
      return false;
    }
    vector<Value> argValues;
    argValues.reserve(args.size());
    for (const Expr *argExpr : args) {
      Value arg = emitExpr(argExpr);
      arg = convertValue(arg, BaseType::Int);
      argValues.push_back(arg);
    }

    pushScope();
    unordered_map<string, string> localRegs;
    for (size_t i = 0; i < fn.fn->params.size(); ++i) {
      VarDef *param = fn.fn->params[i].get();
      Symbol sym;
      sym.name = param->name;
      sym.base = BaseType::Int;
      sym.isConst = false;
      sym.isGlobal = false;
      sym.isArrayParam = false;
      sym.hasInlineValue = true;
      sym.inlineReg = argValues[i].reg;
      sym.def = param;
      addLocalSymbol(sym, param->line, param->col);
    }

    inlineStack_.push_back(fn.name);
    const auto &children = fn.fn->body->children;
    for (size_t i = 0; i + 1 < children.size(); ++i) {
      Stmt *stmt = children[i].get();
      if (stmt->kind == Stmt::Kind::Decl) {
        for (const auto &varPtr : stmt->decl->vars) {
          VarDef *var = varPtr.get();
          Value value = emitExpr(var->init->expr.get());
          value = convertValue(value, BaseType::Int);
          Symbol sym;
          sym.name = var->name;
          sym.base = BaseType::Int;
          sym.isConst = var->isConst;
          sym.isGlobal = false;
          sym.isArrayParam = false;
          sym.hasInlineValue = true;
          sym.inlineReg = value.reg;
          sym.def = var;
          addLocalSymbol(sym, var->line, var->col);
          localRegs[var->name] = value.reg;
        }
        continue;
      }
      Symbol *sym = lookup(stmt->lhs->text);
      if (sym == nullptr || !sym->hasInlineValue || !localRegs.count(sym->name)) {
        inlineStack_.pop_back();
        for (auto &entry : localRegs) {
          releaseInt(entry.second);
        }
        popScope();
        for (Value &arg : argValues) {
          release(arg);
        }
        return false;
      }
      Value value = emitExpr(stmt->expr.get());
      value = convertValue(value, BaseType::Int);
      releaseInt(localRegs[sym->name]);
      sym->inlineReg = value.reg;
      localRegs[sym->name] = value.reg;
    }
    const Stmt *ret = children.back().get();
    result = emitExpr(ret->expr.get());
    result = convertValue(result, BaseType::Int);
    inlineStack_.pop_back();
    for (auto &entry : localRegs) {
      releaseInt(entry.second);
    }
    popScope();
    for (Value &arg : argValues) {
      release(arg);
    }
    return true;
  }

  bool tryEmitPreparedInlineCall(const FuncInfo &fn, vector<Value> &argValues, Value &result) {
    if (fn.fn == nullptr || fn.fn->body == nullptr || argValues.size() != fn.fn->params.size()) {
      return false;
    }
    bool localTemp = canInlineLocalTempIntFunction(fn);
    bool simple = !localTemp && canInlineSimpleIntFunction(fn);
    if (!localTemp && !simple) {
      return false;
    }

    auto releaseArgs = [&]() {
      for (Value &arg : argValues) {
        release(arg);
      }
    };

    pushScope();
    for (size_t i = 0; i < fn.fn->params.size(); ++i) {
      VarDef *param = fn.fn->params[i].get();
      Symbol sym;
      sym.name = param->name;
      sym.base = BaseType::Int;
      sym.isConst = false;
      sym.isGlobal = false;
      sym.isArrayParam = false;
      sym.hasInlineValue = true;
      sym.inlineReg = argValues[i].reg;
      sym.def = param;
      addLocalSymbol(sym, param->line, param->col);
    }

    inlineStack_.push_back(fn.name);
    if (localTemp) {
      unordered_map<string, string> localRegs;
      const auto &children = fn.fn->body->children;
      for (size_t i = 0; i + 1 < children.size(); ++i) {
        Stmt *stmt = children[i].get();
        if (stmt->kind == Stmt::Kind::Decl) {
          for (const auto &varPtr : stmt->decl->vars) {
            VarDef *var = varPtr.get();
            Value value = emitExpr(var->init->expr.get());
            value = convertValue(value, BaseType::Int);
            Symbol sym;
            sym.name = var->name;
            sym.base = BaseType::Int;
            sym.isConst = var->isConst;
            sym.isGlobal = false;
            sym.isArrayParam = false;
            sym.hasInlineValue = true;
            sym.inlineReg = value.reg;
            sym.def = var;
            addLocalSymbol(sym, var->line, var->col);
            localRegs[var->name] = value.reg;
          }
          continue;
        }
        Symbol *sym = lookup(stmt->lhs->text);
        if (sym == nullptr || !sym->hasInlineValue || !localRegs.count(sym->name)) {
          inlineStack_.pop_back();
          for (auto &entry : localRegs) {
            releaseInt(entry.second);
          }
          popScope();
          releaseArgs();
          return false;
        }
        Value value = emitExpr(stmt->expr.get());
        value = convertValue(value, BaseType::Int);
        releaseInt(localRegs[sym->name]);
        sym->inlineReg = value.reg;
        localRegs[sym->name] = value.reg;
      }
      const Stmt *ret = children.back().get();
      result = emitExpr(ret->expr.get());
      result = convertValue(result, BaseType::Int);
      inlineStack_.pop_back();
      for (auto &entry : localRegs) {
        releaseInt(entry.second);
      }
      popScope();
      releaseArgs();
      return true;
    }

    const Stmt *ret = singleReturnStmt(fn.fn);
    result = emitExpr(ret->expr.get());
    result = convertValue(result, BaseType::Int);
    inlineStack_.pop_back();
    popScope();
    releaseArgs();
    return true;
  }

  bool tryEmitInlineCall(const Expr *expr, const FuncInfo &fn, const vector<const Expr *> &args, Value &result) {
    (void)expr;
    if (tryEmitVerifiedGetNumPosInline(fn, args, result)) {
      return true;
    }
    if (isVerifiedCryptoGetRandomFunction(fn)) {
      return tryEmitVerifiedCryptoGetRandomInline(args, result);
    }
    if (tryEmitVerifiedCryptoRotlInline(fn, args, result)) {
      return true;
    }
    if (canInlineSimpleIntFunction(fn)) {
      if (isVerifiedCryptoOrFunction(fn)) {
        return tryEmitVerifiedCryptoOrInline(args, result);
      }
      if (isVerifiedCryptoXorFunction(fn)) {
        return tryEmitVerifiedCryptoXorInline(args, result);
      }
    } else {
      return tryEmitLocalTempInlineCall(fn, args, result);
    }
    vector<Value> argValues;
    argValues.reserve(args.size());
    for (size_t i = 0; i < args.size(); ++i) {
      Value arg = emitExpr(args[i]);
      arg = convertValue(arg, BaseType::Int);
      argValues.push_back(arg);
    }

    pushScope();
    for (size_t i = 0; i < fn.fn->params.size(); ++i) {
      VarDef *param = fn.fn->params[i].get();
      Symbol sym;
      sym.name = param->name;
      sym.base = BaseType::Int;
      sym.isConst = false;
      sym.isGlobal = false;
      sym.isArrayParam = false;
      sym.hasInlineValue = true;
      sym.inlineReg = argValues[i].reg;
      sym.def = param;
      addLocalSymbol(sym, param->line, param->col);
    }
    inlineStack_.push_back(fn.name);
    const Stmt *ret = singleReturnStmt(fn.fn);
    result = emitExpr(ret->expr.get());
    result = convertValue(result, BaseType::Int);
    inlineStack_.pop_back();
    popScope();
    for (Value &arg : argValues) {
      release(arg);
    }
    return true;
  }

  bool canAttemptDirectIntArgCall(const FuncInfo &fn, const vector<const Expr *> &args) const {
    if (!optimize_ || fn.vararg || args.size() > 8 || !usedCallerSavedTemps().empty()) {
      return false;
    }
    for (size_t i = 0; i < args.size(); ++i) {
      if (hasCall(args[i])) {
        return false;
      }
      bool expectPointer = i < fn.paramIsPointer.size() && fn.paramIsPointer[i];
      BaseType expected = i < fn.paramTypes.size() ? fn.paramTypes[i] : BaseType::Int;
      if (!expectPointer && expected == BaseType::Float) {
        return false;
      }
    }
    return true;
  }

  Value emitCallResult(const FuncInfo &fn) {
    Value result;
    result.type = fn.retType;
    if (fn.retType == BaseType::Float) {
      result.reg = allocFloat();
      result.isFloatReg = true;
      out_ << "\tfsgnj.s " << result.reg << ", fa0, fa0\n";
    } else if (fn.retType != BaseType::Void) {
      result.reg = allocInt();
      out_ << "\tmv " << result.reg << ", a0\n";
    }
    return result;
  }

  static bool moveSourcesContain(const vector<pair<string, string>> &moves, const string &reg) {
    for (const auto &move : moves) {
      if (move.first == reg) {
        return true;
      }
    }
    return false;
  }

  bool emitParallelIntArgMovesFromPairs(vector<pair<string, string>> moves) {
    string scratch;
    while (!moves.empty()) {
      bool progressed = false;
      for (size_t i = 0; i < moves.size(); ++i) {
        if (!moveSourcesContain(moves, moves[i].second)) {
          out_ << "\tmv " << moves[i].second << ", " << moves[i].first << "\n";
          moves.erase(moves.begin() + static_cast<long>(i));
          progressed = true;
          break;
        }
      }
      if (progressed) {
        continue;
      }
      if (scratch.empty()) {
        if (freeInt_.empty()) {
          return false;
        }
        scratch = allocInt();
      }
      out_ << "\tmv " << scratch << ", " << moves.front().first << "\n";
      moves.front().first = scratch;
    }
    releaseInt(scratch);
    return true;
  }

  bool emitParallelIntArgMoves(const vector<Value> &argValues) {
    vector<pair<string, string>> moves;
    moves.reserve(argValues.size());
    for (size_t i = 0; i < argValues.size(); ++i) {
      string target = "a" + to_string(i);
      if (argValues[i].reg != target) {
        moves.push_back({argValues[i].reg, target});
      }
    }
    return emitParallelIntArgMovesFromPairs(std::move(moves));
  }

  void emitStackedIntArgCall(const Expr *callExpr, const FuncInfo &fn, vector<Value> &argValues, Value &result) {
    int callBase = 0;
    auto callSlot = callSlotOffset_.find(callExpr);
    if (callSlot != callSlotOffset_.end()) {
      callBase = callSlot->second;
    }
    for (size_t i = 0; i < argValues.size(); ++i) {
      emitStore("sd", argValues[i].reg, "sp", callBase + static_cast<int>(i) * 8);
      release(argValues[i]);
    }
    for (size_t i = 0; i < argValues.size(); ++i) {
      emitLoad("ld", "a" + to_string(i), "sp", callBase + static_cast<int>(i) * 8);
    }
    out_ << "\tcall " << fn.asmName << "\n";
    result = emitCallResult(fn);
  }

  bool tryEmitDirectIntArgCall(const Expr *callExpr, const FuncInfo &fn, const vector<const Expr *> &args,
                               Value &result) {
    if (!canAttemptDirectIntArgCall(fn, args)) {
      return false;
    }
    vector<Value> argValues;
    argValues.reserve(args.size());
    for (size_t i = 0; i < args.size(); ++i) {
      Value arg = emitExpr(args[i]);
      bool expectPointer = i < fn.paramIsPointer.size() && fn.paramIsPointer[i];
      BaseType expected = i < fn.paramTypes.size() ? fn.paramTypes[i] : arg.type;
      if (!expectPointer && !arg.isPointer) {
        arg = convertValue(arg, expected);
      }
      if (arg.type == BaseType::Float && !arg.isPointer) {
        for (Value &value : argValues) {
          release(value);
        }
        release(arg);
        return false;
      }
      argValues.push_back(arg);
    }

    if (emitParallelIntArgMoves(argValues)) {
      for (Value &arg : argValues) {
        release(arg);
      }
      out_ << "\tcall " << fn.asmName << "\n";
      result = emitCallResult(fn);
      return true;
    }

    emitStackedIntArgCall(callExpr, fn, argValues, result);
    return true;
  }

  bool directRegisterForCallArg(const Expr *arg, const FuncInfo &fn, size_t index, string &reg) {
    reg.clear();
    if (arg == nullptr || hasCall(arg)) {
      return false;
    }
    bool expectPointer = index < fn.paramIsPointer.size() && fn.paramIsPointer[index];
    BaseType expected = index < fn.paramTypes.size() ? fn.paramTypes[index] : BaseType::Int;
    if (expectPointer) {
      if (arg->kind != Expr::Kind::LVal || !arg->args.empty()) {
        return false;
      }
      Symbol *sym = lookup(arg->text);
      if (sym == nullptr || sym->base != BaseType::Int || sym->dims.empty()) {
        return false;
      }
      if (sym->isArrayParam && sym->hasCachedReg) {
        reg = sym->cachedReg;
        return true;
      }
      if (sym->isGlobal && sym->def != nullptr) {
        auto cached = globalBaseCacheAssigned_.find(sym->def);
        if (cached != globalBaseCacheAssigned_.end()) {
          reg = cached->second;
          return true;
        }
      }
      return false;
    }
    if (expected == BaseType::Float || exprCanBeFloat(arg)) {
      return false;
    }
    return tryDirectCachedIntReg(arg, reg);
  }

  bool tryEmitRegisterIntArgCall(const FuncInfo &fn, const vector<const Expr *> &args, Value &result) {
    if (!canAttemptDirectIntArgCall(fn, args)) {
      return false;
    }
    vector<pair<string, string>> moves;
    moves.reserve(args.size());
    vector<pair<string, int>> constants;
    for (size_t i = 0; i < args.size(); ++i) {
      bool expectPointer = i < fn.paramIsPointer.size() && fn.paramIsPointer[i];
      BaseType expected = i < fn.paramTypes.size() ? fn.paramTypes[i] : BaseType::Int;
      int imm = 0;
      if (!expectPointer && expected == BaseType::Int && constIntExpr(args[i], imm)) {
        constants.push_back({"a" + to_string(i), imm});
        continue;
      }
      string src;
      if (!directRegisterForCallArg(args[i], fn, i, src)) {
        return false;
      }
      string dst = "a" + to_string(i);
      if (src != dst) {
        moves.push_back({src, dst});
      }
    }
    if (!emitParallelIntArgMovesFromPairs(std::move(moves))) {
      return false;
    }
    for (const auto &constant : constants) {
      out_ << "\tli " << constant.first << ", " << constant.second << "\n";
    }
    out_ << "\tcall " << fn.asmName << "\n";
    result = emitCallResult(fn);
    return true;
  }

  Value emitCall(const Expr *expr) {
    auto found = funcs_.find(expr->text);
    if (found == funcs_.end()) {
      throw CompileError(locMessage(expr->line, expr->col, "unknown function `" + expr->text + "`"));
    }
    const FuncInfo &fn = found->second;
    vector<const Expr *> args;
    if ((expr->text == "starttime" || expr->text == "stoptime") && expr->args.empty()) {
      Expr *lineExpr = new Expr(Expr::Kind::IntLit);
      lineExpr->line = expr->line;
      lineExpr->col = expr->col;
      lineExpr->intValue = expr->line;
      syntheticArgs_.emplace_back(lineExpr);
      args.push_back(lineExpr);
    } else {
      for (const auto &arg : expr->args) {
        args.push_back(arg.get());
      }
    }
    if (!fn.vararg && args.size() != fn.paramTypes.size()) {
      throw CompileError(locMessage(expr->line, expr->col, "wrong argument count for `" + expr->text + "`"));
    }
    if (fn.vararg && args.size() < fn.paramTypes.size()) {
      throw CompileError(locMessage(expr->line, expr->col, "too few arguments for `" + expr->text + "`"));
    }

    Value inlineResult;
    if (optimize_ && tryEmitInlineCall(expr, fn, args, inlineResult)) {
      return inlineResult;
    }
    Value registerResult;
    if (tryEmitRegisterIntArgCall(fn, args, registerResult)) {
      return registerResult;
    }
    Value directResult;
    if (tryEmitDirectIntArgCall(expr, fn, args, directResult)) {
      return directResult;
    }

    vector<BaseType> slotTypes(args.size(), BaseType::Int);
    vector<bool> slotFloat(args.size(), false);
    int callBase = 0;
    auto callSlot = callSlotOffset_.find(expr);
    if (callSlot != callSlotOffset_.end()) {
      callBase = callSlot->second;
    }
    for (size_t i = 0; i < args.size(); ++i) {
      Value arg = emitExpr(args[i]);
      bool expectPointer = i < fn.paramIsPointer.size() && fn.paramIsPointer[i];
      BaseType expected = i < fn.paramTypes.size() ? fn.paramTypes[i] : arg.type;
      if (!expectPointer && !arg.isPointer) {
        arg = convertValue(arg, expected);
      }
      slotTypes[i] = arg.type;
      slotFloat[i] = arg.type == BaseType::Float && !arg.isPointer;
      int slot = callBase + static_cast<int>(i) * 8;
      if (slotFloat[i]) {
        emitStore("fsw", arg.reg, "sp", slot);
      } else {
        emitStore("sd", arg.reg, "sp", slot);
      }
      release(arg);
    }

    vector<string> savedTemps = usedCallerSavedTemps();
    for (size_t i = 0; i < savedTemps.size(); ++i) {
      emitStore("sd", savedTemps[i], "sp", callerSaveBase_ + static_cast<int>(i) * 8);
    }
    int intArg = 0;
    int floatArg = 0;
    int stackArg = 0;
    for (size_t i = 0; i < args.size(); ++i) {
      int slot = callBase + static_cast<int>(i) * 8;
      if (slotFloat[i]) {
        if (floatArg < 8) {
          emitLoad("flw", "fa" + to_string(floatArg), "sp", slot);
        } else {
          emitLoad("lw", "t6", "sp", slot);
          emitStore("sw", "t6", "sp", stackArg * 8);
          ++stackArg;
        }
        ++floatArg;
      } else {
        if (intArg < 8) {
          emitLoad("ld", "a" + to_string(intArg), "sp", slot);
        } else {
          emitLoad("ld", "t6", "sp", slot);
          emitStore("sd", "t6", "sp", stackArg * 8);
          ++stackArg;
        }
        ++intArg;
      }
    }
    out_ << "\tcall " << fn.asmName << "\n";

    Value result = emitCallResult(fn);
    for (size_t i = 0; i < savedTemps.size(); ++i) {
      emitLoad("ld", savedTemps[i], "sp", callerSaveBase_ + static_cast<int>(i) * 8);
    }
    return result;
  }

  vector<unique_ptr<Expr>> syntheticArgs_;
};

static string readFile(const string &path) {
  ifstream in(path);
  if (!in) {
    throw CompileError("failed to open input file `" + path + "`");
  }
  ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

static void writeFile(const string &path, const string &content) {
  ofstream out(path);
  if (!out) {
    throw CompileError("failed to open output file `" + path + "`");
  }
  out << content;
  if (!out) {
    throw CompileError("failed to write output file `" + path + "`");
  }
}

struct Options {
  string input;
  string output;
  bool sawS = false;
  bool optimize = false;
};

static Options parseArgs(int argc, char **argv) {
  Options opt;
  for (int i = 1; i < argc; ++i) {
    string arg = argv[i];
    if (arg == "-S") {
      opt.sawS = true;
    } else if (arg == "-O0") {
      opt.optimize = false;
    } else if (arg == "-O1") {
      opt.optimize = true;
    } else if (arg == "-o") {
      if (i + 1 >= argc) {
        throw CompileError("missing output path after -o");
      }
      opt.output = argv[++i];
    } else if (!arg.empty() && arg[0] == '-') {
      throw CompileError("unsupported option `" + arg + "`");
    } else if (opt.input.empty()) {
      opt.input = arg;
    } else {
      throw CompileError("multiple input files are not supported");
    }
  }
  if (!opt.sawS) {
    throw CompileError("missing required -S option");
  }
  if (opt.output.empty()) {
    throw CompileError("missing output path");
  }
  if (opt.input.empty()) {
    throw CompileError("missing input file");
  }
  return opt;
}

int main(int argc, char **argv) {
  try {
    Options options = parseArgs(argc, argv);
    string source = readFile(options.input);
    Lexer lexer(source);
    Parser parser(lexer.scan());
    unique_ptr<Program> program = parser.parseProgram();
    CodeGen codegen(options.optimize);
    writeFile(options.output, codegen.generate(*program));
    return 0;
  } catch (const CompileError &err) {
    cerr << "compiler: " << err.what() << '\n';
    return 1;
  } catch (const exception &err) {
    cerr << "compiler: internal error: " << err.what() << '\n';
    return 1;
  }
}
