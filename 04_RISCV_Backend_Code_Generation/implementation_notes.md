# SysY2022 到 RISC-V 编译器手把手实现指南

这份指南按“先讲思路，再给对应代码”的方式写。你可以照着每一节逐步实现一个 C++17 单文件编译器：读取 SysY2022 源码，自己完成词法、语法、语义和 RISC-V 汇编生成。

重要限制：编译器运行时绝对不能调用外部编译器工具。不要写 `system()`、`popen()`、`fork/exec`、`clang`、`gcc`、`javac` 等逻辑。你的程序只做两件外部 IO：读 `.sy`，写 `.s`。

SVG 流程图已经放在同目录：

```text
Target_code_generation/compiler_flowcharts.svg
```

## 0. 总体路线

完整流程是：

```text
命令行参数
-> 读取源码
-> Lexer 生成 Token
-> Parser 生成 AST
-> 收集符号和函数签名
-> 常量求值
-> 规划栈帧
-> 生成 RISC-V 汇编
-> 写出 .s 文件
```

对应的主流程代码如下。你先把这个骨架写出来，后续每一节补一个模块。

```cpp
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
```

你要注意：上面没有调用任何外部工具。`riscv64-linux-gnu-gcc` 和 `qemu-riscv64` 只能用于你本地验证，不能写进编译器程序里。

## 1. 命令行解析

评测会这样调用你的编译器：

```bash
compiler -S -o testcase.s testcase.sy
```

所以你需要解析：

- `-S`：忽略即可。
- `-o output.s`：记录输出路径。
- 最后一个非选项参数：输入 `.sy` 路径。

对应代码：

```cpp
struct CliArgs {
    string inputPath, outputPath;

    static CliArgs parse(int argc, char **argv) {
        string input, output;
        for (int i = 1; i < argc; i++) {
            string arg = argv[i];
            if (arg == "-S") continue;

            if (arg == "-o") {
                if (i + 1 >= argc) {
                    throw runtime_error("missing output path after -o");
                }
                output = argv[++i];
                continue;
            }

            if (!arg.empty() && arg[0] == '-') {
                throw runtime_error("unsupported option: " + arg);
            }

            if (!input.empty()) {
                throw runtime_error("multiple input files are not supported");
            }
            input = arg;
        }

        if (input.empty() || output.empty()) {
            throw runtime_error("usage: compiler -S -o output.s input.sy");
        }
        return {input, output};
    }
};
```

写完这一节后，你的程序已经能拿到输入输出文件路径。

## 2. Token 设计

Lexer 要把源码字符流切成 Token。Token 至少保存：

- 种类：关键字、标识符、数字、符号等。
- 原文本：调试和报错有用。
- 行号：隐藏测试出错时定位。
- 整数值或浮点值：后面 AST 直接使用。

对应代码：

```cpp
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
```

你先不要急着写 Parser。先把 Token 类型列全，否则后面补运算符会很乱。

## 3. Lexer 主结构

Lexer 的入口是 `tokenize()`。它不断跳过空白和注释，然后读下一个 Token，直到文件结束。

对应代码：

```cpp
class Lexer {
    string source;
    size_t pos = 0;
    int line = 1;
    unordered_map<string, TokenKind> keywords;

public:
    explicit Lexer(string src) : source(std::move(src)) {
        keywords = {
            {"const", TokenKind::KW_CONST},
            {"int", TokenKind::KW_INT},
            {"float", TokenKind::KW_FLOAT},
            {"void", TokenKind::KW_VOID},
            {"if", TokenKind::KW_IF},
            {"else", TokenKind::KW_ELSE},
            {"while", TokenKind::KW_WHILE},
            {"break", TokenKind::KW_BREAK},
            {"continue", TokenKind::KW_CONTINUE},
            {"return", TokenKind::KW_RETURN},
            {"printf", TokenKind::KW_PRINTF}
        };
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
};
```

这一节只搭框架。真正的 `skipWhitespaceAndComments()` 和 `nextToken()` 在下一节补。

## 4. Lexer 细节：注释、标识符、数字、字符串

要支持 SysY，你需要处理：

- `//` 行注释
- `/* ... */` 块注释
- 十进制、八进制、十六进制整数
- 普通浮点、科学计数、十六进制浮点
- 字符串中的 `\n`

对应代码片段：

```cpp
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
            while (pos + 1 < source.size()
                   && !(source[pos] == '*' && source[pos + 1] == '/')) {
                if (source[pos] == '\n') line++;
                pos++;
            }
            if (pos + 1 >= source.size()) {
                throw runtime_error("unterminated block comment");
            }
            pos += 2;
        } else {
            return;
        }
    }
}
```

标识符和关键字：

