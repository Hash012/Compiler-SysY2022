#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

// 为了适配课程评测，整个编译器写在一个文件里；但逻辑上仍然分成
// 手写词法分析 -> 手写递归下降语法分析 -> AST -> 带符号表的 LLVM IR 生成。
// 这份实现没有使用 lex/yacc 生成的代码。

template <typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args) {
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

// TokenKind 是语法分析器能理解的“单词种类”。词法分析器把源码字符流切成
// 这些 token；后续阶段只关心标识符名字、字符串内容和整数值等少量文本信息。
enum class TokenKind {
    End,
    Identifier,
    Number,
    String,
    KwConst,
    KwInt,
    KwVoid,
    KwIf,
    KwElse,
    KwWhile,
    KwBreak,
    KwContinue,
    KwReturn,
    KwGetInt,
    KwPrintf,
    KwMain,
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Assign,
    Not,
    Lt,
    Gt,
    Le,
    Ge,
    Eq,
    Ne,
    AndAnd,
    OrOr,
    LParen,
    RParen,
    LBracket,
    RBracket,
    LBrace,
    RBrace,
    Semicolon,
    Comma,
};

// Token 保存单词种类，以及后续阶段需要的少量源信息：原始文本、行号和整数值。
struct Token {
    TokenKind kind;
    std::string text;
    int line;
    int int_value;
};

// 手写词法分析器。它只识别本实验需要的 SysY/C 子集，负责跳过注释并维护行号。
class Lexer {
public:
    explicit Lexer(std::string source) : source_(std::move(source)), pos_(0), line_(1) {}

    std::vector<Token> Tokenize() {
        std::vector<Token> tokens;
        while (true) {
            SkipWhitespaceAndComments();
            if (pos_ >= source_.size()) {
                tokens.push_back({TokenKind::End, "", line_, 0});
                break;
            }
            tokens.push_back(NextToken());
        }
        return tokens;
    }

private:
    Token NextToken() {
        const char current = source_[pos_];
        if (std::isalpha(static_cast<unsigned char>(current)) || current == '_') {
            return LexIdentifier();
        }
        if (std::isdigit(static_cast<unsigned char>(current))) {
            return LexNumber();
        }
        if (current == '"') {
            return LexString();
        }

        const int line = line_;
        if (Match("&&")) {
            return {TokenKind::AndAnd, "&&", line, 0};
        }
        if (Match("||")) {
            return {TokenKind::OrOr, "||", line, 0};
        }
        if (Match("==")) {
            return {TokenKind::Eq, "==", line, 0};
        }
        if (Match("!=")) {
            return {TokenKind::Ne, "!=", line, 0};
        }
        if (Match("<=")) {
            return {TokenKind::Le, "<=", line, 0};
        }
        if (Match(">=")) {
            return {TokenKind::Ge, ">=", line, 0};
        }

        ++pos_;
        switch (current) {
            case '+':
                return {TokenKind::Plus, "+", line, 0};
            case '-':
                return {TokenKind::Minus, "-", line, 0};
            case '*':
                return {TokenKind::Star, "*", line, 0};
            case '/':
                return {TokenKind::Slash, "/", line, 0};
            case '%':
                return {TokenKind::Percent, "%", line, 0};
            case '=':
                return {TokenKind::Assign, "=", line, 0};
            case '!':
                return {TokenKind::Not, "!", line, 0};
            case '<':
                return {TokenKind::Lt, "<", line, 0};
            case '>':
                return {TokenKind::Gt, ">", line, 0};
            case '(':
                return {TokenKind::LParen, "(", line, 0};
            case ')':
                return {TokenKind::RParen, ")", line, 0};
            case '[':
                return {TokenKind::LBracket, "[", line, 0};
            case ']':
                return {TokenKind::RBracket, "]", line, 0};
            case '{':
                return {TokenKind::LBrace, "{", line, 0};
            case '}':
                return {TokenKind::RBrace, "}", line, 0};
            case ';':
                return {TokenKind::Semicolon, ";", line, 0};
            case ',':
                return {TokenKind::Comma, ",", line, 0};
            default:
                throw std::runtime_error("Unexpected character at line " + std::to_string(line_));
        }
    }

    Token LexIdentifier() {
        const int line = line_;
        const size_t start = pos_;
        while (pos_ < source_.size()) {
            const char c = source_[pos_];
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') {
                break;
            }
            ++pos_;
        }
        const std::string text = source_.substr(start, pos_ - start);
        const auto keyword_it = keywords_.find(text);
        if (keyword_it != keywords_.end()) {
            return {keyword_it->second, text, line, 0};
        }
        return {TokenKind::Identifier, text, line, 0};
    }

    Token LexNumber() {
        const int line = line_;
        const size_t start = pos_;
        while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[pos_]))) {
            ++pos_;
        }
        const std::string text = source_.substr(start, pos_ - start);
        return {TokenKind::Number, text, line, std::stoi(text)};
    }

    Token LexString() {
        const int line = line_;
        ++pos_;
        std::string value;
        while (pos_ < source_.size() && source_[pos_] != '"') {
            char c = source_[pos_++];
            if (c == '\\') {
                if (pos_ >= source_.size()) {
                    throw std::runtime_error("Invalid string literal at line " + std::to_string(line));
                }
                const char escaped = source_[pos_++];
                if (escaped == 'n') {
                    value.push_back('\n');
                } else {
                    throw std::runtime_error("Unsupported escape sequence at line " + std::to_string(line));
                }
            } else {
                value.push_back(c);
            }
        }
        if (pos_ >= source_.size() || source_[pos_] != '"') {
            throw std::runtime_error("Unterminated string literal at line " + std::to_string(line));
        }
        ++pos_;
        return {TokenKind::String, value, line, 0};
    }

    void SkipWhitespaceAndComments() {
        while (pos_ < source_.size()) {
            const char c = source_[pos_];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') {
                ++pos_;
                continue;
            }
            if (c == '\n') {
                ++line_;
                ++pos_;
                continue;
            }
            if (c == '/' && pos_ + 1 < source_.size()) {
                if (source_[pos_ + 1] == '/') {
                    pos_ += 2;
                    while (pos_ < source_.size() && source_[pos_] != '\n') {
                        ++pos_;
                    }
                    continue;
                }
                if (source_[pos_ + 1] == '*') {
                    pos_ += 2;
                    while (pos_ + 1 < source_.size() && !(source_[pos_] == '*' && source_[pos_ + 1] == '/')) {
                        if (source_[pos_] == '\n') {
                            ++line_;
                        }
                        ++pos_;
                    }
                    if (pos_ + 1 >= source_.size()) {
                        throw std::runtime_error("Unterminated block comment");
                    }
                    pos_ += 2;
                    continue;
                }
            }
            break;
        }
    }

    bool Match(const char *pattern) {
        const size_t length = std::char_traits<char>::length(pattern);
        if (source_.compare(pos_, length, pattern) != 0) {
            return false;
        }
        pos_ += length;
        return true;
    }

    std::string source_;
    size_t pos_;
    int line_;
    const std::unordered_map<std::string, TokenKind> keywords_ = {
        {"const", TokenKind::KwConst},
        {"int", TokenKind::KwInt},
        {"void", TokenKind::KwVoid},
        {"if", TokenKind::KwIf},
        {"else", TokenKind::KwElse},
        {"while", TokenKind::KwWhile},
        {"break", TokenKind::KwBreak},
        {"continue", TokenKind::KwContinue},
        {"return", TokenKind::KwReturn},
        {"getint", TokenKind::KwGetInt},
        {"printf", TokenKind::KwPrintf},
        {"main", TokenKind::KwMain},
    };
};

// 下面的 AST 结构保存语法分析后的程序结构。代码生成阶段再遍历这些节点；
// 把“解析”和“生成 IR”分开后，短路求值、数组和作用域会更容易处理。
enum class UnaryOp {
    Plus,
    Minus,
    Not,
};

enum class BinaryOp {
    Mul,
    Div,
    Mod,
    Add,
    Sub,
    Lt,
    Gt,
    Le,
    Ge,
    Eq,
    Ne,
    LAnd,
    LOr,
};

enum class ExprKind {
    Number,
    LVal,
    Unary,
    Binary,
    Call,
};

struct Expr {
    explicit Expr(ExprKind kind) : kind(kind) {}
    virtual ~Expr() = default;
    ExprKind kind;
};

struct NumberExpr : Expr {
    explicit NumberExpr(int value) : Expr(ExprKind::Number), value(value) {}
    int value;
};

