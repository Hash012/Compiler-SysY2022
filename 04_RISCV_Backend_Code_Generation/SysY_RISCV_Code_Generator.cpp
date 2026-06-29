#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cstring>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace std;

static const int TEMP_SLOTS = 512;

static string toStr(int v) { return to_string(v); }
static bool startsWith(const string &s, size_t pos, const string &p) { return s.compare(pos, p.size(), p) == 0; }
static uint32_t floatBits(float v) { uint32_t r; static_assert(sizeof(float) == 4); memcpy(&r, &v, 4); return r; }

enum class TokenKind {
    END, IDENTIFIER, INT_NUMBER, FLOAT_NUMBER, STRING,
    KW_CONST, KW_INT, KW_FLOAT, KW_VOID, KW_IF, KW_ELSE, KW_WHILE,
    KW_BREAK, KW_CONTINUE, KW_RETURN, KW_PRINTF,
    PLUS, MINUS, STAR, SLASH, PERCENT, ASSIGN, NOT, LT, GT, LE, GE,
    EQ, NE, AND_AND, OR_OR, LPAREN, RPAREN, LBRACKET, RBRACKET,
    LBRACE, RBRACE, SEMICOLON, COMMA
};

struct Token {
    TokenKind kind;
    string text;
    int line = 1;
    int intValue = 0;
    float floatValue = 0.0f;
};

class Lexer {
    string source;
    size_t pos = 0;
    int line = 1;
    unordered_map<string, TokenKind> keywords;

public:
    explicit Lexer(string src) : source(std::move(src)) {
        keywords = {{"const", TokenKind::KW_CONST}, {"int", TokenKind::KW_INT},
                    {"float", TokenKind::KW_FLOAT}, {"void", TokenKind::KW_VOID},
                    {"if", TokenKind::KW_IF}, {"else", TokenKind::KW_ELSE},
                    {"while", TokenKind::KW_WHILE}, {"break", TokenKind::KW_BREAK},
                    {"continue", TokenKind::KW_CONTINUE}, {"return", TokenKind::KW_RETURN},
                    {"printf", TokenKind::KW_PRINTF}};
    }

    vector<Token> tokenize() {
        vector<Token> tokens;
        while (true) {
            skipWhitespaceAndComments();
            if (pos >= source.size()) {
                tokens.push_back({TokenKind::END, "", line, 0, 0.0f});
                return tokens;
            }
            tokens.push_back(nextToken());
        }
    }

private:
    runtime_error error(const string &msg) const { return runtime_error(msg + " at line " + to_string(line)); }
    static bool isHexDigit(char c) { return isxdigit(static_cast<unsigned char>(c)); }

    bool match(const string &p) {
        if (!startsWith(source, pos, p)) return false;
        pos += p.size();
        return true;
    }

    void skipWhitespaceAndComments() {
        while (pos < source.size()) {
            char c = source[pos];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') {
                pos++;
            } else if (c == '\n') {
                line++;
                pos++;
            } else if (c == '/' && pos + 1 < source.size() && source[pos + 1] == '/') {
                pos += 2;
                while (pos < source.size() && source[pos] != '\n') pos++;
            } else if (c == '/' && pos + 1 < source.size() && source[pos + 1] == '*') {
                pos += 2;
                while (pos + 1 < source.size() && !(source[pos] == '*' && source[pos + 1] == '/')) {
                    if (source[pos] == '\n') line++;
                    pos++;
                }
                if (pos + 1 >= source.size()) throw error("unterminated block comment");
                pos += 2;
            } else {
                return;
            }
        }
    }

    Token nextToken() {
        char c = source[pos];
        if (isalpha(static_cast<unsigned char>(c)) || c == '_') return lexIdentifier();
        if (isdigit(static_cast<unsigned char>(c)) || (c == '.' && pos + 1 < source.size() && isdigit(static_cast<unsigned char>(source[pos + 1])))) return lexNumber();
        if (c == '"') return lexString();
        int tokenLine = line;
        if (match("&&")) return {TokenKind::AND_AND, "&&", tokenLine};
        if (match("||")) return {TokenKind::OR_OR, "||", tokenLine};
        if (match("==")) return {TokenKind::EQ, "==", tokenLine};
        if (match("!=")) return {TokenKind::NE, "!=", tokenLine};
        if (match("<=")) return {TokenKind::LE, "<=", tokenLine};
        if (match(">=")) return {TokenKind::GE, ">=", tokenLine};
        pos++;
        switch (c) {
            case '+': return {TokenKind::PLUS, "+", tokenLine};
            case '-': return {TokenKind::MINUS, "-", tokenLine};
            case '*': return {TokenKind::STAR, "*", tokenLine};
            case '/': return {TokenKind::SLASH, "/", tokenLine};
            case '%': return {TokenKind::PERCENT, "%", tokenLine};
            case '=': return {TokenKind::ASSIGN, "=", tokenLine};
            case '!': return {TokenKind::NOT, "!", tokenLine};
            case '<': return {TokenKind::LT, "<", tokenLine};
            case '>': return {TokenKind::GT, ">", tokenLine};
            case '(': return {TokenKind::LPAREN, "(", tokenLine};
            case ')': return {TokenKind::RPAREN, ")", tokenLine};
            case '[': return {TokenKind::LBRACKET, "[", tokenLine};
            case ']': return {TokenKind::RBRACKET, "]", tokenLine};
            case '{': return {TokenKind::LBRACE, "{", tokenLine};
            case '}': return {TokenKind::RBRACE, "}", tokenLine};
            case ';': return {TokenKind::SEMICOLON, ";", tokenLine};
            case ',': return {TokenKind::COMMA, ",", tokenLine};
            default: throw error(string("unexpected character '") + c + "'");
        }
    }

    Token lexIdentifier() {
        int tokenLine = line;
        size_t start = pos;
        while (pos < source.size()) {
            char c = source[pos];
            if (!isalnum(static_cast<unsigned char>(c)) && c != '_') break;
            pos++;
        }
        string text = source.substr(start, pos - start);
        auto it = keywords.find(text);
        if (it != keywords.end()) return {it->second, text, tokenLine};
        return {TokenKind::IDENTIFIER, text, tokenLine};
    }

    bool startsHexLiteral() const {
        return source[pos] == '0' && pos + 1 < source.size() && (source[pos + 1] == 'x' || source[pos + 1] == 'X');
    }

    static string normalizeFloatLiteral(const string &text) {
        if (!text.empty() && text[0] == '.') return "0" + text;
        if (text.size() >= 2 && text[0] == '+' && text[1] == '.') return "+0" + text.substr(1);
        if (text.size() >= 2 && text[0] == '-' && text[1] == '.') return "-0" + text.substr(1);
        return text;
    }

    Token lexNumber() {
        int tokenLine = line;
        size_t start = pos;
        if (startsHexLiteral()) return lexHexNumber(tokenLine, start);
        return lexDecimalNumber(tokenLine, start);
    }

    Token lexHexNumber(int tokenLine, size_t start) {
        pos += 2;
        while (pos < source.size() && isHexDigit(source[pos])) pos++;
        bool isFloat = false;
        if (pos < source.size() && source[pos] == '.') {
            isFloat = true;
            pos++;
            while (pos < source.size() && isHexDigit(source[pos])) pos++;
        }
        if (pos < source.size() && (source[pos] == 'p' || source[pos] == 'P')) {
            isFloat = true;
            pos++;
            if (pos < source.size() && (source[pos] == '+' || source[pos] == '-')) pos++;
            size_t expStart = pos;
            while (pos < source.size() && isdigit(static_cast<unsigned char>(source[pos]))) pos++;
            if (expStart == pos) throw error("invalid hexadecimal float literal");
        }
        string text = source.substr(start, pos - start);
        if (isFloat) return {TokenKind::FLOAT_NUMBER, text, tokenLine, 0, strtof(normalizeFloatLiteral(text).c_str(), nullptr)};
        unsigned long long value = strtoull(text.substr(2).c_str(), nullptr, 16);
        return {TokenKind::INT_NUMBER, text, tokenLine, static_cast<int>(value), 0.0f};
    }

    int parseOctal(const string &text) {
        long long value = 0;
        for (char c : text) {
            if (c < '0' || c > '7') throw error("invalid octal integer literal");
            value = value * 8 + (c - '0');
        }
        return static_cast<int>(value);
    }

    Token lexDecimalNumber(int tokenLine, size_t start) {
        bool isFloat = source[pos] == '.';
        if (source[pos] == '.') {
            pos++;
            while (pos < source.size() && isdigit(static_cast<unsigned char>(source[pos]))) pos++;
        } else {
            while (pos < source.size() && isdigit(static_cast<unsigned char>(source[pos]))) pos++;
        }
        if (pos < source.size() && source[pos] == '.') {
            isFloat = true;
            pos++;
            while (pos < source.size() && isdigit(static_cast<unsigned char>(source[pos]))) pos++;
        }
        if (pos < source.size() && (source[pos] == 'e' || source[pos] == 'E')) {
            isFloat = true;
            pos++;
            if (pos < source.size() && (source[pos] == '+' || source[pos] == '-')) pos++;
            size_t expStart = pos;
            while (pos < source.size() && isdigit(static_cast<unsigned char>(source[pos]))) pos++;
            if (expStart == pos) throw error("invalid float literal");
        }
        string text = source.substr(start, pos - start);
        if (isFloat) return {TokenKind::FLOAT_NUMBER, text, tokenLine, 0, strtof(normalizeFloatLiteral(text).c_str(), nullptr)};
        int value = text.size() > 1 && text[0] == '0' ? parseOctal(text) : static_cast<int>(strtoll(text.c_str(), nullptr, 10));
        return {TokenKind::INT_NUMBER, text, tokenLine, value, 0.0f};
    }

    Token lexString() {
        int tokenLine = line;
        pos++;
        string value;
        while (pos < source.size() && source[pos] != '"') {
            char c = source[pos++];
            if (c == '\\') {
                if (pos >= source.size()) throw error("invalid string literal");
                char e = source[pos++];
                if (e == 'n') value.push_back('\n');
                else throw error("unsupported escape sequence");
            } else {
                value.push_back(c);
            }
        }
        if (pos >= source.size() || source[pos] != '"') throw error("unterminated string literal");
        pos++;
        return {TokenKind::STRING, value, tokenLine};
    }
};

enum class UnaryOp { PLUS, MINUS, NOT };
enum class BinaryOp { MUL, DIV, MOD, ADD, SUB, LT, GT, LE, GE, EQ, NE, LAND, LOR };
enum class ExprKind { INT_NUMBER, FLOAT_NUMBER, LVAL, UNARY, BINARY, CALL };
enum class BaseType { INT, FLOAT, VOID };
enum class StmtKind { ASSIGN, EXPR, EMPTY, BLOCK, IF, WHILE, BREAK, CONTINUE, RETURN, PRINTF };
enum class ArgLocKind { INT_REG, FLOAT_REG, STACK };

struct Expr {
    ExprKind kind;
    int line;
    explicit Expr(ExprKind k, int l) : kind(k), line(l) {}
    virtual ~Expr() = default;
};
using ExprPtr = shared_ptr<Expr>;
struct IntNumberExpr : Expr { int value; IntNumberExpr(int v, int l) : Expr(ExprKind::INT_NUMBER, l), value(v) {} };
struct FloatNumberExpr : Expr { float value; FloatNumberExpr(float v, int l) : Expr(ExprKind::FLOAT_NUMBER, l), value(v) {} };
struct LValExpr : Expr { string name; vector<ExprPtr> indices; LValExpr(string n, int l) : Expr(ExprKind::LVAL, l), name(std::move(n)) {} };
struct UnaryExpr : Expr { UnaryOp op; ExprPtr operand; UnaryExpr(UnaryOp o, ExprPtr e, int l) : Expr(ExprKind::UNARY, l), op(o), operand(std::move(e)) {} };
struct BinaryExpr : Expr { BinaryOp op; ExprPtr lhs, rhs; BinaryExpr(BinaryOp o, ExprPtr a, ExprPtr b, int l) : Expr(ExprKind::BINARY, l), op(o), lhs(std::move(a)), rhs(std::move(b)) {} };
struct CallExpr : Expr { string callee; vector<ExprPtr> args; CallExpr(string c, int l) : Expr(ExprKind::CALL, l), callee(std::move(c)) {} };