```cpp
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
    if (it != keywords.end()) {
        return {it->second, text, tokenLine};
    }
    return {TokenKind::IDENTIFIER, text, tokenLine};
}
```

单字符和双字符运算符：

```cpp
Token nextToken() {
    char c = source[pos];
    if (isalpha(static_cast<unsigned char>(c)) || c == '_') return lexIdentifier();
    if (isdigit(static_cast<unsigned char>(c)) || c == '.') return lexNumber();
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
        default: throw runtime_error("unexpected character");
    }
}
```

数字处理比较长，建议先支持整数，再加 float。当前实现中用 `strtof()` 处理浮点，用 `strtoull()` 处理十六进制整数。

```cpp
Token lexHexNumber(int tokenLine, size_t start) {
    pos += 2;
    while (pos < source.size() && isxdigit(source[pos])) pos++;

    bool isFloat = false;
    if (pos < source.size() && source[pos] == '.') {
        isFloat = true;
        pos++;
        while (pos < source.size() && isxdigit(source[pos])) pos++;
    }
    if (pos < source.size() && (source[pos] == 'p' || source[pos] == 'P')) {
        isFloat = true;
        pos++;
        if (source[pos] == '+' || source[pos] == '-') pos++;
        while (pos < source.size() && isdigit(source[pos])) pos++;
    }

    string text = source.substr(start, pos - start);
    if (isFloat) {
        return {TokenKind::FLOAT_NUMBER, text, tokenLine, 0,
                strtof(text.c_str(), nullptr)};
    }
    unsigned long long value = strtoull(text.substr(2).c_str(), nullptr, 16);
    return {TokenKind::INT_NUMBER, text, tokenLine, static_cast<int>(value), 0.0f};
}
```

## 5. AST 设计

AST 不要设计得太抽象。这个任务里最实用的是：

- 表达式类：字面量、左值、一元、二元、调用
- 语句类：赋值、表达式、块、if、while、break、continue、return、printf
- 声明类：变量定义、函数定义、初始化树

对应表达式代码：

```cpp
enum class ExprKind {
    INT_NUMBER, FLOAT_NUMBER, LVAL, UNARY, BINARY, CALL
};

struct Expr {
    ExprKind kind;
    int line;
    explicit Expr(ExprKind k, int l) : kind(k), line(l) {}
    virtual ~Expr() = default;
};

using ExprPtr = shared_ptr<Expr>;

struct IntNumberExpr : Expr {
    int value;
    IntNumberExpr(int v, int l) : Expr(ExprKind::INT_NUMBER, l), value(v) {}
};

struct LValExpr : Expr {
    string name;
    vector<ExprPtr> indices;
    LValExpr(string n, int l) : Expr(ExprKind::LVAL, l), name(std::move(n)) {}
};

struct BinaryExpr : Expr {
    BinaryOp op;
    ExprPtr lhs, rhs;
    BinaryExpr(BinaryOp o, ExprPtr a, ExprPtr b, int l)
        : Expr(ExprKind::BINARY, l), op(o), lhs(std::move(a)), rhs(std::move(b)) {}
};
```

对应声明和函数代码：

```cpp
struct InitVal {
    bool isExpr = false;
    ExprPtr expr;
    vector<shared_ptr<InitVal>> items;
};

struct VarDef {
    string name;
    vector<ExprPtr> dims;
    shared_ptr<InitVal> init;
    int stackOffset = -1;
    int objectSize = 0;
    int line = 0;
};

struct Decl {
    bool isConst = false;
    BaseType baseType = BaseType::INT;
    vector<shared_ptr<VarDef>> defs;
};

struct FuncDef {
    BaseType returnType = BaseType::INT;
    string name;
    vector<Param> params;
    shared_ptr<BlockStmt> block;
    int frameSize = 0;
    int returnSlotOffset = -1;
};
```

你写 AST 时要记住：后端不会再看源码字符串，它只看 AST。所以 AST 里必须保留数组维度、初始化值、函数参数等全部信息。

## 6. Parser 骨架

Parser 用 Token 数组作为输入，通过 `peek/match/expect` 读 Token。

对应代码：

```cpp
class Parser {
    vector<Token> tokens;
    size_t pos = 0;

public:
    explicit Parser(vector<Token> t) : tokens(std::move(t)) {}

    Program parseProgram() {
        Program program;
        while (peek().kind != TokenKind::END) {
            if (peek().kind == TokenKind::KW_CONST || isVarDeclStart()) {
                program.globals.push_back(parseDecl());
            } else if (isFuncDefStart()) {
                program.functions.push_back(parseFuncDef());
            } else {
                throw error("unexpected token");
            }
        }
        expect(TokenKind::END);
        return program;
    }

private:
    const Token &peek(int off = 0) const {
        return tokens[min(pos + static_cast<size_t>(off), tokens.size() - 1)];
    }

    bool match(TokenKind k) {
        if (peek().kind != k) return false;
        pos++;
        return true;
    }

    Token expect(TokenKind k) {
        Token t = peek();
        if (t.kind != k) throw error("unexpected token");
        pos++;
        return t;
    }
};
```