struct LValExpr : Expr {
    explicit LValExpr(std::string name) : Expr(ExprKind::LVal), name(std::move(name)) {}
    std::string name;
    // indices 为空表示标量变量或整个数组；非空表示 a[i]、a[i][j] 等数组访问。
    std::vector<std::unique_ptr<Expr>> indices;
};

struct UnaryExpr : Expr {
    UnaryExpr(UnaryOp op, std::unique_ptr<Expr> operand)
        : Expr(ExprKind::Unary), op(op), operand(std::move(operand)) {}
    UnaryOp op;
    std::unique_ptr<Expr> operand;
};

struct BinaryExpr : Expr {
    BinaryExpr(BinaryOp op, std::unique_ptr<Expr> lhs, std::unique_ptr<Expr> rhs)
        : Expr(ExprKind::Binary), op(op), lhs(std::move(lhs)), rhs(std::move(rhs)) {}
    BinaryOp op;
    std::unique_ptr<Expr> lhs;
    std::unique_ptr<Expr> rhs;
};

struct CallExpr : Expr {
    explicit CallExpr(std::string callee) : Expr(ExprKind::Call), callee(std::move(callee)) {}
    std::string callee;
    std::vector<std::unique_ptr<Expr>> args;
};

struct InitVal {
    // 初始化值要么是一个表达式，要么是嵌套的大括号列表；数组初始化稍后按行优先拍平。
    bool is_expr = false;
    std::unique_ptr<Expr> expr;
    std::vector<std::unique_ptr<InitVal>> items;
};

struct VarDef {
    std::string name;
    std::vector<std::unique_ptr<Expr>> dims;
    std::unique_ptr<InitVal> init;
};

struct Decl {
    bool is_const = false;
    std::vector<VarDef> defs;
};

struct Param {
    std::string name;
    bool is_array = false;
    std::vector<std::unique_ptr<Expr>> dims;
};

enum class StmtKind {
    Assign,
    Expr,
    Empty,
    Block,
    If,
    While,
    Break,
    Continue,
    Return,
    GetInt,
    Printf,
};

struct BlockItem;

struct Stmt {
    explicit Stmt(StmtKind kind) : kind(kind) {}
    virtual ~Stmt() = default;
    StmtKind kind;
};

struct AssignStmt : Stmt {
    AssignStmt() : Stmt(StmtKind::Assign) {}
    std::unique_ptr<LValExpr> target;
    std::unique_ptr<Expr> value;
};

struct ExprStmt : Stmt {
    ExprStmt() : Stmt(StmtKind::Expr) {}
    std::unique_ptr<Expr> expr;
};

struct EmptyStmt : Stmt {
    EmptyStmt() : Stmt(StmtKind::Empty) {}
};

struct BlockStmt : Stmt {
    BlockStmt() : Stmt(StmtKind::Block) {}
    std::vector<std::unique_ptr<BlockItem>> items;
};

struct IfStmt : Stmt {
    IfStmt() : Stmt(StmtKind::If) {}
    std::unique_ptr<Expr> cond;
    std::unique_ptr<Stmt> then_stmt;
    std::unique_ptr<Stmt> else_stmt;
};

struct WhileStmt : Stmt {
    WhileStmt() : Stmt(StmtKind::While) {}
    std::unique_ptr<Expr> cond;
    std::unique_ptr<Stmt> body;
};

struct BreakStmt : Stmt {
    BreakStmt() : Stmt(StmtKind::Break) {}
};

struct ContinueStmt : Stmt {
    ContinueStmt() : Stmt(StmtKind::Continue) {}
};

struct ReturnStmt : Stmt {
    ReturnStmt() : Stmt(StmtKind::Return) {}
    std::unique_ptr<Expr> expr;
};

struct GetIntStmt : Stmt {
    GetIntStmt() : Stmt(StmtKind::GetInt) {}
    std::unique_ptr<LValExpr> target;
};

struct PrintfStmt : Stmt {
    PrintfStmt() : Stmt(StmtKind::Printf) {}
    std::string format;
    std::vector<std::unique_ptr<Expr>> args;
};

struct BlockItem {
    bool is_decl = false;
    std::unique_ptr<Decl> decl;
    std::unique_ptr<Stmt> stmt;
};

struct FuncDef {
    bool is_void = false;
    bool is_main = false;
    std::string name;
    std::vector<Param> params;
    std::unique_ptr<BlockStmt> block;
};

struct Program {
    std::vector<std::unique_ptr<Decl>> globals;
    std::vector<std::unique_ptr<FuncDef>> functions;
    std::unique_ptr<FuncDef> main_func;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)), pos_(0) {}

    // 顶层结构：若干全局声明/普通函数，最后是 main。评测输入保证语法正确，
    // 所以这里用 Expect() 定位错误即可，不实现完整错误恢复。
    Program ParseProgram() {
        Program program;
        while (!IsMainFuncStart()) {
            if (Peek().kind == TokenKind::KwConst || IsVarDeclStart()) {
                program.globals.push_back(ParseDecl());
            } else {
                program.functions.push_back(ParseFuncDef(false));
            }
        }
        program.main_func = ParseMainFuncDef();
        Expect(TokenKind::End);
        return program;
    }