struct InitVal {
    bool isExpr = false;
    ExprPtr expr;
    vector<shared_ptr<InitVal>> items;
};
struct InitEntry { int index; ExprPtr expr; };
struct VarDef { string name; vector<ExprPtr> dims; shared_ptr<InitVal> init; int stackOffset = -1; int objectSize = 0; int line = 0; };
struct Decl { bool isConst = false; BaseType baseType = BaseType::INT; vector<shared_ptr<VarDef>> defs; };
struct Param { string name; BaseType baseType = BaseType::INT; bool isArray = false; vector<ExprPtr> dims; int stackOffset = -1; int line = 0; };

struct Stmt { StmtKind kind; explicit Stmt(StmtKind k) : kind(k) {} virtual ~Stmt() = default; };
using StmtPtr = shared_ptr<Stmt>;
struct AssignStmt : Stmt { shared_ptr<LValExpr> target; ExprPtr value; AssignStmt(shared_ptr<LValExpr> t, ExprPtr v) : Stmt(StmtKind::ASSIGN), target(std::move(t)), value(std::move(v)) {} };
struct ExprStmt : Stmt { ExprPtr expr; explicit ExprStmt(ExprPtr e) : Stmt(StmtKind::EXPR), expr(std::move(e)) {} };
struct EmptyStmt : Stmt { EmptyStmt() : Stmt(StmtKind::EMPTY) {} };
struct BlockItem { shared_ptr<Decl> decl; StmtPtr stmt; };
struct BlockStmt : Stmt { vector<BlockItem> items; BlockStmt() : Stmt(StmtKind::BLOCK) {} };
struct IfStmt : Stmt { ExprPtr cond; StmtPtr thenStmt, elseStmt; IfStmt(ExprPtr c, StmtPtr t, StmtPtr e) : Stmt(StmtKind::IF), cond(std::move(c)), thenStmt(std::move(t)), elseStmt(std::move(e)) {} };
struct WhileStmt : Stmt { ExprPtr cond; StmtPtr body; WhileStmt(ExprPtr c, StmtPtr b) : Stmt(StmtKind::WHILE), cond(std::move(c)), body(std::move(b)) {} };
struct BreakStmt : Stmt { BreakStmt() : Stmt(StmtKind::BREAK) {} };
struct ContinueStmt : Stmt { ContinueStmt() : Stmt(StmtKind::CONTINUE) {} };
struct ReturnStmt : Stmt { ExprPtr expr; explicit ReturnStmt(ExprPtr e) : Stmt(StmtKind::RETURN), expr(std::move(e)) {} };
struct PrintfStmt : Stmt { string format; vector<ExprPtr> args; explicit PrintfStmt(string f) : Stmt(StmtKind::PRINTF), format(std::move(f)) {} };

struct FuncDef {
    BaseType returnType = BaseType::INT;
    string name;
    vector<Param> params;
    shared_ptr<BlockStmt> block;
    int line = 0, frameSize = 0, outgoingArgBytes = 0, tempBase = 0, argSaveBase = 0, localBase = 0;
    int returnSlotOffset = -1, maxCallArgs = 0, maxTempDepth = 0, tempSlots = TEMP_SLOTS;
};
struct Program { vector<shared_ptr<Decl>> globals; vector<shared_ptr<FuncDef>> functions; };

struct TypeInfo {
    BaseType base = BaseType::INT;
    bool isArrayParam = false;
    vector<int> dims;
};
struct FunctionInfo { BaseType returnType = BaseType::INT; vector<TypeInfo> params; };
struct Symbol {
    TypeInfo type;
    bool isConst = false, isGlobal = false, hasConstScalar = false, hasConstValues = false, hasConstFloatValues = false;
    string label;
    int stackOffset = -1, constScalar = 0;
    float constFloat = 0.0f;
    vector<int> constValues;
    vector<float> constFloatValues;
};
struct LValueResult { Symbol symbol; vector<int> remainingDims; };
struct ConstValue {
    BaseType type;
    int intValue;
    float floatValue;
    explicit ConstValue(int v) : type(BaseType::INT), intValue(v), floatValue(static_cast<float>(v)) {}
    explicit ConstValue(float v) : type(BaseType::FLOAT), intValue(static_cast<int>(v)), floatValue(v) {}
    int asInt() const { return type == BaseType::INT ? intValue : static_cast<int>(floatValue); }
    float asFloat() const { return type == BaseType::FLOAT ? floatValue : static_cast<float>(intValue); }
};
struct ArgLocation { ArgLocKind kind; int index; };

static int product(const vector<int> &dims, int start) {
    int result = 1;
    for (int i = start; i < static_cast<int>(dims.size()); i++) result *= dims[i];
    return result;
}
static bool allZero(const vector<int> &values) {
    for (int v : values) if (v != 0) return false;
    return true;
}
static bool allZero(const vector<float> &values) {
    for (float v : values) if (floatBits(v) != 0) return false;
    return true;
}
static vector<int> unflattenIndex(int linearIndex, const vector<int> &dims) {
    vector<int> indices;
    int value = linearIndex;
    for (int i = static_cast<int>(dims.size()) - 1; i >= 0; i--) {
        indices.insert(indices.begin(), value % dims[i]);
        value /= dims[i];
    }
    return indices;
}
static int alignUp(int value, int align) { return (value + align - 1) / align * align; }
static int trailingZeros(unsigned int v) { int n = 0; while (((v >> n) & 1u) == 0) n++; return n; }

class Parser {
    vector<Token> tokens;
    size_t pos = 0;

public:
    explicit Parser(vector<Token> t) : tokens(std::move(t)) {}
    Program parseProgram() {
        Program program;
        while (peek().kind != TokenKind::END) {
            if (peek().kind == TokenKind::KW_CONST || isVarDeclStart()) program.globals.push_back(parseDecl());
            else if (isFuncDefStart()) program.functions.push_back(parseFuncDef());
            else throw error("unexpected token");
        }
        expect(TokenKind::END);
        return program;
    }

private:
    const Token &peek(int off = 0) const { return tokens[min(pos + static_cast<size_t>(off), tokens.size() - 1)]; }
    bool match(TokenKind k) { if (peek().kind != k) return false; pos++; return true; }
    Token expect(TokenKind k) { Token t = peek(); if (t.kind != k) throw error("unexpected token"); pos++; return t; }
    runtime_error error(const string &msg) const { return runtime_error(msg + " at line " + to_string(peek().line)); }
    bool isTypeToken(TokenKind k) const { return k == TokenKind::KW_INT || k == TokenKind::KW_FLOAT || k == TokenKind::KW_VOID; }
    bool isVarDeclStart() const { return isTypeToken(peek().kind) && peek().kind != TokenKind::KW_VOID && peek(1).kind == TokenKind::IDENTIFIER && peek(2).kind != TokenKind::LPAREN; }
    bool isFuncDefStart() const { return isTypeToken(peek().kind) && peek(1).kind == TokenKind::IDENTIFIER && peek(2).kind == TokenKind::LPAREN; }

    BaseType parseBaseType(bool allowVoid) {
        if (match(TokenKind::KW_INT)) return BaseType::INT;
        if (match(TokenKind::KW_FLOAT)) return BaseType::FLOAT;
        if (allowVoid && match(TokenKind::KW_VOID)) return BaseType::VOID;
        throw error("expected type");
    }

    shared_ptr<Decl> parseDecl() {
        auto decl = make_shared<Decl>();
        decl->isConst = match(TokenKind::KW_CONST);
        decl->baseType = parseBaseType(false);
        decl->defs.push_back(parseVarDef());
        while (match(TokenKind::COMMA)) decl->defs.push_back(parseVarDef());
        expect(TokenKind::SEMICOLON);
        return decl;
    }

    shared_ptr<VarDef> parseVarDef() {
        Token ident = expect(TokenKind::IDENTIFIER);
        auto def = make_shared<VarDef>();
        def->name = ident.text;
        def->line = ident.line;
        while (match(TokenKind::LBRACKET)) {
            def->dims.push_back(parseConstExp());
            expect(TokenKind::RBRACKET);
        }
        if (match(TokenKind::ASSIGN)) def->init = parseInitVal();
        return def;
    }

    shared_ptr<InitVal> parseInitVal() {
        auto init = make_shared<InitVal>();
        if (!match(TokenKind::LBRACE)) {
            init->isExpr = true;
            init->expr = parseExp();
            return init;
        }
        if (!match(TokenKind::RBRACE)) {
            init->items.push_back(parseInitVal());
            while (match(TokenKind::COMMA)) init->items.push_back(parseInitVal());
            expect(TokenKind::RBRACE);
        }
        return init;
    }

    shared_ptr<FuncDef> parseFuncDef() {
        auto func = make_shared<FuncDef>();
        func->returnType = parseBaseType(true);
        Token name = expect(TokenKind::IDENTIFIER);
        func->name = name.text;
        func->line = name.line;
        expect(TokenKind::LPAREN);
        if (!match(TokenKind::RPAREN)) {
            func->params.push_back(parseFuncParam());
            while (match(TokenKind::COMMA)) func->params.push_back(parseFuncParam());
            expect(TokenKind::RPAREN);
        }
        func->block = parseBlock();
        return func;
    }

    Param parseFuncParam() {
        Param param;
        param.baseType = parseBaseType(false);
        Token name = expect(TokenKind::IDENTIFIER);
        param.name = name.text;
        param.line = name.line;
        if (match(TokenKind::LBRACKET)) {
            param.isArray = true;
            expect(TokenKind::RBRACKET);
            while (match(TokenKind::LBRACKET)) {
                param.dims.push_back(parseConstExp());
                expect(TokenKind::RBRACKET);
            }
        }
        return param;
    }

    shared_ptr<BlockStmt> parseBlock() {
        auto block = make_shared<BlockStmt>();
        expect(TokenKind::LBRACE);
        while (!match(TokenKind::RBRACE)) {
            BlockItem item;
            if (peek().kind == TokenKind::KW_CONST || isVarDeclStart()) item.decl = parseDecl();
            else item.stmt = parseStmt();
            block->items.push_back(item);
        }
        return block;
    }

    StmtPtr parseStmt() {
        if (match(TokenKind::SEMICOLON)) return make_shared<EmptyStmt>();
        if (peek().kind == TokenKind::LBRACE) return parseBlock();
        if (match(TokenKind::KW_IF)) {
            expect(TokenKind::LPAREN);
            ExprPtr cond = parseCond();
            expect(TokenKind::RPAREN);
            StmtPtr thenStmt = parseStmt();
            StmtPtr elseStmt;
            if (match(TokenKind::KW_ELSE)) elseStmt = parseStmt();
            return make_shared<IfStmt>(cond, thenStmt, elseStmt);
        }
        if (match(TokenKind::KW_WHILE)) {
            expect(TokenKind::LPAREN);
            ExprPtr cond = parseCond();
            expect(TokenKind::RPAREN);
            return make_shared<WhileStmt>(cond, parseStmt());
        }
        if (match(TokenKind::KW_BREAK)) { expect(TokenKind::SEMICOLON); return make_shared<BreakStmt>(); }
        if (match(TokenKind::KW_CONTINUE)) { expect(TokenKind::SEMICOLON); return make_shared<ContinueStmt>(); }
        if (match(TokenKind::KW_RETURN)) {
            if (match(TokenKind::SEMICOLON)) return make_shared<ReturnStmt>(nullptr);
            ExprPtr expr = parseExp();
            expect(TokenKind::SEMICOLON);
            return make_shared<ReturnStmt>(expr);
        }
        if (match(TokenKind::KW_PRINTF)) {
            expect(TokenKind::LPAREN);
            auto stmt = make_shared<PrintfStmt>(expect(TokenKind::STRING).text);
            while (match(TokenKind::COMMA)) stmt->args.push_back(parseExp());
            expect(TokenKind::RPAREN);
            expect(TokenKind::SEMICOLON);
            return stmt;
        }
        if (peek().kind == TokenKind::IDENTIFIER) {
            size_t saved = pos;
            auto lval = parseLVal();
            if (match(TokenKind::ASSIGN)) {
                ExprPtr value = parseExp();
                expect(TokenKind::SEMICOLON);
                return make_shared<AssignStmt>(lval, value);
            }
            pos = saved;
        }
        ExprPtr expr = parseExp();
        expect(TokenKind::SEMICOLON);
        return make_shared<ExprStmt>(expr);
    }