判断声明和函数定义：

```cpp
bool isVarDeclStart() const {
    return isTypeToken(peek().kind)
        && peek().kind != TokenKind::KW_VOID
        && peek(1).kind == TokenKind::IDENTIFIER
        && peek(2).kind != TokenKind::LPAREN;
}

bool isFuncDefStart() const {
    return isTypeToken(peek().kind)
        && peek(1).kind == TokenKind::IDENTIFIER
        && peek(2).kind == TokenKind::LPAREN;
}
```

## 7. Parser：声明、函数、语句

先写声明解析，再写函数和块。

变量声明：

```cpp
shared_ptr<Decl> parseDecl() {
    auto decl = make_shared<Decl>();
    decl->isConst = match(TokenKind::KW_CONST);
    decl->baseType = parseBaseType(false);
    decl->defs.push_back(parseVarDef());
    while (match(TokenKind::COMMA)) {
        decl->defs.push_back(parseVarDef());
    }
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
    if (match(TokenKind::ASSIGN)) {
        def->init = parseInitVal();
    }
    return def;
}
```

函数定义：

```cpp
shared_ptr<FuncDef> parseFuncDef() {
    auto func = make_shared<FuncDef>();
    func->returnType = parseBaseType(true);
    Token name = expect(TokenKind::IDENTIFIER);
    func->name = name.text;
    expect(TokenKind::LPAREN);
    if (!match(TokenKind::RPAREN)) {
        func->params.push_back(parseFuncParam());
        while (match(TokenKind::COMMA)) {
            func->params.push_back(parseFuncParam());
        }
        expect(TokenKind::RPAREN);
    }
    func->block = parseBlock();
    return func;
}
```

语句解析的关键是先判断特殊语句，再处理赋值和表达式语句：

```cpp
StmtPtr parseStmt() {
    if (match(TokenKind::SEMICOLON)) return make_shared<EmptyStmt>();
    if (peek().kind == TokenKind::LBRACE) return parseBlock();

    if (match(TokenKind::KW_RETURN)) {
        if (match(TokenKind::SEMICOLON)) return make_shared<ReturnStmt>(nullptr);
        ExprPtr expr = parseExp();
        expect(TokenKind::SEMICOLON);
        return make_shared<ReturnStmt>(expr);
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
```

`if/while/break/continue/printf` 也是类似写法，解析后构造对应 `Stmt` 节点。

## 8. Parser：表达式优先级

SysY 表达式按优先级写成多层函数。低优先级函数调用高优先级函数。

对应代码：

```cpp
ExprPtr parseExp() { return parseLOrExp(); }
ExprPtr parseConstExp() { return parseLOrExp(); }
ExprPtr parseCond() { return parseLOrExp(); }

ExprPtr parseLOrExp() {
    ExprPtr expr = parseLAndExp();
    while (match(TokenKind::OR_OR)) {
        expr = make_shared<BinaryExpr>(BinaryOp::LOR, expr, parseLAndExp(), expr->line);
    }
    return expr;
}

ExprPtr parseLAndExp() {
    ExprPtr expr = parseEqExp();
    while (match(TokenKind::AND_AND)) {
        expr = make_shared<BinaryExpr>(BinaryOp::LAND, expr, parseEqExp(), expr->line);
    }
    return expr;
}
```

加减乘除：

```cpp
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
```

函数调用和左值：

```cpp
ExprPtr parseUnaryExp() {
    if (match(TokenKind::PLUS)) return make_shared<UnaryExpr>(UnaryOp::PLUS, parseUnaryExp(), peek().line);
    if (match(TokenKind::MINUS)) return make_shared<UnaryExpr>(UnaryOp::MINUS, parseUnaryExp(), peek().line);
    if (match(TokenKind::NOT)) return make_shared<UnaryExpr>(UnaryOp::NOT, parseUnaryExp(), peek().line);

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
```

## 9. 类型、符号表和函数表

后端需要知道每个变量和函数的类型。

对应结构：

```cpp
struct TypeInfo {
    BaseType base = BaseType::INT;
    bool isArrayParam = false;
    vector<int> dims;
};

struct FunctionInfo {
    BaseType returnType = BaseType::INT;
    vector<TypeInfo> params;
};

struct Symbol {
    TypeInfo type;
    bool isConst = false;
    bool isGlobal = false;
    bool hasConstScalar = false;
    bool hasConstValues = false;
    bool hasConstFloatValues = false;
    string label;
    int stackOffset = -1;
    int constScalar = 0;
    float constFloat = 0.0f;
    vector<int> constValues;
    vector<float> constFloatValues;
};
```