private:
    const Token &Peek(size_t offset = 0) const {
        const size_t index = std::min(pos_ + offset, tokens_.size() - 1);
        return tokens_[index];
    }

    bool Match(TokenKind kind) {
        if (Peek().kind != kind) {
            return false;
        }
        ++pos_;
        return true;
    }

    const Token &Expect(TokenKind kind) {
        if (Peek().kind != kind) {
            throw std::runtime_error("Unexpected token at line " + std::to_string(Peek().line));
        }
        return tokens_[pos_++];
    }

    bool IsVarDeclStart() const {
        // 区分共同前缀 "int ident"：只有 ident 后面不是 '(' 时才是变量声明。
        if (Peek().kind != TokenKind::KwInt) {
            return false;
        }
        if (Peek(1).kind == TokenKind::KwMain && Peek(2).kind == TokenKind::LParen) {
            return false;
        }
        if (Peek(1).kind != TokenKind::Identifier) {
            return false;
        }
        return Peek(2).kind != TokenKind::LParen;
    }

    bool IsFuncDefStart() const {
        if (Peek().kind == TokenKind::KwVoid) {
            return Peek(1).kind == TokenKind::Identifier && Peek(2).kind == TokenKind::LParen;
        }
        if (Peek().kind == TokenKind::KwInt) {
            return Peek(1).kind == TokenKind::Identifier && Peek(2).kind == TokenKind::LParen;
        }
        return false;
    }

    bool IsMainFuncStart() const {
        return Peek().kind == TokenKind::KwInt &&
               Peek(1).kind == TokenKind::KwMain &&
               Peek(2).kind == TokenKind::LParen;
    }

    std::unique_ptr<Decl> ParseDecl() {
        auto decl = make_unique<Decl>();
        decl->is_const = Match(TokenKind::KwConst);
        Expect(TokenKind::KwInt);
        decl->defs.push_back(ParseVarDef());
        while (Match(TokenKind::Comma)) {
            decl->defs.push_back(ParseVarDef());
        }
        Expect(TokenKind::Semicolon);
        return decl;
    }

    VarDef ParseVarDef() {
        VarDef def;
        def.name = Expect(TokenKind::Identifier).text;
        while (Match(TokenKind::LBracket)) {
            def.dims.push_back(ParseConstExp());
            Expect(TokenKind::RBracket);
        }
        if (Match(TokenKind::Assign)) {
            def.init = ParseInitVal();
        }
        return def;
    }

    std::unique_ptr<InitVal> ParseInitVal() {
        auto init = make_unique<InitVal>();
        if (!Match(TokenKind::LBrace)) {
            init->is_expr = true;
            init->expr = ParseExp();
            return init;
        }
        if (!Match(TokenKind::RBrace)) {
            init->items.push_back(ParseInitVal());
            while (Match(TokenKind::Comma)) {
                init->items.push_back(ParseInitVal());
            }
            Expect(TokenKind::RBrace);
        }
        return init;
    }

    std::unique_ptr<FuncDef> ParseFuncDef(bool is_main) {
        auto func = make_unique<FuncDef>();
        func->is_main = is_main;
        func->is_void = Match(TokenKind::KwVoid);
        if (!func->is_void) {
            Expect(TokenKind::KwInt);
        }
        if (is_main) {
            Expect(TokenKind::KwMain);
            func->name = "main";
        } else {
            func->name = Expect(TokenKind::Identifier).text;
        }
        Expect(TokenKind::LParen);
        if (!Match(TokenKind::RParen)) {
            func->params = ParseFuncParams();
            Expect(TokenKind::RParen);
        }
        func->block = ParseBlock();
        return func;
    }

    std::unique_ptr<FuncDef> ParseMainFuncDef() {
        return ParseFuncDef(true);
    }

    std::vector<Param> ParseFuncParams() {
        std::vector<Param> params;
        params.push_back(ParseFuncParam());
        while (Match(TokenKind::Comma)) {
            params.push_back(ParseFuncParam());
        }
        return params;
    }

    Param ParseFuncParam() {
        Param param;
        Expect(TokenKind::KwInt);
        param.name = Expect(TokenKind::Identifier).text;
        if (Match(TokenKind::LBracket)) {
            param.is_array = true;
            Expect(TokenKind::RBracket);
            while (Match(TokenKind::LBracket)) {
                param.dims.push_back(ParseConstExp());
                Expect(TokenKind::RBracket);
            }
        }
        return param;
    }

    std::unique_ptr<BlockStmt> ParseBlock() {
        auto block = make_unique<BlockStmt>();
        Expect(TokenKind::LBrace);
        while (!Match(TokenKind::RBrace)) {
            auto item = make_unique<BlockItem>();
            if (Peek().kind == TokenKind::KwConst || IsVarDeclStart()) {
                item->is_decl = true;
                item->decl = ParseDecl();
            } else {
                item->stmt = ParseStmt();
            }
            block->items.push_back(std::move(item));
        }
        return block;
    }

    std::unique_ptr<Stmt> ParseStmt() {
        if (Match(TokenKind::Semicolon)) {
            return make_unique<EmptyStmt>();
        }
        if (Peek().kind == TokenKind::LBrace) {
            return ParseBlock();
        }
        if (Match(TokenKind::KwIf)) {
            auto stmt = make_unique<IfStmt>();
            Expect(TokenKind::LParen);
            stmt->cond = ParseCond();
            Expect(TokenKind::RParen);
            stmt->then_stmt = ParseStmt();
            if (Match(TokenKind::KwElse)) {
                stmt->else_stmt = ParseStmt();
            }
            return stmt;
        }
        if (Match(TokenKind::KwWhile)) {
            auto stmt = make_unique<WhileStmt>();
            Expect(TokenKind::LParen);
            stmt->cond = ParseCond();
            Expect(TokenKind::RParen);
            stmt->body = ParseStmt();
            return stmt;
        }
        if (Match(TokenKind::KwBreak)) {
            Expect(TokenKind::Semicolon);
            return make_unique<BreakStmt>();
        }
        if (Match(TokenKind::KwContinue)) {
            Expect(TokenKind::Semicolon);
            return make_unique<ContinueStmt>();
        }
        if (Match(TokenKind::KwReturn)) {
            auto stmt = make_unique<ReturnStmt>();
            if (!Match(TokenKind::Semicolon)) {
                stmt->expr = ParseExp();
                Expect(TokenKind::Semicolon);
            }
            return stmt;
        }
        if (Match(TokenKind::KwPrintf)) {
            auto stmt = make_unique<PrintfStmt>();
            Expect(TokenKind::LParen);
            stmt->format = Expect(TokenKind::String).text;
            while (Match(TokenKind::Comma)) {
                stmt->args.push_back(ParseExp());
            }
            Expect(TokenKind::RParen);
            Expect(TokenKind::Semicolon);
            return stmt;
        }

        if (Peek().kind == TokenKind::Identifier) {
            // 以标识符开头的语句有歧义：
            //   a = 1;        赋值语句
            //   a = getint(); 输入语句
            //   a + 1;        表达式语句
            // 先尝试解析 LVal；如果后面没有 '='，就回退并按普通表达式解析。
            const size_t saved = pos_;
            auto lval = ParseLVal();
            if (Match(TokenKind::Assign)) {
                if (Match(TokenKind::KwGetInt)) {
                    auto stmt = make_unique<GetIntStmt>();
                    stmt->target.reset(static_cast<LValExpr *>(lval.release()));
                    Expect(TokenKind::LParen);
                    Expect(TokenKind::RParen);
                    Expect(TokenKind::Semicolon);
                    return stmt;
                }
                auto stmt = make_unique<AssignStmt>();
                stmt->target.reset(static_cast<LValExpr *>(lval.release()));
                stmt->value = ParseExp();
                Expect(TokenKind::Semicolon);
                return stmt;
            }
            pos_ = saved;
        }

        auto stmt = make_unique<ExprStmt>();
        stmt->expr = ParseExp();
        Expect(TokenKind::Semicolon);
        return stmt;
    }

    std::unique_ptr<Expr> ParseExp() {
        return ParseAddExp();
    }

    std::unique_ptr<Expr> ParseConstExp() {
        return ParseAddExp();
    }

    std::unique_ptr<Expr> ParseCond() {
        return ParseLOrExp();
    }

    std::unique_ptr<Expr> ParsePrimaryExp() {
        if (Match(TokenKind::LParen)) {
            auto expr = ParseExp();
            Expect(TokenKind::RParen);
            return expr;
        }
        if (Peek().kind == TokenKind::Number) {
            return make_unique<NumberExpr>(Expect(TokenKind::Number).int_value);
        }
        return ParseLVal();
    }

    std::unique_ptr<Expr> ParseLVal() {
        auto lval = make_unique<LValExpr>(Expect(TokenKind::Identifier).text);
        while (Match(TokenKind::LBracket)) {
            lval->indices.push_back(ParseExp());
            Expect(TokenKind::RBracket);
        }
        return lval;
    }

    std::unique_ptr<Expr> ParseUnaryExp() {
        if (Match(TokenKind::Plus)) {
            return make_unique<UnaryExpr>(UnaryOp::Plus, ParseUnaryExp());
        }
        if (Match(TokenKind::Minus)) {
            return make_unique<UnaryExpr>(UnaryOp::Minus, ParseUnaryExp());
        }
        if (Match(TokenKind::Not)) {
            return make_unique<UnaryExpr>(UnaryOp::Not, ParseUnaryExp());
        }
        if (Peek().kind == TokenKind::Identifier && Peek(1).kind == TokenKind::LParen) {
            auto call = make_unique<CallExpr>(Expect(TokenKind::Identifier).text);
            Expect(TokenKind::LParen);
            if (!Match(TokenKind::RParen)) {
                call->args.push_back(ParseExp());
                while (Match(TokenKind::Comma)) {
                    call->args.push_back(ParseExp());
                }
                Expect(TokenKind::RParen);
            }
            return call;
        }
        return ParsePrimaryExp();
    }

    std::unique_ptr<Expr> ParseMulExp() {
        auto expr = ParseUnaryExp();
        while (true) {
            BinaryOp op;
            if (Match(TokenKind::Star)) {
                op = BinaryOp::Mul;
            } else if (Match(TokenKind::Slash)) {
                op = BinaryOp::Div;
            } else if (Match(TokenKind::Percent)) {
                op = BinaryOp::Mod;
            } else {
                break;
            }
            expr = make_unique<BinaryExpr>(op, std::move(expr), ParseUnaryExp());
        }
        return expr;
    }

    std::unique_ptr<Expr> ParseAddExp() {
        auto expr = ParseMulExp();
        while (true) {
            BinaryOp op;
            if (Match(TokenKind::Plus)) {
                op = BinaryOp::Add;
            } else if (Match(TokenKind::Minus)) {
                op = BinaryOp::Sub;
            } else {
                break;
            }
            expr = make_unique<BinaryExpr>(op, std::move(expr), ParseMulExp());
        }
        return expr;
    }

    std::unique_ptr<Expr> ParseRelExp() {
        auto expr = ParseAddExp();
        while (true) {
            BinaryOp op;
            if (Match(TokenKind::Lt)) {
                op = BinaryOp::Lt;
            } else if (Match(TokenKind::Gt)) {
                op = BinaryOp::Gt;
            } else if (Match(TokenKind::Le)) {
                op = BinaryOp::Le;
            } else if (Match(TokenKind::Ge)) {
                op = BinaryOp::Ge;
            } else {
                break;
            }
            expr = make_unique<BinaryExpr>(op, std::move(expr), ParseAddExp());
        }
        return expr;
    }

    std::unique_ptr<Expr> ParseEqExp() {
        auto expr = ParseRelExp();
        while (true) {
            BinaryOp op;
            if (Match(TokenKind::Eq)) {
                op = BinaryOp::Eq;
            } else if (Match(TokenKind::Ne)) {
                op = BinaryOp::Ne;
            } else {
                break;
            }
            expr = make_unique<BinaryExpr>(op, std::move(expr), ParseRelExp());
        }
        return expr;
    }

    std::unique_ptr<Expr> ParseLAndExp() {
        auto expr = ParseEqExp();
        while (Match(TokenKind::AndAnd)) {
            expr = make_unique<BinaryExpr>(BinaryOp::LAnd, std::move(expr), ParseEqExp());
        }
        return expr;
    }

    std::unique_ptr<Expr> ParseLOrExp() {
        auto expr = ParseLAndExp();
        while (Match(TokenKind::OrOr)) {
            expr = make_unique<BinaryExpr>(BinaryOp::LOr, std::move(expr), ParseLAndExp());
        }
        return expr;
    }

    std::vector<Token> tokens_;
    size_t pos_;
};