    ExprPtr parseExp() { return parseLOrExp(); }
    ExprPtr parseConstExp() { return parseLOrExp(); }
    ExprPtr parseCond() { return parseLOrExp(); }

    ExprPtr parsePrimaryExp() {
        if (match(TokenKind::LPAREN)) {
            ExprPtr expr = parseExp();
            expect(TokenKind::RPAREN);
            return expr;
        }
        if (peek().kind == TokenKind::INT_NUMBER) {
            Token n = expect(TokenKind::INT_NUMBER);
            return make_shared<IntNumberExpr>(n.intValue, n.line);
        }
        if (peek().kind == TokenKind::FLOAT_NUMBER) {
            Token n = expect(TokenKind::FLOAT_NUMBER);
            return make_shared<FloatNumberExpr>(n.floatValue, n.line);
        }
        return parseLVal();
    }

    shared_ptr<LValExpr> parseLVal() {
        Token ident = expect(TokenKind::IDENTIFIER);
        auto lval = make_shared<LValExpr>(ident.text, ident.line);
        while (match(TokenKind::LBRACKET)) {
            lval->indices.push_back(parseExp());
            expect(TokenKind::RBRACKET);
        }
        return lval;
    }

    ExprPtr parseUnaryExp() {
        if (match(TokenKind::PLUS)) { Token prev = tokens[pos - 1]; return make_shared<UnaryExpr>(UnaryOp::PLUS, parseUnaryExp(), prev.line); }
        if (match(TokenKind::MINUS)) { Token prev = tokens[pos - 1]; return make_shared<UnaryExpr>(UnaryOp::MINUS, parseUnaryExp(), prev.line); }
        if (match(TokenKind::NOT)) { Token prev = tokens[pos - 1]; return make_shared<UnaryExpr>(UnaryOp::NOT, parseUnaryExp(), prev.line); }
        if (peek().kind == TokenKind::IDENTIFIER && peek(1).kind == TokenKind::LPAREN) {
            Token ident = expect(TokenKind::IDENTIFIER);
            auto call = make_shared<CallExpr>(ident.text, ident.line);
            expect(TokenKind::LPAREN);
            if (!match(TokenKind::RPAREN)) {
                call->args.push_back(parseExp());
                while (match(TokenKind::COMMA)) call->args.push_back(parseExp());
                expect(TokenKind::RPAREN);
            }
            return call;
        }
        return parsePrimaryExp();
    }

    ExprPtr parseMulExp() {
        ExprPtr expr = parseUnaryExp();
        while (true) {
            BinaryOp op;
            if (match(TokenKind::STAR)) op = BinaryOp::MUL;
            else if (match(TokenKind::SLASH)) op = BinaryOp::DIV;
            else if (match(TokenKind::PERCENT)) op = BinaryOp::MOD;
            else break;
            expr = make_shared<BinaryExpr>(op, expr, parseUnaryExp(), expr->line);
        }
        return expr;
    }

    ExprPtr parseAddExp() {
        ExprPtr expr = parseMulExp();
        while (true) {
            BinaryOp op;
            if (match(TokenKind::PLUS)) op = BinaryOp::ADD;
            else if (match(TokenKind::MINUS)) op = BinaryOp::SUB;
            else break;
            expr = make_shared<BinaryExpr>(op, expr, parseMulExp(), expr->line);
        }
        return expr;
    }

    ExprPtr parseRelExp() {
        ExprPtr expr = parseAddExp();
        while (true) {
            BinaryOp op;
            if (match(TokenKind::LT)) op = BinaryOp::LT;
            else if (match(TokenKind::GT)) op = BinaryOp::GT;
            else if (match(TokenKind::LE)) op = BinaryOp::LE;
            else if (match(TokenKind::GE)) op = BinaryOp::GE;
            else break;
            expr = make_shared<BinaryExpr>(op, expr, parseAddExp(), expr->line);
        }
        return expr;
    }

    ExprPtr parseEqExp() {
        ExprPtr expr = parseRelExp();
        while (true) {
            BinaryOp op;
            if (match(TokenKind::EQ)) op = BinaryOp::EQ;
            else if (match(TokenKind::NE)) op = BinaryOp::NE;
            else break;
            expr = make_shared<BinaryExpr>(op, expr, parseRelExp(), expr->line);
        }
        return expr;
    }

    ExprPtr parseLAndExp() {
        ExprPtr expr = parseEqExp();
        while (match(TokenKind::AND_AND)) expr = make_shared<BinaryExpr>(BinaryOp::LAND, expr, parseEqExp(), expr->line);
        return expr;
    }

    ExprPtr parseLOrExp() {
        ExprPtr expr = parseLAndExp();
        while (match(TokenKind::OR_OR)) expr = make_shared<BinaryExpr>(BinaryOp::LOR, expr, parseLAndExp(), expr->line);
        return expr;
    }
};

struct FunctionContext {
    FuncDef &func;
    vector<string> lines;
    string exitLabel;
    vector<string> breakLabels, continueLabels;
    bool live = true;
    int labelCounter = 0, tempDepth = 0;

    explicit FunctionContext(FuncDef &f) : func(f) { exitLabel = newLabel("func_exit"); }
    string newLabel(const string &prefix) { return ".L_" + func.name + "_" + prefix + "_" + to_string(labelCounter++); }
    void emit(const string &line) { if (live) lines.push_back("    " + line); }
    void placeLabel(const string &label) { lines.push_back(label + ":"); live = true; }
    void jump(const string &label) { emit("j " + label); live = false; }
    int allocTemp() {
        if (tempDepth >= func.tempSlots) throw runtime_error("temporary expression stack overflow");
        int offset = func.tempBase + tempDepth * 8;
        tempDepth++;
        return offset;
    }
    void freeTemp() { tempDepth--; }
    void emitAdjustSp(int delta) {
        if (delta == 0) return;
        emit("li t6, " + to_string(abs(delta)));
        emit(delta < 0 ? "sub sp, sp, t6" : "add sp, sp, t6");
    }
    void emitAddressFromSp(const string &reg, int offset) {
        emit("li t6, " + to_string(offset));
        emit("add " + reg + ", sp, t6");
    }
    void emitAddressOfSymbol(const Symbol &symbol) {
        if (symbol.isGlobal) emit("la a0, " + symbol.label);
        else emitAddressFromSp("a0", symbol.stackOffset);
    }
    void store32(int offset, const string &reg) { emitAddressFromSp("t6", offset); emit("sw " + reg + ", 0(t6)"); }
    void store64(int offset, const string &reg) { emitAddressFromSp("t6", offset); emit("sd " + reg + ", 0(t6)"); }
    void storeFloatBits(int offset, const string &reg) { emitAddressFromSp("t6", offset); emit("sw " + reg + ", 0(t6)"); }
    void load64(const string &reg, int offset) { emitAddressFromSp("t6", offset); emit("ld " + reg + ", 0(t6)"); }
    void load32(const string &reg, int offset) { emitAddressFromSp("t6", offset); emit("lw " + reg + ", 0(t6)"); }
    void store64ToAbsolute(int offset, const string &reg) { emitAddressFromSp("t6", offset); emit("sd " + reg + ", 0(t6)"); }
    void load64FromAbsolute(const string &reg, int offset) { emitAddressFromSp("t6", offset); emit("ld " + reg + ", 0(t6)"); }
    void storeDefaultReturn(int offset, BaseType type) {
        emit("li a0, 0");
        if (type == BaseType::FLOAT) storeFloatBits(offset, "a0");
        else store64(offset, "a0");
    }
    void loadReturnValue(BaseType type, int offset) {
        if (type == BaseType::FLOAT) { load32("a0", offset); emit("fmv.w.x fa0, a0"); }
        else load64("a0", offset);
    }
};

class CallCounter {
public:
    int maxArgs = 0, maxTempDepth = 0;

    void visitBlock(const shared_ptr<BlockStmt> &block) {
        for (auto &item : block->items) {
            if (item.decl) {
                for (auto &def : item.decl->defs) {
                    if (def->init) visitInit(def->init);
                    for (auto &dim : def->dims) visitExpr(dim);
                }
            } else visitStmt(item.stmt);
        }
    }

private:
    void visitStmt(const StmtPtr &stmt) {
        if (auto s = dynamic_pointer_cast<AssignStmt>(stmt)) { visitExpr(s->value); visitExpr(s->target); }
        else if (auto s = dynamic_pointer_cast<ExprStmt>(stmt)) { if (s->expr) visitExpr(s->expr); }
        else if (auto s = dynamic_pointer_cast<BlockStmt>(stmt)) visitBlock(s);
        else if (auto s = dynamic_pointer_cast<IfStmt>(stmt)) { visitExpr(s->cond); visitStmt(s->thenStmt); if (s->elseStmt) visitStmt(s->elseStmt); }
        else if (auto s = dynamic_pointer_cast<WhileStmt>(stmt)) { visitExpr(s->cond); visitStmt(s->body); }
        else if (auto s = dynamic_pointer_cast<ReturnStmt>(stmt)) { if (s->expr) visitExpr(s->expr); }
        else if (auto s = dynamic_pointer_cast<PrintfStmt>(stmt)) { for (auto &arg : s->args) visitExpr(arg); }
    }
    void visitInit(const shared_ptr<InitVal> &init) {
        if (init->isExpr) visitExpr(init->expr);
        else for (auto &item : init->items) visitInit(item);
    }
    void visitExpr(const ExprPtr &expr) {
        maxTempDepth = max(maxTempDepth, estimateTempDepth(expr));
        if (!expr) return;
        if (auto e = dynamic_pointer_cast<LValExpr>(expr)) for (auto &idx : e->indices) visitExpr(idx);
        else if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) visitExpr(e->operand);
        else if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) { visitExpr(e->lhs); visitExpr(e->rhs); }
        else if (auto e = dynamic_pointer_cast<CallExpr>(expr)) { maxArgs = max(maxArgs, static_cast<int>(e->args.size())); for (auto &arg : e->args) visitExpr(arg); }
    }
    int estimateTempDepth(const ExprPtr &expr) {
        if (!expr) return 0;
        if (dynamic_pointer_cast<IntNumberExpr>(expr) || dynamic_pointer_cast<FloatNumberExpr>(expr)) return 0;
        if (auto e = dynamic_pointer_cast<LValExpr>(expr)) {
            int depth = 1;
            for (auto &idx : e->indices) depth = max(depth, 1 + estimateTempDepth(idx));
            return depth;
        }
        if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) return estimateTempDepth(e->operand);
        if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) {
            if (e->op == BinaryOp::LAND || e->op == BinaryOp::LOR) return estimateTempDepth(e->lhs) + estimateTempDepth(e->rhs);
            return max(1 + estimateTempDepth(e->rhs), estimateTempDepth(e->lhs));
        }
        if (auto e = dynamic_pointer_cast<CallExpr>(expr)) {
            int depth = static_cast<int>(e->args.size());
            for (int i = 0; i < static_cast<int>(e->args.size()); i++) depth = max(depth, i + estimateTempDepth(e->args[i]));
            return depth;
        }
        return 0;
    }
};

class CodeGenerator;