作用域栈：

```cpp
vector<unordered_map<string, Symbol>> scopes;

void enterScope() { scopes.push_back({}); }
void exitScope() { scopes.pop_back(); }

Symbol *lookupSymbol(const string &name) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return &found->second;
    }
    throw runtime_error("undefined symbol: " + name);
}
```

注册运行时库函数：

```cpp
void installBuiltins() {
    builtin("getint", BaseType::INT);
    builtin("getch", BaseType::INT);
    builtin("getarray", BaseType::INT, {arrayParamType()});
    builtin("getfloat", BaseType::FLOAT);
    builtin("getfarray", BaseType::INT, {arrayParamType(BaseType::FLOAT)});
    builtin("putint", BaseType::VOID, {scalarType()});
    builtin("putch", BaseType::VOID, {scalarType()});
    builtin("putarray", BaseType::VOID, {scalarType(), arrayParamType()});
    builtin("putfloat", BaseType::VOID, {scalarType(BaseType::FLOAT)});
    builtin("putfarray", BaseType::VOID, {scalarType(), arrayParamType(BaseType::FLOAT)});
    builtin("_sysy_starttime", BaseType::VOID, {scalarType()});
    builtin("_sysy_stoptime", BaseType::VOID, {scalarType()});
    builtin("starttime", BaseType::VOID);
    builtin("stoptime", BaseType::VOID);
}
```

## 10. 常量求值

数组维度、全局初始化、`const` 变量都需要编译期求值。

对应代码：

```cpp
struct ConstValue {
    BaseType type;
    int intValue;
    float floatValue;

    explicit ConstValue(int v)
        : type(BaseType::INT), intValue(v), floatValue(static_cast<float>(v)) {}

    explicit ConstValue(float v)
        : type(BaseType::FLOAT), intValue(static_cast<int>(v)), floatValue(v) {}

    int asInt() const {
        return type == BaseType::INT ? intValue : static_cast<int>(floatValue);
    }

    float asFloat() const {
        return type == BaseType::FLOAT ? floatValue : static_cast<float>(intValue);
    }
};
```

表达式求值：

```cpp
ConstValue evalConstValue(const ExprPtr &expr) {
    if (auto e = dynamic_pointer_cast<IntNumberExpr>(expr)) return ConstValue(e->value);
    if (auto e = dynamic_pointer_cast<FloatNumberExpr>(expr)) return ConstValue(e->value);

    if (auto e = dynamic_pointer_cast<UnaryExpr>(expr)) {
        ConstValue v = evalConstValue(e->operand);
        switch (e->op) {
            case UnaryOp::PLUS: return v;
            case UnaryOp::MINUS:
                return v.type == BaseType::FLOAT ? ConstValue(-v.asFloat()) : ConstValue(-v.asInt());
            case UnaryOp::NOT:
                return ConstValue(isZero(v) ? 1 : 0);
        }
    }

    if (auto e = dynamic_pointer_cast<BinaryExpr>(expr)) {
        ConstValue lhs = evalConstValue(e->lhs);
        ConstValue rhs = evalConstValue(e->rhs);
        bool useFloat = lhs.type == BaseType::FLOAT || rhs.type == BaseType::FLOAT;
        if (e->op == BinaryOp::ADD) {
            return useFloat ? ConstValue(lhs.asFloat() + rhs.asFloat())
                            : ConstValue(lhs.asInt() + rhs.asInt());
        }
        if (e->op == BinaryOp::SUB) {
            return useFloat ? ConstValue(lhs.asFloat() - rhs.asFloat())
                            : ConstValue(lhs.asInt() - rhs.asInt());
        }
    }

    throw runtime_error("unsupported constant expression");
}
```

完整实现还要补 `MUL/DIV/MOD/比较/逻辑/常量数组左值`。写法和 `ADD/SUB` 一样。

## 11. 初始化展平

SysY 数组初始化允许嵌套：

```c
int a[2][3] = {{1}, {2, 3}};
```

后端更喜欢一维数组，所以要展平。

对应代码：

```cpp
void flattenRuntimeInit(const shared_ptr<InitVal> &init,
                        const vector<int> &dims,
                        vector<ExprPtr> &flat) {
    if (dims.empty()) {
        flat[0] = init->expr;
        return;
    }
    int cursor = 0;
    flattenInitRec(init, dims, 0, 0, product(dims, 0), cursor, flat);
}
```

核心递归：