// 符号表和函数表中保存的语义信息。dims 表示数组形状；is_array_param 用来区分
// 真正的数组对象和“以指针形式传入”的数组形参。
struct TypeInfo {
    bool is_void = false;
    bool is_array_param = false;
    std::vector<int> dims;
};

struct FunctionInfo {
    bool is_void = false;
    std::vector<TypeInfo> params;
};

struct Symbol {
    TypeInfo type;
    bool is_const = false;
    bool is_global = false;
    bool is_param_array_storage = false;
    std::string ir_name;
    // const 值用于编译期求值，例如数组维度、全局初始化和 const 数组元素引用。
    bool has_const_scalar = false;
    int const_scalar = 0;
    std::vector<int> const_values;
};

// 一个 LLVM 基本块。terminated 用来防止在 ret/br 之后继续追加非法指令。
struct BlockIR {
    std::string label;
    std::vector<std::string> instructions;
    bool terminated;

    BlockIR() : terminated(false) {}

    BlockIR(std::string label, std::vector<std::string> instructions, bool terminated)
        : label(std::move(label)), instructions(std::move(instructions)), terminated(terminated) {}
};

class FunctionIRBuilder {
public:
    FunctionIRBuilder(std::string name, std::string ret_type, std::vector<std::pair<std::string, std::string>> params)
        : name_(std::move(name)), ret_type_(std::move(ret_type)), params_(std::move(params)), temp_counter_(0), label_counter_(0), current_block_(0) {
        blocks_.push_back(BlockIR("entry", std::vector<std::string>(), false));
    }

    std::string NewTemp() {
        // LLVM SSA 值只能定义一次；这里生成的临时名只需在当前函数内唯一。
        ++temp_counter_;
        return "%t" + std::to_string(temp_counter_);
    }

    std::string NewLabel(const std::string &prefix) {
        ++label_counter_;
        return prefix + std::to_string(label_counter_);
    }

    int CreateBlock(const std::string &label) {
        blocks_.push_back(BlockIR(label, std::vector<std::string>(), false));
        return static_cast<int>(blocks_.size()) - 1;
    }

    void SetCurrentBlock(int block_index) {
        current_block_ = block_index;
    }

    int CurrentBlock() const {
        return current_block_;
    }

    const std::string &CurrentLabel() const {
        return blocks_[current_block_].label;
    }

    bool CurrentTerminated() const {
        return blocks_[current_block_].terminated;
    }

    void Emit(const std::string &instruction) {
        blocks_[current_block_].instructions.push_back(instruction);
    }

    void Terminate(const std::string &instruction) {
        blocks_[current_block_].instructions.push_back(instruction);
        blocks_[current_block_].terminated = true;
    }

    std::string CreateEntryAlloca(const std::string &type) {
        // 把 alloca 统一放在 entry 块，IR 更规整，也接近 LLVM 后续 mem2reg 等优化的常见输入形态。
        const std::string temp = NewTemp();
        entry_allocas_.push_back(temp + " = alloca " + type);
        return temp;
    }

    std::string Render() const {
        std::ostringstream out;
        out << "define " << ret_type_ << " @" << name_ << "(";
        for (size_t i = 0; i < params_.size(); ++i) {
            if (i != 0) {
                out << ", ";
            }
            out << params_[i].first << " " << params_[i].second;
        }
        out << ") {\n";
        for (size_t i = 0; i < blocks_.size(); ++i) {
            out << blocks_[i].label << ":\n";
            if (i == 0) {
                for (const auto &inst : entry_allocas_) {
                    out << "  " << inst << "\n";
                }
            }
            for (const auto &inst : blocks_[i].instructions) {
                out << "  " << inst << "\n";
            }
        }
        out << "}\n";
        return out.str();
    }

private:
    std::string name_;
    std::string ret_type_;
    std::vector<std::pair<std::string, std::string>> params_;
    int temp_counter_;
    int label_counter_;
    int current_block_;
    std::vector<std::string> entry_allocas_;
    std::vector<BlockIR> blocks_;
};

int Product(const std::vector<int> &dims, size_t start = 0) {
    int result = 1;
    for (size_t i = start; i < dims.size(); ++i) {
        result *= dims[i];
    }
    return result;
}

std::string Join(const std::vector<std::string> &items, const std::string &sep) {
    std::ostringstream out;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i != 0) {
            out << sep;
        }
        out << items[i];
    }
    return out.str();
}

std::string ArrayType(const std::vector<int> &dims) {
    // LLVM 中 int a[2][3] 写作 [2 x [3 x i32]]，所以从内向外拼数组类型。
    std::string type = "i32";
    for (auto it = dims.rbegin(); it != dims.rend(); ++it) {
        type = "[" + std::to_string(*it) + " x " + type + "]";
    }
    return type;
}

std::string ObjectType(const std::vector<int> &dims) {
    return dims.empty() ? "i32" : ArrayType(dims);
}

std::vector<int> UnflattenIndex(int linear_index, const std::vector<int> &dims) {
    // 把行优先的一维初始化下标还原成多维下标，便于局部数组初始化时用 GEP 存每个元素。
    std::vector<int> indices(dims.size(), 0);
    int value = linear_index;
    for (int i = static_cast<int>(dims.size()) - 1; i >= 0; --i) {
        indices[static_cast<size_t>(i)] = value % dims[static_cast<size_t>(i)];
        value /= dims[static_cast<size_t>(i)];
    }
    return indices;
}

bool AllZero(const std::vector<int> &values) {
    return std::all_of(values.begin(), values.end(), [](int value) { return value == 0; });
}

class CodeGenerator {
public:
    explicit CodeGenerator(const Program &program) : program_(program), current_function_(nullptr) {
        // scopes_[0] 是全局作用域。函数/语句块作用域压在后面，查找时从内向外搜索。
        scopes_.push_back({});
    }

    std::string GenerateModule() {
        CollectFunctionInfo();
        EmitBuiltins();
        EmitGlobals();
        EmitFunctions();

        std::ostringstream out;
        for (const auto &line : module_lines_) {
            out << line << "\n";
        }
        return out.str();
    }

private:
    struct LValueResult {
        // ptr 是当前 LVal 对应的 LLVM 地址。raw_remaining_dims 为空表示 ptr 指向 i32 标量；
        // 非空表示它仍是数组片段，可作为数组实参继续传递。
        std::string ptr;
        std::vector<int> raw_remaining_dims;
        bool base_from_param;

        LValueResult() : base_from_param(false) {}

        LValueResult(std::string ptr, std::vector<int> raw_remaining_dims, bool base_from_param)
            : ptr(std::move(ptr)),
              raw_remaining_dims(std::move(raw_remaining_dims)),
              base_from_param(base_from_param) {}
    };

    void CollectFunctionInfo() {
        // 函数调用可能出现在被调函数定义之前，因此先收集所有函数签名再生成函数体。
        for (const auto &func : program_.functions) {
            function_table_[func->name] = BuildFunctionInfo(*func);
        }
        function_table_[program_.main_func->name] = BuildFunctionInfo(*program_.main_func);
    }

    FunctionInfo BuildFunctionInfo(const FuncDef &func) {
        FunctionInfo info;
        info.is_void = func.is_void;
        for (const auto &param : func.params) {
            TypeInfo type;
            type.is_void = false;
            type.is_array_param = param.is_array;
            for (const auto &dim : param.dims) {
                type.dims.push_back(EvalConstExpr(dim.get()));
            }
            info.params.push_back(type);
        }
        return info;
    }