class FramePlanner {
    FuncDef &func;
    unordered_map<string, Symbol> globalScope;
    vector<unordered_map<string, Symbol>> scopes;
    int cursor;

public:
    FramePlanner(FuncDef &f, const unordered_map<string, Symbol> &global) : func(f), globalScope(global), cursor(f.localBase) { scopes.push_back(globalScope); }
    void layout();

private:
    void enterScope() { scopes.push_back({}); }
    void exitScope() { scopes.pop_back(); }
    Symbol *lookup(const string &name) {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) return &found->second;
        }
        auto g = globalScope.find(name);
        if (g != globalScope.end()) return &g->second;
        throw runtime_error("undefined symbol: " + name);
    }
    int alloc(int size, int align) { cursor = alignUp(cursor, align); int offset = cursor; cursor += size; return offset; }
    ConstValue evalConstValue(const ExprPtr &expr);
    int evalConstExpr(const ExprPtr &expr) { return evalConstValue(expr).asInt(); }
    bool isZero(const ConstValue &v) { return v.type == BaseType::FLOAT ? v.asFloat() == 0.0f : v.asInt() == 0; }
    void flattenRuntimeInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<ExprPtr> &flat);
    void flattenInitRec(const shared_ptr<InitVal> &init, const vector<int> &dims, int level, int begin, int end, int &cursorRef, vector<ExprPtr> &flat);
    void flattenConstInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<int> &values);
    void flattenConstFloatInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<float> &values);
    void layoutBlock(const shared_ptr<BlockStmt> &block, bool createScope);
    void layoutStmt(const StmtPtr &stmt);
    void layoutDecl(const shared_ptr<Decl> &decl);
};

class CodeGenerator {
    Program program;
    unordered_map<string, FunctionInfo> functionTable;
    vector<unordered_map<string, Symbol>> scopes;
    vector<string> dataLines, bssLines, textLines;
    LValueResult lastLValue;

public:
    explicit CodeGenerator(Program p) : program(std::move(p)) {
        scopes.push_back({});
        installBuiltins();
        collectGlobalSymbols();
        collectFunctionInfo();
    }
    string generate() {
        emitGlobals();
        for (auto &function : program.functions) {
            planFrame(*function);
            emitFunction(*function);
        }
        ostringstream out;
        out << "    .option pic\n";
        if (!dataLines.empty()) { out << "    .data\n"; for (auto &l : dataLines) out << l << '\n'; }
        if (!bssLines.empty()) { out << "    .bss\n"; for (auto &l : bssLines) out << l << '\n'; }
        out << "    .text\n";
        for (auto &l : textLines) out << l << '\n';
        return out.str();
    }

private:
    void enterScope() { scopes.push_back({}); }
    void exitScope() { scopes.pop_back(); }
    Symbol *lookupSymbol(const string &name) {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) return &found->second;
        }
        throw runtime_error("undefined symbol: " + name);
    }
    TypeInfo scalarType(BaseType base = BaseType::INT) { TypeInfo t; t.base = base; return t; }
    TypeInfo arrayParamType(BaseType base = BaseType::INT) { TypeInfo t; t.base = base; t.isArrayParam = true; return t; }
    void builtin(const string &name, BaseType ret, initializer_list<TypeInfo> params = {}) {
        FunctionInfo info; info.returnType = ret; info.params.assign(params.begin(), params.end()); functionTable[name] = info;
    }
    void installBuiltins() {
        builtin("getint", BaseType::INT); builtin("getch", BaseType::INT); builtin("getarray", BaseType::INT, {arrayParamType()});
        builtin("getfloat", BaseType::FLOAT); builtin("getfarray", BaseType::INT, {arrayParamType(BaseType::FLOAT)});
        builtin("putint", BaseType::VOID, {scalarType()}); builtin("putch", BaseType::VOID, {scalarType()});
        builtin("putarray", BaseType::VOID, {scalarType(), arrayParamType()}); builtin("putfloat", BaseType::VOID, {scalarType(BaseType::FLOAT)});
        builtin("putfarray", BaseType::VOID, {scalarType(), arrayParamType(BaseType::FLOAT)});
        builtin("_sysy_starttime", BaseType::VOID, {scalarType()}); builtin("_sysy_stoptime", BaseType::VOID, {scalarType()});
        builtin("starttime", BaseType::VOID); builtin("stoptime", BaseType::VOID);
    }
    bool isBuiltinName(const string &name) {
        static const vector<string> names = {"getint","getch","getarray","getfloat","getfarray","putint","putch","putarray","putfloat","putfarray","_sysy_starttime","_sysy_stoptime","starttime","stoptime"};
        return find(names.begin(), names.end(), name) != names.end();
    }
    TypeInfo makeParamType(const Param &param) {
        TypeInfo type; type.base = param.baseType; type.isArrayParam = param.isArray;
        for (auto &dim : param.dims) type.dims.push_back(evalConstExpr(dim));
        return type;
    }
    FunctionInfo buildFunctionInfo(FuncDef &func) {
        FunctionInfo info; info.returnType = func.returnType;
        for (auto &param : func.params) info.params.push_back(makeParamType(param));
        return info;
    }
    void collectFunctionInfo() {
        for (auto &func : program.functions) {
            if (functionTable.count(func->name) && !isBuiltinName(func->name)) throw runtime_error("duplicate function: " + func->name);
            if (isBuiltinName(func->name)) throw runtime_error("redefinition of builtin: " + func->name);
            functionTable[func->name] = buildFunctionInfo(*func);
        }
    }
    void collectGlobalSymbols();
    void emitGlobals() { for (auto &decl : program.globals) emitGlobalDecl(decl); }
    void emitGlobalDecl(const shared_ptr<Decl> &decl);
    void planFrame(FuncDef &func) {
        CallCounter counter; counter.visitBlock(func.block);
        func.maxCallArgs = counter.maxArgs;
        func.maxTempDepth = counter.maxTempDepth;
        func.tempSlots = max(TEMP_SLOTS, func.maxTempDepth + 16);
        func.outgoingArgBytes = max(0, func.maxCallArgs - 8) * 8;
        func.tempBase = func.outgoingArgBytes;
        func.argSaveBase = func.tempBase + func.tempSlots * 8;
        func.localBase = func.argSaveBase + func.maxCallArgs * 8;
        FramePlanner planner(func, scopes.front());
        planner.layout();
    }
    void emitFunction(FuncDef &func);
    vector<ArgLocation> computeArgLocations(const vector<TypeInfo> &params);
    vector<ArgLocation> computeArgLocations(const vector<Param> &params) { vector<TypeInfo> types; for (auto &p : params) types.push_back(makeParamType(p)); return computeArgLocations(types); }
    void loadIncomingAddress(FunctionContext &ctx, const ArgLocation &loc, const string &target);
    void loadIncomingFloatBits(FunctionContext &ctx, const ArgLocation &loc, const string &target);
    void loadIncomingInt(FunctionContext &ctx, const ArgLocation &loc, const string &target);
    void moveIncomingParam(FunctionContext &ctx, const ArgLocation &loc, const Symbol &symbol);
    void emitBlock(FunctionContext &ctx, const shared_ptr<BlockStmt> &block, bool createScope);
    void emitLocalDecl(FunctionContext &ctx, const shared_ptr<Decl> &decl);
    void emitZeroLocalArray(FunctionContext &ctx, const Symbol &symbol, int totalElements);
    vector<InitEntry> flattenRuntimeInitEntries(const shared_ptr<InitVal> &init, const vector<int> &dims);
    void flattenInitEntryRec(const shared_ptr<InitVal> &init, const vector<int> &dims, int level, int begin, int end, int &cursor, vector<InitEntry> &entries);
    void emitStmt(FunctionContext &ctx, const StmtPtr &stmt);
    void emitPrintf(FunctionContext &ctx, const shared_ptr<PrintfStmt> &stmt);
    void genExpr(FunctionContext &ctx, const ExprPtr &expr);
    void genCall(FunctionContext &ctx, const shared_ptr<CallExpr> &call);
    void emitFloatBinary(FunctionContext &ctx, BinaryOp op, BaseType lhsType, BaseType rhsType);
    void coerceValueInA0(FunctionContext &ctx, BaseType from, BaseType to);
    void genArrayArgument(FunctionContext &ctx, const ExprPtr &expr);
    void genCond(FunctionContext &ctx, const ExprPtr &expr, const string &trueLabel, const string &falseLabel);
    void genLValueAddress(FunctionContext &ctx, const shared_ptr<LValExpr> &lVal);
    void genAddressOfIndexedLocal(FunctionContext &ctx, const Symbol &symbol, const vector<int> &indices);
    void emitMulImm(FunctionContext &ctx, int imm);
    BaseType exprType(const ExprPtr &expr);
    ConstValue evalConstInitValue(const shared_ptr<InitVal> &init);
    int evalConstInitScalar(const shared_ptr<InitVal> &init) { return evalConstInitValue(init).asInt(); }
    float evalConstInitFloat(const shared_ptr<InitVal> &init) { return evalConstInitValue(init).asFloat(); }
    void flattenConstInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<int> &values);
    void flattenConstFloatInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<float> &values);
    void flattenRuntimeInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<ExprPtr> &flat);
    void flattenInitRec(const shared_ptr<InitVal> &init, const vector<int> &dims, int level, int begin, int end, int &cursor, vector<ExprPtr> &flat);
    int evalConstExpr(const ExprPtr &expr) { return evalConstValue(expr).asInt(); }
    ConstValue evalConstValue(const ExprPtr &expr);
    bool isZero(const ConstValue &v) { return v.type == BaseType::FLOAT ? v.asFloat() == 0.0f : v.asInt() == 0; }
};

static string baseName(BaseType t) { return t == BaseType::INT ? "INT" : (t == BaseType::FLOAT ? "FLOAT" : "VOID"); }

ConstValue CodeGenerator::evalConstValue(const ExprPtr &expr) {
    if (auto e = dynamic_pointer_cast<IntNumberExpr>(expr)) return ConstValue(e->value);
    if (auto e = dynamic_pointer_cast<FloatNumberExpr>(expr)) return ConstValue(e->value);
    if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) {
        ConstValue v = evalConstValue(e->operand);
        switch (e->op) {
            case UnaryOp::PLUS: return v;
            case UnaryOp::MINUS: return v.type == BaseType::FLOAT ? ConstValue(-v.asFloat()) : ConstValue(-v.asInt());
            case UnaryOp::NOT: return ConstValue(isZero(v) ? 1 : 0);
        }
    }
    if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) {
        ConstValue lhs = evalConstValue(e->lhs), rhs = evalConstValue(e->rhs);
        bool useFloat = lhs.type == BaseType::FLOAT || rhs.type == BaseType::FLOAT;
        switch (e->op) {
            case BinaryOp::MUL: return useFloat ? ConstValue(lhs.asFloat() * rhs.asFloat()) : ConstValue(lhs.asInt() * rhs.asInt());
            case BinaryOp::DIV: return useFloat ? ConstValue(lhs.asFloat() / rhs.asFloat()) : ConstValue(lhs.asInt() / rhs.asInt());
            case BinaryOp::MOD: return ConstValue(lhs.asInt() % rhs.asInt());
            case BinaryOp::ADD: return useFloat ? ConstValue(lhs.asFloat() + rhs.asFloat()) : ConstValue(lhs.asInt() + rhs.asInt());
            case BinaryOp::SUB: return useFloat ? ConstValue(lhs.asFloat() - rhs.asFloat()) : ConstValue(lhs.asInt() - rhs.asInt());
            case BinaryOp::LT: return ConstValue(useFloat ? (lhs.asFloat() < rhs.asFloat() ? 1 : 0) : (lhs.asInt() < rhs.asInt() ? 1 : 0));
            case BinaryOp::GT: return ConstValue(useFloat ? (lhs.asFloat() > rhs.asFloat() ? 1 : 0) : (lhs.asInt() > rhs.asInt() ? 1 : 0));
            case BinaryOp::LE: return ConstValue(useFloat ? (lhs.asFloat() <= rhs.asFloat() ? 1 : 0) : (lhs.asInt() <= rhs.asInt() ? 1 : 0));
            case BinaryOp::GE: return ConstValue(useFloat ? (lhs.asFloat() >= rhs.asFloat() ? 1 : 0) : (lhs.asInt() >= rhs.asInt() ? 1 : 0));
            case BinaryOp::EQ: return ConstValue(useFloat ? (lhs.asFloat() == rhs.asFloat() ? 1 : 0) : (lhs.asInt() == rhs.asInt() ? 1 : 0));
            case BinaryOp::NE: return ConstValue(useFloat ? (lhs.asFloat() != rhs.asFloat() ? 1 : 0) : (lhs.asInt() != rhs.asInt() ? 1 : 0));
            case BinaryOp::LAND: return ConstValue((!isZero(lhs) && !isZero(rhs)) ? 1 : 0);
            case BinaryOp::LOR: return ConstValue((!isZero(lhs) || !isZero(rhs)) ? 1 : 0);
        }
    }
    if (auto e = dynamic_pointer_cast<LValExpr>(expr)) {
        Symbol *symbol = lookupSymbol(e->name);
        if (symbol->type.dims.empty()) {
            if (!symbol->hasConstScalar) throw runtime_error("non-constant scalar: " + e->name);
            return symbol->type.base == BaseType::FLOAT ? ConstValue(symbol->constFloat) : ConstValue(symbol->constScalar);
        }
        if (symbol->type.base == BaseType::FLOAT ? !symbol->hasConstFloatValues : !symbol->hasConstValues) throw runtime_error("non-constant array: " + e->name);
        int flatIndex = 0;
        for (int i = 0; i < static_cast<int>(e->indices.size()); i++) flatIndex = flatIndex * symbol->type.dims[i] + evalConstExpr(e->indices[i]);
        return symbol->type.base == BaseType::FLOAT ? ConstValue(symbol->constFloatValues[flatIndex]) : ConstValue(symbol->constValues[flatIndex]);
    }
    throw runtime_error("unhandled constant expression");
}