```cpp
void flattenInitRec(const shared_ptr<InitVal> &init,
                    const vector<int> &dims,
                    int level,
                    int begin,
                    int end,
                    int &cursor,
                    vector<ExprPtr> &flat) {
    if (init->isExpr) {
        if (cursor < end) flat[cursor++] = init->expr;
        return;
    }

    int blockSize = level + 1 < static_cast<int>(dims.size())
        ? product(dims, level + 1)
        : 1;

    int local = cursor;
    for (auto &child : init->items) {
        if (local >= end) break;

        if (child->isExpr) {
            flat[local++] = child->expr;
            continue;
        }

        int aligned = begin + ((local - begin + blockSize - 1) / blockSize) * blockSize;
        int nested = aligned;
        flattenInitRec(child, dims, level + 1, aligned,
                       min(aligned + blockSize, end), nested, flat);
        local = aligned + blockSize;
    }
    cursor = local;
}
```

隐藏测试的大数组会卡死逐元素代码生成，所以局部数组初始化还要做稀疏展平，后面会讲。

## 12. 全局变量生成

全局变量输出到 `.data` 或 `.bss`。

原则：

- 全零放 `.bss`，用 `.zero size`
- 非零放 `.data`，逐个 `.word`
- float 要输出 IEEE754 bits

对应代码：

```cpp
static uint32_t floatBits(float v) {
    uint32_t r;
    memcpy(&r, &v, 4);
    return r;
}

void emitGlobalDecl(const shared_ptr<Decl> &decl) {
    for (auto &def : decl->defs) {
        vector<int> dims;
        for (auto &dim : def->dims) dims.push_back(evalConstExpr(dim));

        if (dims.empty()) {
            int value = def->init ? evalConstInitScalar(def->init) : 0;
            if (value == 0) {
                bssLines.push_back("    .globl " + def->name);
                bssLines.push_back(def->name + ":");
                bssLines.push_back("    .zero 4");
            } else {
                dataLines.push_back("    .globl " + def->name);
                dataLines.push_back("    .align 2");
                dataLines.push_back(def->name + ":");
                dataLines.push_back("    .word " + to_string(value));
            }
        }
    }
}
```

数组版本是同一个思路：先展平成 `values`，如果全零就 `.zero total * 4`，否则逐个 `.word`。

## 13. 栈帧规划

生成函数体前必须知道每个局部变量、参数、返回槽在栈上的偏移。

推荐布局：

```text
sp + 0                         outgoing args
sp + outgoingArgBytes          temp slots
sp + temp area                 arg save area
sp + arg save area             params/local vars/return slot
sp + frameSize - 8             saved ra
```

对应函数字段：

```cpp
struct FuncDef {
    int frameSize = 0;
    int outgoingArgBytes = 0;
    int tempBase = 0;
    int argSaveBase = 0;
    int localBase = 0;
    int returnSlotOffset = -1;
    int maxCallArgs = 0;
    int maxTempDepth = 0;
    int tempSlots = TEMP_SLOTS;
};
```

规划代码：

```cpp
void planFrame(FuncDef &func) {
    CallCounter counter;
    counter.visitBlock(func.block);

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
```

这一步很关键。隐藏测试可能有 700 个参数或嵌套超多参数调用，固定小临时槽会 RE。

## 14. FunctionContext：发射汇编的小工具

生成汇编时不要到处手拼缩进和栈地址。写一个 `FunctionContext` 管理：

- 当前函数
- 汇编行
- 标签编号
- break/continue 标签栈
- 临时槽分配

对应代码：

```cpp
struct FunctionContext {
    FuncDef &func;
    vector<string> lines;
    string exitLabel;
    vector<string> breakLabels, continueLabels;
    bool live = true;
    int labelCounter = 0;
    int tempDepth = 0;

    explicit FunctionContext(FuncDef &f) : func(f) {
        exitLabel = newLabel("func_exit");
    }

    string newLabel(const string &prefix) {
        return ".L_" + func.name + "_" + prefix + "_" + to_string(labelCounter++);
    }

    void emit(const string &line) {
        if (live) lines.push_back("    " + line);
    }

    void placeLabel(const string &label) {
        lines.push_back(label + ":");
        live = true;
    }

    void jump(const string &label) {
        emit("j " + label);
        live = false;
    }
};
```

临时槽：

```cpp
int allocTemp() {
    if (tempDepth >= func.tempSlots) {
        throw runtime_error("temporary expression stack overflow");
    }
    int offset = func.tempBase + tempDepth * 8;
    tempDepth++;
    return offset;
}

void freeTemp() {
    tempDepth--;
}
```

大栈帧访存不要直接 `sw a0, 4096(sp)`，立即数可能放不下。先算地址：

```cpp
void emitAddressFromSp(const string &reg, int offset) {
    emit("li t6, " + to_string(offset));
    emit("add " + reg + ", sp, t6");
}

void store64(int offset, const string &reg) {
    emitAddressFromSp("t6", offset);
    emit("sd " + reg + ", 0(t6)");
}
```