    void EmitBuiltins() {
        // 源语言有 getint/printf。这里用 libc 的 scanf/printf/putchar 包装出辅助函数，
        // 让生成的 LLVM IR 可以直接交给 lli 运行。
        module_lines_.push_back("declare i32 @printf(i8*, ...)");
        module_lines_.push_back("declare i32 @scanf(i8*, ...)");
        module_lines_.push_back("declare i32 @putchar(i32)");
        module_lines_.push_back("@.fmt.read = private unnamed_addr constant [3 x i8] c\"%d\\00\"");
        module_lines_.push_back("@.fmt.write = private unnamed_addr constant [3 x i8] c\"%d\\00\"");
        module_lines_.push_back("define i32 @getint() {");
        module_lines_.push_back("entry:");
        module_lines_.push_back("  %t1 = alloca i32");
        module_lines_.push_back("  %t2 = call i32 (i8*, ...) @scanf(i8* getelementptr inbounds ([3 x i8], [3 x i8]* @.fmt.read, i32 0, i32 0), i32* %t1)");
        module_lines_.push_back("  %t3 = load i32, i32* %t1");
        module_lines_.push_back("  ret i32 %t3");
        module_lines_.push_back("}");
        module_lines_.push_back("define void @putint(i32 %x) {");
        module_lines_.push_back("entry:");
        module_lines_.push_back("  %t1 = call i32 (i8*, ...) @printf(i8* getelementptr inbounds ([3 x i8], [3 x i8]* @.fmt.write, i32 0, i32 0), i32 %x)");
        module_lines_.push_back("  ret void");
        module_lines_.push_back("}");
        module_lines_.push_back("define void @putch(i32 %x) {");
        module_lines_.push_back("entry:");
        module_lines_.push_back("  %t1 = call i32 @putchar(i32 %x)");
        module_lines_.push_back("  ret void");
        module_lines_.push_back("}");
        module_lines_.push_back("");
    }

    void EmitGlobals() {
        for (const auto &decl : program_.globals) {
            EmitDecl(*decl, true);
        }
        if (!module_lines_.empty() && module_lines_.back() != "") {
            module_lines_.push_back("");
        }
    }

    void EmitFunctions() {
        for (const auto &func : program_.functions) {
            EmitFunction(*func);
            module_lines_.push_back("");
        }
        EmitFunction(*program_.main_func);
    }

    void EmitFunction(const FuncDef &func) {
        std::vector<std::pair<std::string, std::string>> params;
        std::vector<TypeInfo> param_types;
        for (size_t i = 0; i < func.params.size(); ++i) {
            const TypeInfo type = MakeParamType(func.params[i]);
            param_types.push_back(type);
            params.push_back({LLVMParamType(type), "%arg" + std::to_string(i)});
        }

        FunctionIRBuilder builder(func.name, func.is_void ? "void" : "i32", params);
        current_function_ = &builder;
        break_labels_.clear();
        continue_labels_.clear();

        EnterScope();
        for (size_t i = 0; i < func.params.size(); ++i) {
            // 形参进来时是 SSA 值；先存入栈槽后，形参和局部变量都能统一按“地址”查表。
            const TypeInfo &type = param_types[i];
            Symbol symbol;
            symbol.type = type;
            symbol.is_const = false;
            symbol.is_global = false;
            symbol.is_param_array_storage = type.is_array_param;
            symbol.ir_name = builder.CreateEntryAlloca(LLVMParamType(type));
            builder.Emit("store " + LLVMParamType(type) + " %arg" + std::to_string(i) + ", " +
                         LLVMParamType(type) + "* " + symbol.ir_name);
            scopes_.back()[func.params[i].name] = symbol;
        }

        EmitBlock(*func.block, false);

        if (!builder.CurrentTerminated()) {
            if (func.is_void) {
                builder.Terminate("ret void");
            } else {
                builder.Terminate("ret i32 0");
            }
        }
        ExitScope();

        module_lines_.push_back(builder.Render());
        current_function_ = nullptr;
    }

    void EmitDecl(const Decl &decl, bool is_global_scope) {
        for (const auto &def : decl.defs) {
            // 本文法中的数组维度都是常量表达式。
            std::vector<int> dims;
            for (const auto &dim : def.dims) {
                dims.push_back(EvalConstExpr(dim.get()));
            }

            TypeInfo type;
            type.dims = dims;

            Symbol symbol;
            symbol.type = type;
            symbol.is_const = decl.is_const;
            symbol.is_global = is_global_scope;
            symbol.is_param_array_storage = false;

            if (is_global_scope) {
                // LLVM 全局定义的初始化必须是常量，因此全局初始化表达式在编译期求值。
                symbol.ir_name = "@" + def.name;
                if (dims.empty()) {
                    int value = 0;
                    if (def.init != nullptr) {
                        value = EvalConstInitScalar(*def.init);
                    }
                    if (decl.is_const) {
                        symbol.has_const_scalar = true;
                        symbol.const_scalar = value;
                    }
                    module_lines_.push_back(symbol.ir_name + " = " +
                                            std::string(decl.is_const ? "constant " : "global ") +
                                            "i32 " + std::to_string(value));
                } else {
                    std::vector<int> values(Product(dims), 0);
                    if (def.init != nullptr) {
                        FlattenConstInit(*def.init, dims, values);
                    }
                    if (decl.is_const) {
                        symbol.const_values = values;
                    }
                    module_lines_.push_back(symbol.ir_name + " = " +
                                            std::string(decl.is_const ? "constant " : "global ") +
                                            BuildGlobalArrayInit(dims, values));
                }
            } else {
                // 局部对象在函数 entry 块分配；非常量局部初始化通过运行期 store 完成。
                symbol.ir_name = current_function_->CreateEntryAlloca(ObjectType(dims));
                if (decl.is_const && dims.empty() && def.init != nullptr) {
                    symbol.has_const_scalar = true;
                    symbol.const_scalar = EvalConstInitScalar(*def.init);
                }
                if (decl.is_const && !dims.empty() && def.init != nullptr) {
                    symbol.const_values.assign(Product(dims), 0);
                    FlattenConstInit(*def.init, dims, symbol.const_values);
                }
                if (dims.empty()) {
                    if (def.init != nullptr) {
                        const std::string value = EmitScalarExpr(def.init->expr.get());
                        current_function_->Emit("store i32 " + value + ", i32* " + symbol.ir_name);
                    }
                } else if (def.init != nullptr) {
                    std::vector<const Expr *> flat(Product(dims), nullptr);
                    FlattenRuntimeInit(*def.init, dims, flat);
                    for (size_t index = 0; index < flat.size(); ++index) {
                        const std::vector<int> indices = UnflattenIndex(static_cast<int>(index), dims);
                        const std::string ptr = EmitNormalArrayElementPtr(symbol.ir_name, dims, indices);
                        std::string value = "0";
                        if (flat[index] != nullptr) {
                            value = EmitScalarExpr(flat[index]);
                        }
                        current_function_->Emit("store i32 " + value + ", i32* " + ptr);
                    }
                }
            }

            scopes_.back()[def.name] = symbol;
        }
    }

    int EvalConstInitScalar(const InitVal &init) {
        if (!init.is_expr || init.expr == nullptr) {
            throw std::runtime_error("Expected scalar constant initializer");
        }
        return EvalConstExpr(init.expr.get());
    }

    std::string BuildGlobalArrayInit(const std::vector<int> &dims, const std::vector<int> &values) {
        if (AllZero(values)) {
            return ArrayType(dims) + " zeroinitializer";
        }
        size_t index = 0;
        return BuildGlobalArrayInitRec(dims, values, 0, index);
    }

    std::string BuildGlobalArrayInitRec(const std::vector<int> &dims, const std::vector<int> &values, size_t level, size_t &index) {
        if (level == dims.size()) {
            return "i32 " + std::to_string(values[index++]);
        }
        std::vector<std::string> parts;
        for (int i = 0; i < dims[level]; ++i) {
            parts.push_back(BuildGlobalArrayInitRec(dims, values, level + 1, index));
        }
        return ArrayType(std::vector<int>(dims.begin() + static_cast<long>(level), dims.end())) +
               " [" + Join(parts, ", ") + "]";
    }

    void FlattenConstInit(const InitVal &init, const std::vector<int> &dims, std::vector<int> &values) {
        std::vector<const Expr *> flat(values.size(), nullptr);
        FlattenRuntimeInit(init, dims, flat);
        for (size_t i = 0; i < flat.size(); ++i) {
            if (flat[i] != nullptr) {
                values[i] = EvalConstExpr(flat[i]);
            }
        }
    }