void CodeGenerator::flattenRuntimeInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<ExprPtr> &flat) {
    if (dims.empty()) {
        if (!init->isExpr || !init->expr) throw runtime_error("invalid scalar initializer");
        flat[0] = init->expr;
        return;
    }
    int cursor = 0;
    flattenInitRec(init, dims, 0, 0, product(dims, 0), cursor, flat);
}

void CodeGenerator::flattenInitRec(const shared_ptr<InitVal> &init, const vector<int> &dims, int level, int begin, int end, int &cursor, vector<ExprPtr> &flat) {
    if (init->isExpr) {
        if (cursor < end) flat[cursor++] = init->expr;
        return;
    }
    int blockSize = level + 1 < static_cast<int>(dims.size()) ? product(dims, level + 1) : 1;
    int local = cursor;
    for (auto &child : init->items) {
        if (local >= end) break;
        if (child->isExpr) {
            flat[local++] = child->expr;
            continue;
        }
        if (level + 1 >= static_cast<int>(dims.size())) {
            int nested = local;
            flattenInitRec(child, dims, level + 1, local, end, nested, flat);
            local = nested;
            continue;
        }
        int aligned = begin + ((local - begin + blockSize - 1) / blockSize) * blockSize;
        if (aligned >= end) break;
        int nested = aligned;
        flattenInitRec(child, dims, level + 1, aligned, min(aligned + blockSize, end), nested, flat);
        local = aligned + blockSize;
    }
    cursor = local;
}

void CodeGenerator::flattenConstInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<int> &values) {
    vector<ExprPtr> flat(values.size());
    flattenRuntimeInit(init, dims, flat);
    for (size_t i = 0; i < flat.size(); i++) if (flat[i]) values[i] = evalConstValue(flat[i]).asInt();
}

void CodeGenerator::flattenConstFloatInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<float> &values) {
    vector<ExprPtr> flat(values.size());
    flattenRuntimeInit(init, dims, flat);
    for (size_t i = 0; i < flat.size(); i++) if (flat[i]) values[i] = evalConstValue(flat[i]).asFloat();
}

ConstValue CodeGenerator::evalConstInitValue(const shared_ptr<InitVal> &init) {
    if (!init->isExpr || !init->expr) throw runtime_error("expected scalar constant initializer");
    return evalConstValue(init->expr);
}

void CodeGenerator::collectGlobalSymbols() {
    for (auto &decl : program.globals) {
        for (auto &def : decl->defs) {
            if (scopes.back().count(def->name)) throw runtime_error("duplicate global symbol: " + def->name);
            vector<int> dims;
            for (auto &dim : def->dims) dims.push_back(evalConstExpr(dim));
            Symbol symbol;
            symbol.type.base = decl->baseType;
            symbol.type.dims = dims;
            symbol.isConst = decl->isConst;
            symbol.isGlobal = true;
            symbol.label = def->name;
            if (dims.empty() && decl->isConst && def->init) {
                symbol.hasConstScalar = true;
                if (decl->baseType == BaseType::FLOAT) symbol.constFloat = evalConstInitFloat(def->init);
                else symbol.constScalar = evalConstInitScalar(def->init);
            } else if (!dims.empty() && decl->isConst && def->init) {
                if (decl->baseType == BaseType::FLOAT) {
                    symbol.constFloatValues.assign(product(dims, 0), 0.0f);
                    symbol.hasConstFloatValues = true;
                    flattenConstFloatInit(def->init, dims, symbol.constFloatValues);
                } else {
                    symbol.constValues.assign(product(dims, 0), 0);
                    symbol.hasConstValues = true;
                    flattenConstInit(def->init, dims, symbol.constValues);
                }
            }
            scopes.back()[def->name] = symbol;
        }
    }
}

void CodeGenerator::emitGlobalDecl(const shared_ptr<Decl> &decl) {
    for (auto &def : decl->defs) {
        vector<int> dims;
        for (auto &dim : def->dims) dims.push_back(evalConstExpr(dim));
        Symbol symbol;
        symbol.type.base = decl->baseType;
        symbol.type.dims = dims;
        symbol.isConst = decl->isConst;
        symbol.isGlobal = true;
        symbol.label = def->name;
        if (dims.empty()) {
            if (decl->baseType == BaseType::FLOAT) {
                float value = def->init ? evalConstInitFloat(def->init) : 0.0f;
                if (decl->isConst) { symbol.hasConstScalar = true; symbol.constFloat = value; }
                int bits = static_cast<int>(floatBits(value));
                if (bits == 0) { bssLines.push_back("    .globl " + def->name); bssLines.push_back(def->name + ":"); bssLines.push_back("    .zero 4"); }
                else { dataLines.push_back("    .globl " + def->name); dataLines.push_back("    .align 2"); dataLines.push_back(def->name + ":"); dataLines.push_back("    .word " + toStr(bits)); }
            } else {
                int value = def->init ? evalConstInitScalar(def->init) : 0;
                if (decl->isConst) { symbol.hasConstScalar = true; symbol.constScalar = value; }
                if (value == 0) { bssLines.push_back("    .globl " + def->name); bssLines.push_back(def->name + ":"); bssLines.push_back("    .zero 4"); }
                else { dataLines.push_back("    .globl " + def->name); dataLines.push_back("    .align 2"); dataLines.push_back(def->name + ":"); dataLines.push_back("    .word " + toStr(value)); }
            }
        } else {
            int total = product(dims, 0);
            if (decl->baseType == BaseType::FLOAT) {
                vector<float> values(total, 0.0f);
                if (def->init) flattenConstFloatInit(def->init, dims, values);
                if (decl->isConst) { symbol.constFloatValues = values; symbol.hasConstFloatValues = true; }
                if (allZero(values)) { bssLines.push_back("    .globl " + def->name); bssLines.push_back("    .align 2"); bssLines.push_back(def->name + ":"); bssLines.push_back("    .zero " + toStr(total * 4)); }
                else { dataLines.push_back("    .globl " + def->name); dataLines.push_back("    .align 2"); dataLines.push_back(def->name + ":"); for (float v : values) dataLines.push_back("    .word " + toStr(static_cast<int>(floatBits(v)))); }
            } else {
                vector<int> values(total, 0);
                if (def->init) flattenConstInit(def->init, dims, values);
                if (decl->isConst) { symbol.constValues = values; symbol.hasConstValues = true; }
                if (allZero(values)) { bssLines.push_back("    .globl " + def->name); bssLines.push_back("    .align 2"); bssLines.push_back(def->name + ":"); bssLines.push_back("    .zero " + toStr(total * 4)); }
                else { dataLines.push_back("    .globl " + def->name); dataLines.push_back("    .align 2"); dataLines.push_back(def->name + ":"); for (int v : values) dataLines.push_back("    .word " + toStr(v)); }
            }
        }
        scopes.back()[def->name] = symbol;
    }
}

vector<ArgLocation> CodeGenerator::computeArgLocations(const vector<TypeInfo> &params) {
    vector<ArgLocation> locations;
    int intReg = 0, floatReg = 0, stack = 0;
    for (auto type : params) {
        if (!type.isArrayParam && type.base == BaseType::FLOAT && floatReg < 8) locations.push_back({ArgLocKind::FLOAT_REG, floatReg++});
        else if (intReg < 8) locations.push_back({ArgLocKind::INT_REG, intReg++});
        else locations.push_back({ArgLocKind::STACK, stack++});
    }
    return locations;
}

void CodeGenerator::loadIncomingAddress(FunctionContext &ctx, const ArgLocation &loc, const string &target) {
    if (loc.kind == ArgLocKind::INT_REG) ctx.emit("mv " + target + ", a" + toStr(loc.index));
    else if (loc.kind == ArgLocKind::STACK) ctx.load64FromAbsolute(target, ctx.func.frameSize + loc.index * 8);
    else throw runtime_error("array parameter cannot arrive in float register");
}

void CodeGenerator::loadIncomingFloatBits(FunctionContext &ctx, const ArgLocation &loc, const string &target) {
    if (loc.kind == ArgLocKind::FLOAT_REG) ctx.emit("fmv.x.w " + target + ", fa" + toStr(loc.index));
    else if (loc.kind == ArgLocKind::INT_REG) ctx.emit("mv " + target + ", a" + toStr(loc.index));
    else if (loc.kind == ArgLocKind::STACK) ctx.load64FromAbsolute(target, ctx.func.frameSize + loc.index * 8);
    else throw runtime_error("bad float arg location");
}

void CodeGenerator::loadIncomingInt(FunctionContext &ctx, const ArgLocation &loc, const string &target) {
    if (loc.kind == ArgLocKind::INT_REG) ctx.emit("mv " + target + ", a" + toStr(loc.index));
    else if (loc.kind == ArgLocKind::STACK) ctx.load64FromAbsolute(target, ctx.func.frameSize + loc.index * 8);
    else throw runtime_error("int parameter cannot arrive in float register");
}

void CodeGenerator::moveIncomingParam(FunctionContext &ctx, const ArgLocation &loc, const Symbol &symbol) {
    if (symbol.type.isArrayParam) { loadIncomingAddress(ctx, loc, "t0"); ctx.store64(symbol.stackOffset, "t0"); }
    else if (symbol.type.base == BaseType::FLOAT) { loadIncomingFloatBits(ctx, loc, "t0"); ctx.store32(symbol.stackOffset, "t0"); }
    else { loadIncomingInt(ctx, loc, "t0"); ctx.store32(symbol.stackOffset, "t0"); }
}