## 15. 函数代码生成

每个函数生成顺序：

1. 标签和 prologue
2. 分配栈帧
3. 保存 `ra`
4. 搬运入参到本函数栈槽
5. 生成函数体
6. 统一出口恢复返回值、`ra`、`sp`

对应代码：

```cpp
void emitFunction(FuncDef &func) {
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
        symbol.stackOffset = param.stackOffset;
        scopes.back()[param.name] = symbol;
        moveIncomingParam(ctx, incoming[i], symbol);
    }

    if (func.returnType != BaseType::VOID) {
        ctx.storeDefaultReturn(func.returnSlotOffset, func.returnType);
    }

    emitBlock(ctx, func.block, true);
    exitScope();

    ctx.placeLabel(ctx.exitLabel);
    if (func.returnType != BaseType::VOID) {
        ctx.loadReturnValue(func.returnType, func.returnSlotOffset);
    }
    ctx.load64FromAbsolute("ra", func.frameSize - 8);
    ctx.emitAdjustSp(func.frameSize);
    ctx.emit("ret");

    textLines.insert(textLines.end(), ctx.lines.begin(), ctx.lines.end());
    textLines.push_back("");
}
```

统一出口能避免每个 `return` 都重复写恢复现场逻辑。

## 16. 调用约定

简化实现里按这些规则：

- int、指针、数组地址：优先 `a0-a7`
- float 标量：优先 `fa0-fa7`
- 多余参数：放调用者栈上传参区
- int 返回：`a0`
- float 返回：`fa0`

对应参数位置计算：

```cpp
vector<ArgLocation> computeArgLocations(const vector<TypeInfo> &params) {
    vector<ArgLocation> locations;
    int intReg = 0;
    int floatReg = 0;
    int stack = 0;

    for (auto type : params) {
        if (!type.isArrayParam && type.base == BaseType::FLOAT && floatReg < 8) {
            locations.push_back({ArgLocKind::FLOAT_REG, floatReg++});
        } else if (intReg < 8) {
            locations.push_back({ArgLocKind::INT_REG, intReg++});
        } else {
            locations.push_back({ArgLocKind::STACK, stack++});
        }
    }
    return locations;
}
```

函数调用生成：

```cpp
void genCall(FunctionContext &ctx, const shared_ptr<CallExpr> &call) {
    FunctionInfo &info = functionTable.at(call->callee);
    vector<ArgLocation> argLocations = computeArgLocations(info.params);
    vector<int> savedArgTemps;

    for (int i = 0; i < static_cast<int>(call->args.size()); i++) {
        TypeInfo paramType = info.params[i];
        if (paramType.isArrayParam) {
            genArrayArgument(ctx, call->args[i]);
        } else {
            genExpr(ctx, call->args[i]);
            coerceValueInA0(ctx, exprType(call->args[i]), paramType.base);
        }

        int tempOffset = ctx.allocTemp();
        ctx.store64(tempOffset, "a0");
        savedArgTemps.push_back(tempOffset);
    }

    int stackIndex = 0;
    for (int i = 0; i < static_cast<int>(call->args.size()); i++) {
        ArgLocation loc = argLocations[i];
        ctx.load64("t0", savedArgTemps[i]);
        if (loc.kind == ArgLocKind::STACK) ctx.store64(stackIndex++ * 8, "t0");
        else if (loc.kind == ArgLocKind::INT_REG) ctx.emit("mv a" + to_string(loc.index) + ", t0");
        else ctx.emit("fmv.w.x fa" + to_string(loc.index) + ", t0");
    }

    for (size_t i = 0; i < savedArgTemps.size(); i++) ctx.freeTemp();
    ctx.emit("call " + call->callee);
}
```

先保存所有实参非常重要，否则 `f(g(), h())` 这类嵌套调用会破坏前面已经算好的参数。

## 17. 表达式代码生成

约定：`genExpr` 结束后，结果在 `a0`。float 也先用 `a0` 保存 bits，真正传参和返回时再搬到 `fa*`。

字面量和左值：

```cpp
void genExpr(FunctionContext &ctx, const ExprPtr &expr) {
    if (auto e = dynamic_pointer_cast<IntNumberExpr>(expr)) {
        ctx.emit("li a0, " + to_string(e->value));
        return;
    }

    if (auto e = dynamic_pointer_cast<FloatNumberExpr>(expr)) {
        ctx.emit("li a0, " + to_string(static_cast<int>(floatBits(e->value))));
        return;
    }

    if (auto e = dynamic_pointer_cast<LValExpr>(expr)) {
        genLValueAddress(ctx, e);
        if (!lastLValue.remainingDims.empty()) {
            throw runtime_error("expected scalar expression");
        }
        ctx.emit("lw a0, 0(a0)");
        return;
    }
}
```