    void FlattenRuntimeInit(const InitVal &init, const std::vector<int> &dims, std::vector<const Expr *> &flat) {
        if (dims.empty()) {
            if (!init.is_expr || init.expr == nullptr) {
                throw std::runtime_error("Invalid scalar initializer");
            }
            flat[0] = init.expr.get();
            return;
        }
        int cursor = 0;
        FlattenInitRec(init, dims, 0, 0, Product(dims), cursor, flat);
    }

    void FlattenInitRec(const InitVal &init,
                        const std::vector<int> &dims,
                        size_t level,
                        int begin,
                        int end,
                        int &cursor,
                        std::vector<const Expr *> &flat) {
        // SysY/C 的大括号初始化按行优先展开。嵌套大括号从下一个对齐的子数组边界开始；
        // 省略的元素保持默认 0/null。
        if (init.is_expr) {
            if (cursor < end) {
                flat[static_cast<size_t>(cursor)] = init.expr.get();
                ++cursor;
            }
            return;
        }

        const int block_size = (level + 1 < dims.size()) ? Product(dims, level + 1) : 1;
        int local = cursor;
        for (const auto &child : init.items) {
            if (local >= end) {
                break;
            }
            if (child->is_expr) {
                flat[static_cast<size_t>(local)] = child->expr.get();
                ++local;
                continue;
            }
            if (level + 1 >= dims.size()) {
                FlattenInitRec(*child, dims, level + 1, local, end, local, flat);
                continue;
            }
            const int aligned = begin + ((local - begin + block_size - 1) / block_size) * block_size;
            if (aligned >= end) {
                break;
            }
            int sub_cursor = aligned;
            FlattenInitRec(*child, dims, level + 1, aligned, std::min(aligned + block_size, end), sub_cursor, flat);
            local = aligned + block_size;
        }
        cursor = local;
    }

    TypeInfo MakeParamType(const Param &param) {
        TypeInfo type;
        type.is_array_param = param.is_array;
        for (const auto &dim : param.dims) {
            type.dims.push_back(EvalConstExpr(dim.get()));
        }
        return type;
    }

    std::string LLVMParamType(const TypeInfo &type) const {
        if (type.is_void) {
            return "void";
        }
        if (!type.is_array_param) {
            return type.dims.empty() ? "i32" : ArrayType(type.dims);
        }
        return type.dims.empty() ? "i32*" : ArrayType(type.dims) + "*";
    }

    void EmitBlock(const BlockStmt &block, bool create_scope) {
        // create_scope 为 true 时表示这是普通花括号块，需要新建作用域；
        // 函数体最外层作用域已经在 EmitFunction 中创建，所以那里传 false。
        if (create_scope) {
            EnterScope();
        }
        for (const auto &item : block.items) {
            if (item->is_decl) {
                EmitDecl(*item->decl, false);
            } else if (!current_function_->CurrentTerminated()) {
                EmitStmt(*item->stmt);
            }
        }
        if (create_scope) {
            ExitScope();
        }
    }

    void EmitStmt(const Stmt &stmt) {
        // 语句生成基本对应控制流图构造：顺序语句追加指令，if/while 创建新基本块，
        // break/continue/return 负责结束当前基本块。
        switch (stmt.kind) {
            case StmtKind::Assign: {
                const auto &assign = static_cast<const AssignStmt &>(stmt);
                const std::string ptr = EmitScalarLValue(*assign.target);
                const std::string value = EmitScalarExpr(assign.value.get());
                current_function_->Emit("store i32 " + value + ", i32* " + ptr);
                return;
            }
            case StmtKind::Expr: {
                const auto &expr_stmt = static_cast<const ExprStmt &>(stmt);
                if (expr_stmt.expr != nullptr) {
                    if (expr_stmt.expr->kind == ExprKind::Call &&
                        function_table_[static_cast<const CallExpr *>(expr_stmt.expr.get())->callee].is_void) {
                        EmitVoidCall(*static_cast<const CallExpr *>(expr_stmt.expr.get()));
                    } else {
                        EmitScalarExpr(expr_stmt.expr.get());
                    }
                }
                return;
            }
            case StmtKind::Empty:
                return;
            case StmtKind::Block:
                EmitBlock(static_cast<const BlockStmt &>(stmt), true);
                return;
            case StmtKind::If: {
                const auto &if_stmt = static_cast<const IfStmt &>(stmt);
                // if 的条件块跳到 then 或 else/end；then/else 执行完后再汇合到 end。
                const std::string then_label = current_function_->NewLabel("if.then");
                const std::string end_label = current_function_->NewLabel("if.end");
                const std::string else_label = if_stmt.else_stmt ? current_function_->NewLabel("if.else") : end_label;
                EmitCond(if_stmt.cond.get(), then_label, else_label);

                const int then_block = current_function_->CreateBlock(then_label);
                current_function_->SetCurrentBlock(then_block);
                EmitStmt(*if_stmt.then_stmt);
                if (!current_function_->CurrentTerminated()) {
                    current_function_->Terminate("br label %" + end_label);
                }

                if (if_stmt.else_stmt) {
                    const int else_block = current_function_->CreateBlock(else_label);
                    current_function_->SetCurrentBlock(else_block);
                    EmitStmt(*if_stmt.else_stmt);
                    if (!current_function_->CurrentTerminated()) {
                        current_function_->Terminate("br label %" + end_label);
                    }
                }

                const int end_block = current_function_->CreateBlock(end_label);
                current_function_->SetCurrentBlock(end_block);
                return;
            }
            case StmtKind::While: {
                const auto &while_stmt = static_cast<const WhileStmt &>(stmt);
                // while 拆成 cond/body/end 三个区域。continue 回到 cond，break 跳到 end。
                const std::string cond_label = current_function_->NewLabel("while.cond");
                const std::string body_label = current_function_->NewLabel("while.body");
                const std::string end_label = current_function_->NewLabel("while.end");

                if (!current_function_->CurrentTerminated()) {
                    current_function_->Terminate("br label %" + cond_label);
                }

                const int cond_block = current_function_->CreateBlock(cond_label);
                current_function_->SetCurrentBlock(cond_block);
                EmitCond(while_stmt.cond.get(), body_label, end_label);

                break_labels_.push_back(end_label);
                continue_labels_.push_back(cond_label);

                const int body_block = current_function_->CreateBlock(body_label);
                current_function_->SetCurrentBlock(body_block);
                EmitStmt(*while_stmt.body);
                if (!current_function_->CurrentTerminated()) {
                    current_function_->Terminate("br label %" + cond_label);
                }

                break_labels_.pop_back();
                continue_labels_.pop_back();

                const int end_block = current_function_->CreateBlock(end_label);
                current_function_->SetCurrentBlock(end_block);
                return;
            }
            case StmtKind::Break:
                current_function_->Terminate("br label %" + break_labels_.back());
                return;
            case StmtKind::Continue:
                current_function_->Terminate("br label %" + continue_labels_.back());
                return;
            case StmtKind::Return: {
                const auto &return_stmt = static_cast<const ReturnStmt &>(stmt);
                if (return_stmt.expr != nullptr) {
                    current_function_->Terminate("ret i32 " + EmitScalarExpr(return_stmt.expr.get()));
                } else {
                    current_function_->Terminate("ret void");
                }
                return;
            }
            case StmtKind::GetInt: {
                const auto &getint_stmt = static_cast<const GetIntStmt &>(stmt);
                const std::string ptr = EmitScalarLValue(*getint_stmt.target);
                const std::string temp = current_function_->NewTemp();
                current_function_->Emit(temp + " = call i32 @getint()");
                current_function_->Emit("store i32 " + temp + ", i32* " + ptr);
                return;
            }
            case StmtKind::Printf: {
                const auto &printf_stmt = static_cast<const PrintfStmt &>(stmt);
                EmitPrintf(printf_stmt);
                return;
            }
        }
    }

    void EmitPrintf(const PrintfStmt &stmt) {
        // 题目只要求 %d 和普通字符。把 printf 拆成 putint/putch，避免生成复杂格式串。
        size_t arg_index = 0;
        for (size_t i = 0; i < stmt.format.size(); ++i) {
            if (stmt.format[i] == '%' && i + 1 < stmt.format.size() && stmt.format[i + 1] == 'd') {
                const std::string value = EmitScalarExpr(stmt.args[arg_index++].get());
                current_function_->Emit("call void @putint(i32 " + value + ")");
                ++i;
                continue;
            }
            const int code = static_cast<unsigned char>(stmt.format[i]);
            current_function_->Emit("call void @putch(i32 " + std::to_string(code) + ")");
        }
    }