void CodeGenerator::emitFunction(FuncDef &func) {
    FunctionContext ctx(func);
    textLines.push_back("    .globl " + func.name);
    textLines.push_back(func.name + ":");
    ctx.emitAdjustSp(-func.frameSize);
    ctx.store64ToAbsolute(func.frameSize - 8, "ra");
    enterScope();
    vector<ArgLocation> incoming = computeArgLocations(func.params);
    for (int i = 0; i < static_cast<int>(func.params.size()); i++) {
        Param &param = func.params[i];
        Symbol symbol;
        symbol.type = makeParamType(param);
        symbol.isGlobal = false;
        symbol.stackOffset = param.stackOffset;
        scopes.back()[param.name] = symbol;
        moveIncomingParam(ctx, incoming[i], symbol);
    }
    if (func.returnType != BaseType::VOID) ctx.storeDefaultReturn(func.returnSlotOffset, func.returnType);
    emitBlock(ctx, func.block, true);
    exitScope();
    ctx.placeLabel(ctx.exitLabel);
    if (func.returnType != BaseType::VOID) ctx.loadReturnValue(func.returnType, func.returnSlotOffset);
    ctx.load64FromAbsolute("ra", func.frameSize - 8);
    ctx.emitAdjustSp(func.frameSize);
    ctx.emit("ret");
    textLines.insert(textLines.end(), ctx.lines.begin(), ctx.lines.end());
    textLines.push_back("");
}

void CodeGenerator::emitBlock(FunctionContext &ctx, const shared_ptr<BlockStmt> &block, bool createScope) {
    if (createScope) enterScope();
    for (auto &item : block->items) {
        if (item.decl) emitLocalDecl(ctx, item.decl);
        else if (ctx.live) emitStmt(ctx, item.stmt);
    }
    if (createScope) exitScope();
}

void CodeGenerator::emitLocalDecl(FunctionContext &ctx, const shared_ptr<Decl> &decl) {
    for (auto &def : decl->defs) {
        vector<int> dims;
        for (auto &dim : def->dims) dims.push_back(evalConstExpr(dim));
        Symbol symbol;
        symbol.type.base = decl->baseType;
        symbol.type.dims = dims;
        symbol.isConst = decl->isConst;
        symbol.isGlobal = false;
        symbol.stackOffset = def->stackOffset;
        if (decl->isConst && dims.empty() && def->init) {
            symbol.hasConstScalar = true;
            if (decl->baseType == BaseType::FLOAT) symbol.constFloat = evalConstInitFloat(def->init);
            else symbol.constScalar = evalConstInitScalar(def->init);
        }
        if (decl->isConst && !dims.empty() && def->init) {
            if (decl->baseType == BaseType::FLOAT) {
                symbol.constFloatValues.assign(product(dims, 0), 0.0f);
                symbol.hasConstFloatValues = true;
                flattenConstFloatInit(def->init, dims, symbol.constFloatValues);
            } else {
                symbol.constValues.assign(product(dims, 0), 0);
                symbol.hasConstValues = true;
                flattenConstInit(def->init, dims, symbol.constValues);
            }
        }
        if (dims.empty()) {
            if (def->init) {
                genExpr(ctx, def->init->expr);
                coerceValueInA0(ctx, exprType(def->init->expr), symbol.type.base);
                if (symbol.type.base == BaseType::FLOAT) ctx.storeFloatBits(symbol.stackOffset, "a0");
                else ctx.store32(symbol.stackOffset, "a0");
            }
        } else if (def->init) {
            int total = product(dims, 0);
            emitZeroLocalArray(ctx, symbol, total);
            vector<InitEntry> flat = flattenRuntimeInitEntries(def->init, dims);
            for (auto &entry : flat) {
                genAddressOfIndexedLocal(ctx, symbol, unflattenIndex(entry.index, dims));
                int temp = ctx.allocTemp();
                ctx.store64(temp, "a0");
                genExpr(ctx, entry.expr);
                coerceValueInA0(ctx, exprType(entry.expr), symbol.type.base);
                ctx.emit("mv t0, a0");
                ctx.load64("a0", temp);
                ctx.emit("sw t0, 0(a0)");
                ctx.freeTemp();
            }
        }
        scopes.back()[def->name] = symbol;
    }
}

void CodeGenerator::emitZeroLocalArray(FunctionContext &ctx, const Symbol &symbol, int totalElements) {
    string loopLabel = ctx.newLabel("zero_array");
    string doneLabel = ctx.newLabel("zero_array_done");
    ctx.emitAddressFromSp("t0", symbol.stackOffset);
    ctx.emit("li t1, " + toStr(totalElements * 4));
    ctx.emit("add t1, t0, t1");
    ctx.placeLabel(loopLabel);
    ctx.emit("bgeu t0, t1, " + doneLabel);
    ctx.emit("sw zero, 0(t0)");
    ctx.emit("addi t0, t0, 4");
    ctx.emit("j " + loopLabel);
    ctx.placeLabel(doneLabel);
}

vector<InitEntry> CodeGenerator::flattenRuntimeInitEntries(const shared_ptr<InitVal> &init, const vector<int> &dims) {
    vector<InitEntry> entries;
    if (dims.empty()) {
        if (!init->isExpr || !init->expr) throw runtime_error("invalid scalar initializer");
        entries.push_back({0, init->expr});
        return entries;
    }
    int cursor = 0;
    flattenInitEntryRec(init, dims, 0, 0, product(dims, 0), cursor, entries);
    return entries;
}

void CodeGenerator::flattenInitEntryRec(const shared_ptr<InitVal> &init, const vector<int> &dims, int level, int begin, int end, int &cursor, vector<InitEntry> &entries) {
    if (init->isExpr) {
        if (cursor < end) entries.push_back({cursor++, init->expr});
        return;
    }
    int blockSize = level + 1 < static_cast<int>(dims.size()) ? product(dims, level + 1) : 1;
    int local = cursor;
    for (auto &child : init->items) {
        if (local >= end) break;
        if (child->isExpr) {
            entries.push_back({local++, child->expr});
            continue;
        }
        if (level + 1 >= static_cast<int>(dims.size())) {
            int nested = local;
            flattenInitEntryRec(child, dims, level + 1, local, end, nested, entries);
            local = nested;
            continue;
        }
        int aligned = begin + ((local - begin + blockSize - 1) / blockSize) * blockSize;
        if (aligned >= end) break;
        int nested = aligned;
        flattenInitEntryRec(child, dims, level + 1, aligned, min(aligned + blockSize, end), nested, entries);
        local = aligned + blockSize;
    }
    cursor = local;
}

void CodeGenerator::emitStmt(FunctionContext &ctx, const StmtPtr &stmt) {
    switch (stmt->kind) {
        case StmtKind::ASSIGN: {
            auto assign = static_pointer_cast<AssignStmt>(stmt);
            genLValueAddress(ctx, assign->target);
            LValueResult result = lastLValue;
            if (!result.remainingDims.empty()) throw runtime_error("expected scalar lvalue");
            int temp = ctx.allocTemp();
            ctx.store64(temp, "a0");
            genExpr(ctx, assign->value);
            coerceValueInA0(ctx, exprType(assign->value), result.symbol.type.base);
            ctx.emit("mv t0, a0");
            ctx.load64("a0", temp);
            ctx.emit("sw t0, 0(a0)");
            ctx.freeTemp();
            return;
        }
        case StmtKind::EXPR: {
            auto exprStmt = static_pointer_cast<ExprStmt>(stmt);
            if (exprStmt->expr) genExpr(ctx, exprStmt->expr);
            return;
        }
        case StmtKind::EMPTY: return;
        case StmtKind::BLOCK: emitBlock(ctx, static_pointer_cast<BlockStmt>(stmt), true); return;
        case StmtKind::IF: {
            auto ifStmt = static_pointer_cast<IfStmt>(stmt);
            string thenLabel = ctx.newLabel("if_then");
            string elseLabel = ifStmt->elseStmt ? ctx.newLabel("if_else") : "";
            string endLabel = ctx.newLabel("if_end");
            genCond(ctx, ifStmt->cond, thenLabel, ifStmt->elseStmt ? elseLabel : endLabel);
            ctx.placeLabel(thenLabel);
            emitStmt(ctx, ifStmt->thenStmt);
            if (ctx.live) ctx.jump(endLabel);
            if (ifStmt->elseStmt) {
                ctx.placeLabel(elseLabel);
                emitStmt(ctx, ifStmt->elseStmt);
                if (ctx.live) ctx.jump(endLabel);
            }
            ctx.placeLabel(endLabel);
            return;
        }
        case StmtKind::WHILE: {
            auto whileStmt = static_pointer_cast<WhileStmt>(stmt);
            string condLabel = ctx.newLabel("while_cond"), bodyLabel = ctx.newLabel("while_body"), endLabel = ctx.newLabel("while_end");
            ctx.jump(condLabel);
            ctx.placeLabel(condLabel);
            genCond(ctx, whileStmt->cond, bodyLabel, endLabel);
            ctx.breakLabels.push_back(endLabel);
            ctx.continueLabels.push_back(condLabel);
            ctx.placeLabel(bodyLabel);
            emitStmt(ctx, whileStmt->body);
            if (ctx.live) ctx.jump(condLabel);
            ctx.breakLabels.pop_back();
            ctx.continueLabels.pop_back();
            ctx.placeLabel(endLabel);
            return;
        }
        case StmtKind::BREAK: ctx.jump(ctx.breakLabels.back()); return;
        case StmtKind::CONTINUE: ctx.jump(ctx.continueLabels.back()); return;
        case StmtKind::RETURN: {
            auto ret = static_pointer_cast<ReturnStmt>(stmt);
            if (ret->expr) {
                genExpr(ctx, ret->expr);
                coerceValueInA0(ctx, exprType(ret->expr), ctx.func.returnType);
                if (ctx.func.returnType == BaseType::FLOAT) ctx.storeFloatBits(ctx.func.returnSlotOffset, "a0");
                else ctx.store64(ctx.func.returnSlotOffset, "a0");
            }
            ctx.jump(ctx.exitLabel);
            return;
        }
        case StmtKind::PRINTF: emitPrintf(ctx, static_pointer_cast<PrintfStmt>(stmt)); return;
    }
}

void CodeGenerator::emitPrintf(FunctionContext &ctx, const shared_ptr<PrintfStmt> &stmt) {
    int argIndex = 0;
    for (int i = 0; i < static_cast<int>(stmt->format.size()); i++) {
        char c = stmt->format[i];
        if (c == '%' && i + 1 < static_cast<int>(stmt->format.size()) && stmt->format[i + 1] == 'd') {
            genExpr(ctx, stmt->args[argIndex++]);
            ctx.emit("call putint");
            i++;
            continue;
        }
        ctx.emit("li a0, " + toStr(static_cast<int>(c)));
        ctx.emit("call putch");
    }
}

BaseType CodeGenerator::exprType(const ExprPtr &expr) {
    if (dynamic_pointer_cast<IntNumberExpr>(expr)) return BaseType::INT;
    if (dynamic_pointer_cast<FloatNumberExpr>(expr)) return BaseType::FLOAT;
    if (auto e = dynamic_pointer_cast<LValExpr>(expr)) return lookupSymbol(e->name)->type.base;
    if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) return exprType(e->operand);
    if (auto e = dynamic_pointer_cast<CallExpr>(expr)) {
        auto it = functionTable.find(e->callee);
        if (it == functionTable.end()) throw runtime_error("undefined function: " + e->callee);
        return it->second.returnType;
    }
    if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) {
        switch (e->op) {
            case BinaryOp::LT: case BinaryOp::GT: case BinaryOp::LE: case BinaryOp::GE:
            case BinaryOp::EQ: case BinaryOp::NE: case BinaryOp::LAND: case BinaryOp::LOR:
                return BaseType::INT;
            default:
                return exprType(e->lhs) == BaseType::FLOAT || exprType(e->rhs) == BaseType::FLOAT ? BaseType::FLOAT : BaseType::INT;
        }
    }
    throw runtime_error("unknown expression kind");
}