二元表达式：

```cpp
genExpr(ctx, binary->lhs);
int temp = ctx.allocTemp();
ctx.store64(temp, "a0");

genExpr(ctx, binary->rhs);
ctx.load64("t0", temp);
ctx.freeTemp();

switch (binary->op) {
    case BinaryOp::ADD:
        ctx.emit("addw a0, t0, a0");
        return;
    case BinaryOp::SUB:
        ctx.emit("subw a0, t0, a0");
        return;
    case BinaryOp::MUL:
        ctx.emit("mulw a0, t0, a0");
        return;
    default:
        break;
}
```

float 二元表达式：

```cpp
void emitFloatBinary(FunctionContext &ctx, BinaryOp op, BaseType lhsType, BaseType rhsType) {
    if (lhsType == BaseType::FLOAT) ctx.emit("fmv.w.x fa0, t0");
    else ctx.emit("fcvt.s.w fa0, t0");

    if (rhsType == BaseType::FLOAT) ctx.emit("fmv.w.x fa1, a0");
    else ctx.emit("fcvt.s.w fa1, a0");

    if (op == BinaryOp::ADD) {
        ctx.emit("fadd.s fa0, fa0, fa1");
        ctx.emit("fmv.x.w a0, fa0");
        return;
    }
}
```

完整实现还要补 `SUB/MUL/DIV/比较/不等`。

## 18. 短路逻辑

`&&` 和 `||` 不能简单算两边，因为 SysY 要短路。

对应代码：

```cpp
void genCond(FunctionContext &ctx,
             const ExprPtr &expr,
             const string &trueLabel,
             const string &falseLabel) {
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
```

当 `&&` 或 `||` 本身作为普通表达式使用时，生成两个标签，把 true/false 转成 `a0 = 1/0`。

## 19. 左值和数组寻址

普通数组 `a[i][j]` 的地址：

```text
base + (i * dim2 + j) * 4
```

多维数组通用写法：

```cpp
void genLValueAddress(FunctionContext &ctx, const shared_ptr<LValExpr> &lVal) {
    Symbol symbol = *lookupSymbol(lVal->name);
    ctx.emitAddressOfSymbol(symbol);

    int addrTemp = ctx.allocTemp();
    ctx.store64(addrTemp, "a0");

    vector<int> remaining = symbol.type.dims;
    for (auto &indexExpr : lVal->indices) {
        int strideBytes = max(1, product(remaining, 1)) * 4;
        genExpr(ctx, indexExpr);
        emitMulImm(ctx, strideBytes);

        ctx.load64("t0", addrTemp);
        ctx.emit("add a0, t0, a0");
        ctx.store64(addrTemp, "a0");

        remaining.erase(remaining.begin());
    }

    ctx.load64("a0", addrTemp);
    ctx.freeTemp();
    lastLValue = {symbol, remaining};
}
```

数组参数要特殊处理：栈槽里保存的是数组地址，所以要先 `ld` 取真实 base。

```cpp
if (symbol.type.isArrayParam) {
    ctx.load64("a0", addrTemp);
    ctx.emit("ld a0, 0(a0)");
    ctx.store64(addrTemp, "a0");
}
```

## 20. 局部数组初始化

局部数组不能放 `.data`。运行时需要清零和写显式初值。

不要逐元素生成清零指令。大数组会导致编译器 OOM 或汇编巨大。

正确做法：生成循环清零。

```cpp
void emitZeroLocalArray(FunctionContext &ctx, const Symbol &symbol, int totalElements) {
    string loopLabel = ctx.newLabel("zero_array");
    string doneLabel = ctx.newLabel("zero_array_done");

    ctx.emitAddressFromSp("t0", symbol.stackOffset);
    ctx.emit("li t1, " + to_string(totalElements * 4));
    ctx.emit("add t1, t0, t1");

    ctx.placeLabel(loopLabel);
    ctx.emit("bgeu t0, t1, " + doneLabel);
    ctx.emit("sw zero, 0(t0)");
    ctx.emit("addi t0, t0, 4");
    ctx.emit("j " + loopLabel);
    ctx.placeLabel(doneLabel);
}
```

然后只对显式初始化项生成写入：

```cpp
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
```

## 21. 语句生成

赋值语句：

```cpp
auto assign = static_pointer_cast<AssignStmt>(stmt);
genLValueAddress(ctx, assign->target);
LValueResult result = lastLValue;

int temp = ctx.allocTemp();
ctx.store64(temp, "a0");

genExpr(ctx, assign->value);
coerceValueInA0(ctx, exprType(assign->value), result.symbol.type.base);

ctx.emit("mv t0, a0");
ctx.load64("a0", temp);
ctx.emit("sw t0, 0(a0)");
ctx.freeTemp();
```