    void EmitVoidCall(const CallExpr &call) {
        // void 调用没有返回值，只需要发出 call 指令。
        const FunctionInfo &info = function_table_.at(call.callee);
        std::vector<std::string> args;
        for (size_t i = 0; i < call.args.size(); ++i) {
            if (info.params[i].is_array_param) {
                args.push_back(LLVMParamType(info.params[i]) + " " + EmitArrayArgument(call.args[i].get()));
            } else {
                args.push_back("i32 " + EmitScalarExpr(call.args[i].get()));
            }
        }
        current_function_->Emit("call void @" + call.callee + "(" + Join(args, ", ") + ")");
    }

    std::string EmitCallValue(const CallExpr &call) {
        // int 函数调用会产生一个 i32 结果，因此分配临时 SSA 名返回给上层表达式。
        const FunctionInfo &info = function_table_.at(call.callee);
        std::vector<std::string> args;
        for (size_t i = 0; i < call.args.size(); ++i) {
            if (info.params[i].is_array_param) {
                args.push_back(LLVMParamType(info.params[i]) + " " + EmitArrayArgument(call.args[i].get()));
            } else {
                args.push_back("i32 " + EmitScalarExpr(call.args[i].get()));
            }
        }
        const std::string temp = current_function_->NewTemp();
        current_function_->Emit(temp + " = call i32 @" + call.callee + "(" + Join(args, ", ") + ")");
        return temp;
    }

    std::string EmitScalarExpr(const Expr *expr) {
        // 返回一个 LLVM i32 值：可能是立即数 "3"，也可能是临时名 "%t5"。
        // 注意 && 和 || 不能在这里当普通二元运算处理，否则会破坏短路求值。
        switch (expr->kind) {
            case ExprKind::Number:
                return std::to_string(static_cast<const NumberExpr *>(expr)->value);
            case ExprKind::LVal: {
                const std::string ptr = EmitScalarLValue(*static_cast<const LValExpr *>(expr));
                const std::string temp = current_function_->NewTemp();
                current_function_->Emit(temp + " = load i32, i32* " + ptr);
                return temp;
            }
            case ExprKind::Unary: {
                const auto *unary = static_cast<const UnaryExpr *>(expr);
                const std::string operand = EmitScalarExpr(unary->operand.get());
                if (unary->op == UnaryOp::Plus) {
                    return operand;
                }
                if (unary->op == UnaryOp::Minus) {
                    const std::string temp = current_function_->NewTemp();
                    current_function_->Emit(temp + " = sub i32 0, " + operand);
                    return temp;
                }
                const std::string cmp = current_function_->NewTemp();
                const std::string temp = current_function_->NewTemp();
                current_function_->Emit(cmp + " = icmp eq i32 " + operand + ", 0");
                current_function_->Emit(temp + " = zext i1 " + cmp + " to i32");
                return temp;
            }
            case ExprKind::Binary: {
                const auto *binary = static_cast<const BinaryExpr *>(expr);
                // 普通算术/比较表达式会先计算左右操作数；逻辑短路表达式由 EmitCond 处理。
                const std::string lhs = EmitScalarExpr(binary->lhs.get());
                const std::string rhs = EmitScalarExpr(binary->rhs.get());
                std::string op;
                bool comparison = false;
                switch (binary->op) {
                    case BinaryOp::Mul:
                        op = "mul";
                        break;
                    case BinaryOp::Div:
                        op = "sdiv";
                        break;
                    case BinaryOp::Mod:
                        op = "srem";
                        break;
                    case BinaryOp::Add:
                        op = "add";
                        break;
                    case BinaryOp::Sub:
                        op = "sub";
                        break;
                    case BinaryOp::Lt:
                        op = "icmp slt";
                        comparison = true;
                        break;
                    case BinaryOp::Gt:
                        op = "icmp sgt";
                        comparison = true;
                        break;
                    case BinaryOp::Le:
                        op = "icmp sle";
                        comparison = true;
                        break;
                    case BinaryOp::Ge:
                        op = "icmp sge";
                        comparison = true;
                        break;
                    case BinaryOp::Eq:
                        op = "icmp eq";
                        comparison = true;
                        break;
                    case BinaryOp::Ne:
                        op = "icmp ne";
                        comparison = true;
                        break;
                    case BinaryOp::LAnd:
                    case BinaryOp::LOr:
                        throw std::runtime_error("Logical operators should be emitted via EmitCond");
                }
                if (!comparison) {
                    const std::string temp = current_function_->NewTemp();
                    current_function_->Emit(temp + " = " + op + " i32 " + lhs + ", " + rhs);
                    return temp;
                }
                const std::string cmp = current_function_->NewTemp();
                const std::string temp = current_function_->NewTemp();
                // LLVM 的 icmp 结果是 i1；源语言表达式值按 int 使用，所以扩展成 i32。
                current_function_->Emit(cmp + " = " + op + " i32 " + lhs + ", " + rhs);
                current_function_->Emit(temp + " = zext i1 " + cmp + " to i32");
                return temp;
            }
            case ExprKind::Call: {
                const auto *call = static_cast<const CallExpr *>(expr);
                const FunctionInfo &info = function_table_.at(call->callee);
                if (info.is_void) {
                    EmitVoidCall(*call);
                    return "0";
                }
                return EmitCallValue(*call);
            }
        }
        throw std::runtime_error("Unhandled expression");
    }

    void EmitCond(const Expr *expr, const std::string &true_label, const std::string &false_label) {
        // 条件表达式直接生成跳转，而不是先求出一个普通 i32 值。
        // 这样 a && b / a || b 的右侧只会在需要时进入对应基本块求值。
        if (expr->kind == ExprKind::Binary) {
            const auto *binary = static_cast<const BinaryExpr *>(expr);
            if (binary->op == BinaryOp::LOr) {
                const std::string rhs_label = current_function_->NewLabel("lor.rhs");
                EmitCond(binary->lhs.get(), true_label, rhs_label);
                const int rhs_block = current_function_->CreateBlock(rhs_label);
                current_function_->SetCurrentBlock(rhs_block);
                EmitCond(binary->rhs.get(), true_label, false_label);
                return;
            }
            if (binary->op == BinaryOp::LAnd) {
                const std::string rhs_label = current_function_->NewLabel("land.rhs");
                EmitCond(binary->lhs.get(), rhs_label, false_label);
                const int rhs_block = current_function_->CreateBlock(rhs_label);
                current_function_->SetCurrentBlock(rhs_block);
                EmitCond(binary->rhs.get(), true_label, false_label);
                return;
            }
        }
        const std::string value = EmitScalarExpr(expr);
        const std::string cmp = current_function_->NewTemp();
        current_function_->Emit(cmp + " = icmp ne i32 " + value + ", 0");
        current_function_->Terminate("br i1 " + cmp + ", label %" + true_label + ", label %" + false_label);
    }

    std::string EmitScalarLValue(const LValExpr &lval) {
        // 赋值左边和普通变量读取都需要先得到“标量地址”。如果剩余维度非空，
        // 说明拿到的是数组或数组片段，不能当 i32 标量使用。
        LValueResult result = EmitLValueRaw(lval);
        if (!result.raw_remaining_dims.empty()) {
            throw std::runtime_error("Expected scalar lvalue");
        }
        return result.ptr;
    }