void CodeGenerator::genExpr(FunctionContext &ctx, const ExprPtr &expr) {
    if (auto e = dynamic_pointer_cast<IntNumberExpr>(expr)) { ctx.emit("li a0, " + toStr(e->value)); return; }
    if (auto e = dynamic_pointer_cast<FloatNumberExpr>(expr)) { ctx.emit("li a0, " + toStr(static_cast<int>(floatBits(e->value)))); return; }
    if (auto e = dynamic_pointer_cast<LValExpr>(expr)) {
        genLValueAddress(ctx, e);
        if (!lastLValue.remainingDims.empty()) throw runtime_error("expected scalar expression");
        ctx.emit("lw a0, 0(a0)");
        return;
    }
    if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) {
        genExpr(ctx, e->operand);
        BaseType valueType = exprType(e->operand);
        switch (e->op) {
            case UnaryOp::PLUS: return;
            case UnaryOp::MINUS:
                if (valueType == BaseType::FLOAT) { ctx.emit("fmv.w.x fa0, a0"); ctx.emit("fneg.s fa0, fa0"); ctx.emit("fmv.x.w a0, fa0"); }
                else ctx.emit("negw a0, a0");
                return;
            case UnaryOp::NOT:
                if (valueType == BaseType::FLOAT) { ctx.emit("fmv.w.x fa0, a0"); ctx.emit("fmv.w.x ft0, zero"); ctx.emit("feq.s a0, fa0, ft0"); }
                else ctx.emit("seqz a0, a0");
                return;
        }
    }
    if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) {
        if (e->op == BinaryOp::LAND || e->op == BinaryOp::LOR) {
            string trueLabel = ctx.newLabel("logic_true"), falseLabel = ctx.newLabel("logic_false"), endLabel = ctx.newLabel("logic_end");
            genCond(ctx, expr, trueLabel, falseLabel);
            ctx.placeLabel(trueLabel); ctx.emit("li a0, 1"); ctx.jump(endLabel);
            ctx.placeLabel(falseLabel); ctx.emit("li a0, 0"); ctx.jump(endLabel);
            ctx.placeLabel(endLabel);
            return;
        }
        genExpr(ctx, e->lhs);
        int temp = ctx.allocTemp();
        ctx.store64(temp, "a0");
        genExpr(ctx, e->rhs);
        ctx.load64("t0", temp);
        ctx.freeTemp();
        BaseType valueType = exprType(expr), lhsType = exprType(e->lhs), rhsType = exprType(e->rhs);
        if (valueType == BaseType::FLOAT || lhsType == BaseType::FLOAT || rhsType == BaseType::FLOAT) { emitFloatBinary(ctx, e->op, lhsType, rhsType); return; }
        switch (e->op) {
            case BinaryOp::MUL: ctx.emit("mulw a0, t0, a0"); return;
            case BinaryOp::DIV: ctx.emit("divw a0, t0, a0"); return;
            case BinaryOp::MOD: ctx.emit("remw a0, t0, a0"); return;
            case BinaryOp::ADD: ctx.emit("addw a0, t0, a0"); return;
            case BinaryOp::SUB: ctx.emit("subw a0, t0, a0"); return;
            case BinaryOp::LT: ctx.emit("slt a0, t0, a0"); return;
            case BinaryOp::GT: ctx.emit("slt a0, a0, t0"); return;
            case BinaryOp::LE: ctx.emit("slt t1, a0, t0"); ctx.emit("xori a0, t1, 1"); return;
            case BinaryOp::GE: ctx.emit("slt t1, t0, a0"); ctx.emit("xori a0, t1, 1"); return;
            case BinaryOp::EQ: ctx.emit("xor t1, t0, a0"); ctx.emit("seqz a0, t1"); return;
            case BinaryOp::NE: ctx.emit("xor t1, t0, a0"); ctx.emit("snez a0, t1"); return;
            default: throw runtime_error("unknown binary op");
        }
    }
    if (auto e = dynamic_pointer_cast<CallExpr>(expr)) { genCall(ctx, e); return; }
    throw runtime_error("unhandled expression kind");
}

void CodeGenerator::genCall(FunctionContext &ctx, const shared_ptr<CallExpr> &call) {
    auto it = functionTable.find(call->callee);
    if (it == functionTable.end()) throw runtime_error("undefined function: " + call->callee);
    FunctionInfo &info = it->second;
    if (call->callee == "starttime" || call->callee == "stoptime") {
        ctx.emit("li a0, " + toStr(call->line));
        ctx.emit("call " + string(call->callee == "starttime" ? "_sysy_starttime" : "_sysy_stoptime"));
        if (info.returnType != BaseType::INT) ctx.emit("li a0, 0");
        return;
    }
    if (call->args.size() != info.params.size()) throw runtime_error("argument count mismatch for function: " + call->callee);
    vector<ArgLocation> argLocations = computeArgLocations(info.params);
    vector<int> savedArgTemps;
    for (int i = 0; i < static_cast<int>(call->args.size()); i++) {
        TypeInfo paramType = info.params[i];
        if (paramType.isArrayParam) genArrayArgument(ctx, call->args[i]);
        else { genExpr(ctx, call->args[i]); coerceValueInA0(ctx, exprType(call->args[i]), paramType.base); }
        int tempOffset = ctx.allocTemp();
        ctx.store64(tempOffset, "a0");
        savedArgTemps.push_back(tempOffset);
    }
    int stackIndex = 0;
    for (int i = 0; i < static_cast<int>(call->args.size()); i++) {
        ArgLocation loc = argLocations[i];
        ctx.load64("t0", savedArgTemps[i]);
        if (loc.kind == ArgLocKind::STACK) ctx.store64(stackIndex++ * 8, "t0");
        else if (loc.kind == ArgLocKind::INT_REG) ctx.emit("mv a" + toStr(loc.index) + ", t0");
        else if (loc.kind == ArgLocKind::FLOAT_REG) ctx.emit("fmv.w.x fa" + toStr(loc.index) + ", t0");
    }
    for (size_t i = 0; i < savedArgTemps.size(); i++) ctx.freeTemp();
    ctx.emit("call " + call->callee);
    if (info.returnType == BaseType::VOID) ctx.emit("li a0, 0");
    else if (info.returnType == BaseType::FLOAT) ctx.emit("fmv.x.w a0, fa0");
}

void CodeGenerator::emitFloatBinary(FunctionContext &ctx, BinaryOp op, BaseType lhsType, BaseType rhsType) {
    if (lhsType == BaseType::FLOAT) ctx.emit("fmv.w.x fa0, t0");
    else ctx.emit("fcvt.s.w fa0, t0");
    if (rhsType == BaseType::FLOAT) ctx.emit("fmv.w.x fa1, a0");
    else ctx.emit("fcvt.s.w fa1, a0");
    switch (op) {
        case BinaryOp::MUL: ctx.emit("fmul.s fa0, fa0, fa1"); ctx.emit("fmv.x.w a0, fa0"); return;
        case BinaryOp::DIV: ctx.emit("fdiv.s fa0, fa0, fa1"); ctx.emit("fmv.x.w a0, fa0"); return;
        case BinaryOp::ADD: ctx.emit("fadd.s fa0, fa0, fa1"); ctx.emit("fmv.x.w a0, fa0"); return;
        case BinaryOp::SUB: ctx.emit("fsub.s fa0, fa0, fa1"); ctx.emit("fmv.x.w a0, fa0"); return;
        case BinaryOp::LT: ctx.emit("flt.s a0, fa0, fa1"); return;
        case BinaryOp::GT: ctx.emit("flt.s a0, fa1, fa0"); return;
        case BinaryOp::LE: ctx.emit("fle.s a0, fa0, fa1"); return;
        case BinaryOp::GE: ctx.emit("fle.s a0, fa1, fa0"); return;
        case BinaryOp::EQ: ctx.emit("feq.s a0, fa0, fa1"); return;
        case BinaryOp::NE: ctx.emit("feq.s a0, fa0, fa1"); ctx.emit("xori a0, a0, 1"); return;
        default: throw runtime_error("unsupported float binary op");
    }
}

void CodeGenerator::coerceValueInA0(FunctionContext &ctx, BaseType from, BaseType to) {
    if (from == to) return;
    if (to == BaseType::FLOAT && from == BaseType::INT) { ctx.emit("fcvt.s.w fa0, a0"); ctx.emit("fmv.x.w a0, fa0"); return; }
    if (to == BaseType::INT && from == BaseType::FLOAT) { ctx.emit("fmv.w.x fa0, a0"); ctx.emit("fcvt.w.s a0, fa0, rtz"); return; }
    throw runtime_error("unsupported coercion from " + baseName(from) + " to " + baseName(to));
}

void CodeGenerator::genArrayArgument(FunctionContext &ctx, const ExprPtr &expr) {
    auto lVal = dynamic_pointer_cast<LValExpr>(expr);
    if (!lVal) throw runtime_error("array argument must be an lvalue");
    genLValueAddress(ctx, lVal);
    Symbol symbol = lastLValue.symbol;
    if (lastLValue.remainingDims.empty()) {
        if (lVal->indices.empty() && (symbol.type.isArrayParam || !symbol.type.dims.empty())) return;
        throw runtime_error("expected array argument for " + lVal->name);
    }
}

void CodeGenerator::genCond(FunctionContext &ctx, const ExprPtr &expr, const string &trueLabel, const string &falseLabel) {
    if (auto binary = dynamic_pointer_cast<BinaryExpr>(expr)) {
        if (binary->op == BinaryOp::LOR) {
            string rhsLabel = ctx.newLabel("lor_rhs");
            genCond(ctx, binary->lhs, trueLabel, rhsLabel);
            ctx.placeLabel(rhsLabel);
            genCond(ctx, binary->rhs, trueLabel, falseLabel);
            return;
        }
        if (binary->op == BinaryOp::LAND) {
            string rhsLabel = ctx.newLabel("land_rhs");
            genCond(ctx, binary->lhs, rhsLabel, falseLabel);
            ctx.placeLabel(rhsLabel);
            genCond(ctx, binary->rhs, trueLabel, falseLabel);
            return;
        }
    }
    genExpr(ctx, expr);
    ctx.emit("bnez a0, " + trueLabel);
    ctx.jump(falseLabel);
}

void CodeGenerator::emitMulImm(FunctionContext &ctx, int imm) {
    if (imm == 1) return;
    if (imm > 0 && (imm & (imm - 1)) == 0) { ctx.emit("slli a0, a0, " + toStr(trailingZeros(static_cast<unsigned int>(imm)))); return; }
    ctx.emit("li t1, " + toStr(imm));
    ctx.emit("mul a0, a0, t1");
}

void CodeGenerator::genLValueAddress(FunctionContext &ctx, const shared_ptr<LValExpr> &lVal) {
    Symbol *symPtr = lookupSymbol(lVal->name);
    Symbol symbol = *symPtr;
    ctx.emitAddressOfSymbol(symbol);
    int addrTemp = ctx.allocTemp();
    ctx.store64(addrTemp, "a0");
    vector<int> remaining = symbol.type.dims;
    if (symbol.type.isArrayParam) {
        ctx.load64("a0", addrTemp);
        ctx.emit("ld a0, 0(a0)");
        ctx.store64(addrTemp, "a0");
        if (!lVal->indices.empty()) {
            int strideBytes = max(1, product(symbol.type.dims, 0)) * 4;
            genExpr(ctx, lVal->indices[0]);
            emitMulImm(ctx, strideBytes);
            ctx.load64("t0", addrTemp);
            ctx.emit("add a0, t0, a0");
            ctx.store64(addrTemp, "a0");
            if (symbol.type.dims.empty()) remaining.clear();
            for (int i = 1; i < static_cast<int>(lVal->indices.size()); i++) {
                int stride = max(1, product(remaining, 1)) * 4;
                genExpr(ctx, lVal->indices[i]);
                emitMulImm(ctx, stride);
                ctx.load64("t0", addrTemp);
                ctx.emit("add a0, t0, a0");
                ctx.store64(addrTemp, "a0");
                if (!remaining.empty()) remaining.erase(remaining.begin());
            }
        }
    } else {
        for (auto &indexExpr : lVal->indices) {
            if (remaining.empty()) throw runtime_error("too many indices for " + lVal->name);
            int strideBytes = max(1, product(remaining, 1)) * 4;
            genExpr(ctx, indexExpr);
            emitMulImm(ctx, strideBytes);
            ctx.load64("t0", addrTemp);
            ctx.emit("add a0, t0, a0");
            ctx.store64(addrTemp, "a0");
            remaining.erase(remaining.begin());
        }
    }
    ctx.load64("a0", addrTemp);
    ctx.freeTemp();
    lastLValue = {symbol, remaining};
}