while 语句：

```cpp
string condLabel = ctx.newLabel("while_cond");
string bodyLabel = ctx.newLabel("while_body");
string endLabel = ctx.newLabel("while_end");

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
```

return 语句：

```cpp
if (ret->expr) {
    genExpr(ctx, ret->expr);
    coerceValueInA0(ctx, exprType(ret->expr), ctx.func.returnType);
    if (ctx.func.returnType == BaseType::FLOAT) {
        ctx.storeFloatBits(ctx.func.returnSlotOffset, "a0");
    } else {
        ctx.store64(ctx.func.returnSlotOffset, "a0");
    }
}
ctx.jump(ctx.exitLabel);
```

## 22. 输出最终汇编

最终汇编按这个顺序拼：

```text
.option pic
.data
.bss
.text
```

对应代码：

```cpp
string generate() {
    emitGlobals();
    for (auto &function : program.functions) {
        planFrame(*function);
        emitFunction(*function);
    }

    ostringstream out;
    out << "    .option pic\n";

    if (!dataLines.empty()) {
        out << "    .data\n";
        for (auto &line : dataLines) out << line << '\n';
    }

    if (!bssLines.empty()) {
        out << "    .bss\n";
        for (auto &line : bssLines) out << line << '\n';
    }

    out << "    .text\n";
    for (auto &line : textLines) out << line << '\n';

    return out.str();
}
```

到这里，一个最小但完整的 SysY 到 RISC-V 编译器就串起来了。

## 23. 本地验证

先编译你的编译器：

```bash
g++ -std=c++17 -O2 -Wall -Wextra -o /tmp/compiler Compiler.cpp
```

再编译一个 SysY 用例成汇编：

```bash
/tmp/compiler -S -o /tmp/test.s testcase.sy
```

本地验证生成的 RISC-V 汇编：

```bash
riscv64-linux-gnu-gcc -static -O0 -o /tmp/test /tmp/test.s sylib.c
qemu-riscv64 /tmp/test < testcase.in
```

注意 `.out` 文件最后一行通常是返回值，不是 stdout。

对比脚本核心逻辑：

```python
expected_lines = out_file.read_text().splitlines()
expected_return = int(expected_lines[-1])
expected_stdout = "\n".join(expected_lines[:-1])

actual_stdout = run.stdout.decode().rstrip("\n")
actual_return = run.returncode & 255

assert actual_stdout == expected_stdout.rstrip("\n")
assert actual_return == (expected_return & 255)
```

## 24. 打包

C++ 版本提交包只放 C++ 源码，不要把 Java 文件、`.class` 文件、测试运行时、公开测试点放进去。

对应命令：

```bash
zip -j submit.zip Compiler.cpp
unzip -l submit.zip
```

包内应该只有：

```text
Compiler.cpp
```

## 25. 推荐实现顺序

你真的从零写时，不要一次写完全部功能。按这个顺序最稳：

```text
1. main + CliArgs
2. Lexer
3. Parser 解析 main 函数和 return 常数
4. 生成最简单 RISC-V
5. int 标量表达式
6. 局部变量和赋值
7. if/while/break/continue
8. 函数定义和函数调用
9. 数组和数组参数
10. 全局变量和全局数组
11. const 和常量折叠
12. float
13. printf 和运行时库函数
14. 大数组初始化优化
15. 超多参数和嵌套调用防护
```

每完成一步就拿一个小 `.sy` 文件验证，不要等全部写完才调试。

## 26. 最常见错误和对应修法

超大局部数组导致 OOM：

```cpp
// 错误思路：for 每个元素都生成 sw zero
// 正确思路：emitZeroLocalArray 生成运行时循环清零
```

函数调用参数被嵌套调用覆盖：

```cpp
// 正确思路：每个实参算完先保存到 temp slot
int tempOffset = ctx.allocTemp();
ctx.store64(tempOffset, "a0");
savedArgTemps.push_back(tempOffset);
```

大栈帧访存失败：

```cpp
// 不要假设 offset 能塞进 sw/lw 立即数
ctx.emit("li t6, " + to_string(offset));
ctx.emit("add t6, sp, t6");
ctx.emit("sw a0, 0(t6)");
```

数组参数寻址错误：

```cpp
// 数组参数栈槽里保存的是地址，所以要先 ld 得到真实 base
ctx.load64("a0", addrTemp);
ctx.emit("ld a0, 0(a0)");
ctx.store64(addrTemp, "a0");
```

float 传参错误：

```cpp
// 内部 a0 存 bits，传 float 参数时搬到 fa*
ctx.emit("fmv.w.x fa" + to_string(location.index) + ", t0");
```