    LValueResult EmitLValueRaw(const LValExpr &lval) {
        // 统一处理变量、普通数组和数组形参的地址计算。LLVM 的数组对象和数组形参
        // 类型不同：前者是 [N x ...]*，后者已经是指向首元素/子数组的指针。
        const Symbol &symbol = LookupSymbol(lval.name);
        if (!symbol.type.is_array_param) {
            if (symbol.type.dims.empty()) {
                return {symbol.ir_name, {}, false};
            }
            std::vector<std::string> indices;
            // 普通数组 GEP 的第一个 0 表示“从整个数组对象的起点进入”。
            indices.push_back("0");
            for (const auto &index_expr : lval.indices) {
                indices.push_back(EmitScalarExpr(index_expr.get()));
            }
            if (indices.size() == 1) {
                return {symbol.ir_name, symbol.type.dims, false};
            }
            const std::string temp = current_function_->NewTemp();
            current_function_->Emit(temp + " = getelementptr " + ArrayType(symbol.type.dims) + ", " +
                                    ArrayType(symbol.type.dims) + "* " + symbol.ir_name + ", i32 " +
                                    Join(indices, ", i32 "));
            std::vector<int> remaining(symbol.type.dims.begin() + static_cast<long>(lval.indices.size()), symbol.type.dims.end());
            return {temp, remaining, false};
        }

        const std::string base = current_function_->NewTemp();
        // 数组形参在函数内先存到了栈槽里；使用前要 load 出真正传入的指针。
        current_function_->Emit(base + " = load " + LLVMParamType(symbol.type) + ", " +
                                LLVMParamType(symbol.type) + "* " + symbol.ir_name);
        if (lval.indices.empty()) {
            return {base, symbol.type.dims, true};
        }

        if (symbol.type.dims.empty()) {
            const std::string temp = current_function_->NewTemp();
            current_function_->Emit(temp + " = getelementptr i32, i32* " + base + ", i32 " +
                                    EmitScalarExpr(lval.indices[0].get()));
            return {temp, {}, true};
        }

        std::string current_ptr = base;
        std::vector<int> raw_remaining = symbol.type.dims;

        const std::string first = current_function_->NewTemp();
        current_function_->Emit(first + " = getelementptr " + ArrayType(symbol.type.dims) + ", " +
                                ArrayType(symbol.type.dims) + "* " + base + ", i32 " +
                                EmitScalarExpr(lval.indices[0].get()));
        current_ptr = first;

        for (size_t i = 1; i < lval.indices.size(); ++i) {
            const std::string temp = current_function_->NewTemp();
            current_function_->Emit(temp + " = getelementptr " + ArrayType(raw_remaining) + ", " +
                                    ArrayType(raw_remaining) + "* " + current_ptr + ", i32 0, i32 " +
                                    EmitScalarExpr(lval.indices[i].get()));
            current_ptr = temp;
            raw_remaining.erase(raw_remaining.begin());
        }

        std::vector<int> remaining;
        if (lval.indices.size() <= symbol.type.dims.size()) {
            remaining.assign(symbol.type.dims.begin() + static_cast<long>(lval.indices.size() - 1), symbol.type.dims.end());
        }
        if (lval.indices.size() == symbol.type.dims.size() + 1) {
            remaining.clear();
        }
        return {current_ptr, remaining, true};
    }

    std::string EmitArrayArgument(const Expr *expr) {
        // 函数数组实参必须是 LVal，并且求地址后仍保留至少一维数组信息。
        if (expr->kind != ExprKind::LVal) {
            throw std::runtime_error("Array argument must be an lvalue expression");
        }
        const auto &lval = *static_cast<const LValExpr *>(expr);
        const Symbol &symbol = LookupSymbol(lval.name);
        LValueResult value = EmitLValueRaw(lval);
        if (value.raw_remaining_dims.empty()) {
            throw std::runtime_error("Expected array argument");
        }

        if (value.base_from_param && lval.indices.empty()) {
            return value.ptr;
        }

        const std::string temp = current_function_->NewTemp();
        // 传普通数组或数组片段时，要取其首元素地址作为实参指针。
        current_function_->Emit(temp + " = getelementptr " + ArrayType(value.raw_remaining_dims) + ", " +
                                ArrayType(value.raw_remaining_dims) + "* " + value.ptr + ", i32 0, i32 0");
        (void)symbol;
        return temp;
    }

    std::string EmitNormalArrayElementPtr(const std::string &base_ptr,
                                          const std::vector<int> &dims,
                                          const std::vector<int> &indices) {
        const std::string temp = current_function_->NewTemp();
        std::vector<std::string> all_indices;
        all_indices.push_back("0");
        for (int index : indices) {
            all_indices.push_back(std::to_string(index));
        }
        current_function_->Emit(temp + " = getelementptr " + ArrayType(dims) + ", " + ArrayType(dims) +
                                "* " + base_ptr + ", i32 " + Join(all_indices, ", i32 "));
        return temp;
    }

    int EvalConstExpr(const Expr *expr) const {
        // 编译期常量求值用于 const、数组维度和全局初始化。评测程序合法，
        // 因此遇到非常量表达式直接抛错即可暴露实现问题。
        switch (expr->kind) {
            case ExprKind::Number:
                return static_cast<const NumberExpr *>(expr)->value;
            case ExprKind::Unary: {
                const auto *unary = static_cast<const UnaryExpr *>(expr);
                const int operand = EvalConstExpr(unary->operand.get());
                switch (unary->op) {
                    case UnaryOp::Plus:
                        return operand;
                    case UnaryOp::Minus:
                        return -operand;
                    case UnaryOp::Not:
                        return operand == 0 ? 1 : 0;
                }
                break;
            }
            case ExprKind::Binary: {
                const auto *binary = static_cast<const BinaryExpr *>(expr);
                const int lhs = EvalConstExpr(binary->lhs.get());
                const int rhs = EvalConstExpr(binary->rhs.get());
                switch (binary->op) {
                    case BinaryOp::Mul:
                        return lhs * rhs;
                    case BinaryOp::Div:
                        return lhs / rhs;
                    case BinaryOp::Mod:
                        return lhs % rhs;
                    case BinaryOp::Add:
                        return lhs + rhs;
                    case BinaryOp::Sub:
                        return lhs - rhs;
                    case BinaryOp::Lt:
                        return lhs < rhs ? 1 : 0;
                    case BinaryOp::Gt:
                        return lhs > rhs ? 1 : 0;
                    case BinaryOp::Le:
                        return lhs <= rhs ? 1 : 0;
                    case BinaryOp::Ge:
                        return lhs >= rhs ? 1 : 0;
                    case BinaryOp::Eq:
                        return lhs == rhs ? 1 : 0;
                    case BinaryOp::Ne:
                        return lhs != rhs ? 1 : 0;
                    case BinaryOp::LAnd:
                        return (lhs != 0 && rhs != 0) ? 1 : 0;
                    case BinaryOp::LOr:
                        return (lhs != 0 || rhs != 0) ? 1 : 0;
                }
                break;
            }
            case ExprKind::LVal: {
                const auto *lval = static_cast<const LValExpr *>(expr);
                const Symbol &symbol = LookupSymbol(lval->name);
                if (symbol.type.dims.empty()) {
                    if (!symbol.has_const_scalar) {
                        throw std::runtime_error("Expected constant scalar");
                    }
                    return symbol.const_scalar;
                }
                if (symbol.const_values.empty()) {
                    throw std::runtime_error("Expected constant array");
                }
                int flat_index = 0;
                for (size_t i = 0; i < lval->indices.size(); ++i) {
                    // 多维 const 数组按行优先映射到一维 const_values。
                    const int index = EvalConstExpr(lval->indices[i].get());
                    flat_index = flat_index * symbol.type.dims[i] + index;
                }
                return symbol.const_values[static_cast<size_t>(flat_index)];
            }
            case ExprKind::Call:
                throw std::runtime_error("Function call is not a constant expression");
        }
        throw std::runtime_error("Unhandled constant expression");
    }

    const Symbol &LookupSymbol(const std::string &name) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            const auto found = it->find(name);
            if (found != it->end()) {
                return found->second;
            }
        }
        throw std::runtime_error("Undefined symbol: " + name);
    }

    void EnterScope() {
        scopes_.push_back({});
    }

    void ExitScope() {
        scopes_.pop_back();
    }

    const Program &program_;
    std::vector<std::string> module_lines_;
    std::unordered_map<std::string, FunctionInfo> function_table_;
    std::vector<std::unordered_map<std::string, Symbol>> scopes_;
    FunctionIRBuilder *current_function_;
    std::vector<std::string> break_labels_;
    std::vector<std::string> continue_labels_;
};

std::string ReadFile(const std::string &path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Failed to open " + path);
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

void WriteFile(const std::string &path, const std::string &content) {
    std::ofstream out(path);
    if (!out.is_open()) {
        throw std::runtime_error("Failed to write " + path);
    }
    out << content;
}

}  // namespace

int main() {
    try {
        const std::string source = ReadFile("testfile.txt");
        Lexer lexer(source);
        Parser parser(lexer.Tokenize());
        const Program program = parser.ParseProgram();
        CodeGenerator generator(program);
        WriteFile("output.ll", generator.GenerateModule());
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << ex.what() << "\n";
        return 1;
    }
}