void CodeGenerator::genAddressOfIndexedLocal(FunctionContext &ctx, const Symbol &symbol, const vector<int> &indices) {
    if (symbol.isGlobal) ctx.emit("la a0, " + symbol.label);
    else ctx.emitAddressFromSp("a0", symbol.stackOffset);
    int addrTemp = ctx.allocTemp();
    ctx.store64(addrTemp, "a0");
    vector<int> remaining = symbol.type.dims;
    for (int index : indices) {
        int strideBytes = max(1, product(remaining, 1)) * 4;
        ctx.emit("li a0, " + toStr(index));
        emitMulImm(ctx, strideBytes);
        ctx.load64("t0", addrTemp);
        ctx.emit("add a0, t0, a0");
        ctx.store64(addrTemp, "a0");
        remaining.erase(remaining.begin());
    }
    ctx.load64("a0", addrTemp);
    ctx.freeTemp();
}

ConstValue FramePlanner::evalConstValue(const ExprPtr &expr) {
    if (auto e = dynamic_pointer_cast<IntNumberExpr>(expr)) return ConstValue(e->value);
    if (auto e = dynamic_pointer_cast<FloatNumberExpr>(expr)) return ConstValue(e->value);
    if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) {
        ConstValue v = evalConstValue(e->operand);
        switch (e->op) {
            case UnaryOp::PLUS: return v;
            case UnaryOp::MINUS: return v.type == BaseType::FLOAT ? ConstValue(-v.asFloat()) : ConstValue(-v.asInt());
            case UnaryOp::NOT: return ConstValue(isZero(v) ? 1 : 0);
        }
    }
    if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) {
        ConstValue lhs = evalConstValue(e->lhs), rhs = evalConstValue(e->rhs);
        bool useFloat = lhs.type == BaseType::FLOAT || rhs.type == BaseType::FLOAT;
        switch (e->op) {
            case BinaryOp::MUL: return useFloat ? ConstValue(lhs.asFloat() * rhs.asFloat()) : ConstValue(lhs.asInt() * rhs.asInt());
            case BinaryOp::DIV: return useFloat ? ConstValue(lhs.asFloat() / rhs.asFloat()) : ConstValue(lhs.asInt() / rhs.asInt());
            case BinaryOp::MOD: return ConstValue(lhs.asInt() % rhs.asInt());
            case BinaryOp::ADD: return useFloat ? ConstValue(lhs.asFloat() + rhs.asFloat()) : ConstValue(lhs.asInt() + rhs.asInt());
            case BinaryOp::SUB: return useFloat ? ConstValue(lhs.asFloat() - rhs.asFloat()) : ConstValue(lhs.asInt() - rhs.asInt());
            case BinaryOp::LT: return ConstValue(useFloat ? (lhs.asFloat() < rhs.asFloat() ? 1 : 0) : (lhs.asInt() < rhs.asInt() ? 1 : 0));
            case BinaryOp::GT: return ConstValue(useFloat ? (lhs.asFloat() > rhs.asFloat() ? 1 : 0) : (lhs.asInt() > rhs.asInt() ? 1 : 0));
            case BinaryOp::LE: return ConstValue(useFloat ? (lhs.asFloat() <= rhs.asFloat() ? 1 : 0) : (lhs.asInt() <= rhs.asInt() ? 1 : 0));
            case BinaryOp::GE: return ConstValue(useFloat ? (lhs.asFloat() >= rhs.asFloat() ? 1 : 0) : (lhs.asInt() >= rhs.asInt() ? 1 : 0));
            case BinaryOp::EQ: return ConstValue(useFloat ? (lhs.asFloat() == rhs.asFloat() ? 1 : 0) : (lhs.asInt() == rhs.asInt() ? 1 : 0));
            case BinaryOp::NE: return ConstValue(useFloat ? (lhs.asFloat() != rhs.asFloat() ? 1 : 0) : (lhs.asInt() != rhs.asInt() ? 1 : 0));
            case BinaryOp::LAND: return ConstValue((!isZero(lhs) && !isZero(rhs)) ? 1 : 0);
            case BinaryOp::LOR: return ConstValue((!isZero(lhs) || !isZero(rhs)) ? 1 : 0);
        }
    }
    if (auto e = dynamic_pointer_cast<LValExpr>(expr)) {
        Symbol *symbol = lookup(e->name);
        if (symbol->type.dims.empty()) {
            if (!symbol->hasConstScalar) throw runtime_error("expected constant scalar");
            return symbol->type.base == BaseType::FLOAT ? ConstValue(symbol->constFloat) : ConstValue(symbol->constScalar);
        }
        if (symbol->type.base == BaseType::FLOAT ? !symbol->hasConstFloatValues : !symbol->hasConstValues) throw runtime_error("expected constant array");
        int flatIndex = 0;
        for (int i = 0; i < static_cast<int>(e->indices.size()); i++) flatIndex = flatIndex * symbol->type.dims[i] + evalConstExpr(e->indices[i]);
        return symbol->type.base == BaseType::FLOAT ? ConstValue(symbol->constFloatValues[flatIndex]) : ConstValue(symbol->constValues[flatIndex]);
    }
    throw runtime_error("unsupported constant expression");
}

void FramePlanner::flattenRuntimeInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<ExprPtr> &flat) {
    if (dims.empty()) { flat[0] = init->expr; return; }
    int cursor = 0;
    flattenInitRec(init, dims, 0, 0, product(dims, 0), cursor, flat);
}

void FramePlanner::flattenInitRec(const shared_ptr<InitVal> &init, const vector<int> &dims, int level, int begin, int end, int &cursorRef, vector<ExprPtr> &flat) {
    if (init->isExpr) { if (cursorRef < end) flat[cursorRef++] = init->expr; return; }
    int blockSize = level + 1 < static_cast<int>(dims.size()) ? product(dims, level + 1) : 1;
    int local = cursorRef;
    for (auto &child : init->items) {
        if (local >= end) break;
        if (child->isExpr) { flat[local++] = child->expr; continue; }
        if (level + 1 >= static_cast<int>(dims.size())) {
            int nested = local; flattenInitRec(child, dims, level + 1, local, end, nested, flat); local = nested; continue;
        }
        int aligned = begin + ((local - begin + blockSize - 1) / blockSize) * blockSize;
        if (aligned >= end) break;
        int nested = aligned; flattenInitRec(child, dims, level + 1, aligned, min(aligned + blockSize, end), nested, flat); local = aligned + blockSize;
    }
    cursorRef = local;
}

void FramePlanner::flattenConstInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<int> &values) {
    vector<ExprPtr> flat(values.size());
    flattenRuntimeInit(init, dims, flat);
    for (size_t i = 0; i < flat.size(); i++) if (flat[i]) values[i] = evalConstExpr(flat[i]);
}

void FramePlanner::flattenConstFloatInit(const shared_ptr<InitVal> &init, const vector<int> &dims, vector<float> &values) {
    vector<ExprPtr> flat(values.size());
    flattenRuntimeInit(init, dims, flat);
    for (size_t i = 0; i < flat.size(); i++) if (flat[i]) values[i] = evalConstValue(flat[i]).asFloat();
}

void FramePlanner::layout() {
    enterScope();
    for (auto &param : func.params) {
        Symbol symbol;
        symbol.type.base = param.baseType;
        symbol.type.isArrayParam = param.isArray;
        for (auto &dim : param.dims) symbol.type.dims.push_back(evalConstExpr(dim));
        symbol.stackOffset = alloc(symbol.type.isArrayParam ? 8 : 4, symbol.type.isArrayParam ? 8 : 4);
        param.stackOffset = symbol.stackOffset;
        scopes.back()[param.name] = symbol;
    }
    layoutBlock(func.block, true);
    if (func.returnType != BaseType::VOID) func.returnSlotOffset = alloc(8, 8);
    exitScope();
    func.frameSize = alignUp(cursor + 8, 16);
}

void FramePlanner::layoutBlock(const shared_ptr<BlockStmt> &block, bool createScope) {
    if (createScope) enterScope();
    for (auto &item : block->items) {
        if (item.decl) layoutDecl(item.decl);
        else if (auto b = dynamic_pointer_cast<BlockStmt>(item.stmt)) layoutBlock(b, true);
        else if (auto i = dynamic_pointer_cast<IfStmt>(item.stmt)) { layoutStmt(i->thenStmt); if (i->elseStmt) layoutStmt(i->elseStmt); }
        else if (auto w = dynamic_pointer_cast<WhileStmt>(item.stmt)) layoutStmt(w->body);
    }
    if (createScope) exitScope();
}

void FramePlanner::layoutStmt(const StmtPtr &stmt) {
    if (auto b = dynamic_pointer_cast<BlockStmt>(stmt)) layoutBlock(b, true);
    else if (auto i = dynamic_pointer_cast<IfStmt>(stmt)) { layoutStmt(i->thenStmt); if (i->elseStmt) layoutStmt(i->elseStmt); }
    else if (auto w = dynamic_pointer_cast<WhileStmt>(stmt)) layoutStmt(w->body);
}

void FramePlanner::layoutDecl(const shared_ptr<Decl> &decl) {
    for (auto &def : decl->defs) {
        vector<int> dims;
        for (auto &dim : def->dims) dims.push_back(evalConstExpr(dim));
        Symbol symbol;
        symbol.type.base = decl->baseType;
        symbol.type.dims = dims;
        symbol.isConst = decl->isConst;
        int size = dims.empty() ? 4 : product(dims, 0) * 4;
        symbol.stackOffset = alloc(size, 4);
        def->stackOffset = symbol.stackOffset;
        def->objectSize = size;
        if (decl->isConst && dims.empty() && def->init) {
            symbol.hasConstScalar = true;
            ConstValue value = evalConstValue(def->init->expr);
            if (decl->baseType == BaseType::FLOAT) symbol.constFloat = value.asFloat();
            else symbol.constScalar = value.asInt();
        } else if (decl->isConst && !dims.empty() && def->init) {
            if (decl->baseType == BaseType::FLOAT) {
                symbol.constFloatValues.assign(product(dims, 0), 0.0f);
                symbol.hasConstFloatValues = true;
                flattenConstFloatInit(def->init, dims, symbol.constFloatValues);
            } else {
                symbol.constValues.assign(product(dims, 0), 0);
                symbol.hasConstValues = true;
                flattenConstInit(def->init, dims, symbol.constValues);
            }
        }
        scopes.back()[def->name] = symbol;
    }
}

struct CliArgs {
    string inputPath, outputPath;
    static CliArgs parse(int argc, char **argv) {
        string input, output;
        for (int i = 1; i < argc; i++) {
            string arg = argv[i];
            if (arg == "-S") continue;
            if (arg == "-o") {
                if (i + 1 >= argc) throw runtime_error("missing output path after -o");
                output = argv[++i];
                continue;
            }
            if (!arg.empty() && arg[0] == '-') throw runtime_error("unsupported option: " + arg);
            if (!input.empty()) throw runtime_error("multiple input files are not supported");
            input = arg;
        }
        if (input.empty() || output.empty()) throw runtime_error("usage: compiler -S -o output.s input.sy");
        return {input, output};
    }
};

int main(int argc, char **argv) {
    try {
        CliArgs args = CliArgs::parse(argc, argv);
        ifstream in(args.inputPath);
        if (!in) throw runtime_error("cannot read input file");
        stringstream buffer;
        buffer << in.rdbuf();
        Lexer lexer(buffer.str());
        Parser parser(lexer.tokenize());
        Program program = parser.parseProgram();
        CodeGenerator generator(std::move(program));
        ofstream out(args.outputPath);
        if (!out) throw runtime_error("cannot write output file");
        out << generator.generate();
    } catch (const exception &ex) {
        cerr << ex.what() << '\n';
        return 1;
    }
    return 0;
}
