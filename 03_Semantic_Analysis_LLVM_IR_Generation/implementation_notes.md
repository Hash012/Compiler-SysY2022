# compiler.cpp 实现思路与关键代码讲解

这份文档用于对照阅读 `compiler.cpp`。它解释当前实现如何把 `testfile.txt` 中的 SysY/C 子集程序翻译成 LLVM IR，并写入 `output.ll`。

当前实现是一个单文件编译器，但逻辑上仍然按编译器前端到中间代码生成的常见结构组织：

```text
源码字符
-> Lexer 词法分析，得到 Token 序列
-> Parser 递归下降语法分析，得到 AST
-> CodeGenerator 语义信息维护和 LLVM IR 生成
-> WriteFile 写出 output.ll
```

它没有使用 lex/yacc。词法分析器和语法分析器都是手写的；这并不影响任务要求，因为评测只要求编译器能读取 `testfile.txt` 并生成可运行的 LLVM IR。

## 1. 总体入口

入口函数在文件末尾：

```cpp
int main() {
    const std::string source = ReadFile("testfile.txt");
    Lexer lexer(source);
    Parser parser(lexer.Tokenize());
    const Program program = parser.ParseProgram();
    CodeGenerator generator(program);
    WriteFile("output.ll", generator.GenerateModule());
}
```

这段代码体现了题目的评测契约：

- 编译器本身只读当前目录下的 `testfile.txt`。
- 编译器本身不读标准输入。
- 标准输入是之后 `lli output.ll` 运行生成程序时使用的。
- 输出文件固定为当前目录下的 `output.ll`。

## 2. 词法分析：Lexer

相关结构：

- `enum class TokenKind`
- `struct Token`
- `class Lexer`

`TokenKind` 定义了语法分析器能识别的全部单词种类，包括关键字、标识符、整数、字符串、运算符和分隔符。

`Token` 保存四类信息：

```cpp
TokenKind kind;
std::string text;
int line;
int int_value;
```

其中 `text` 用于标识符名和字符串内容，`int_value` 用于整数常量，`line` 用于报错定位。

`Lexer::Tokenize()` 是词法分析主循环：

```text
循环：
    跳过空白和注释
    如果到文件末尾，产生 End token
    否则读取下一个 token
```

关键函数：

- `SkipWhitespaceAndComments()`：跳过空白、`//` 注释和 `/* ... */` 注释。
- `LexIdentifier()`：读取标识符，并查关键字表。
- `LexNumber()`：读取十进制整数。
- `LexString()`：读取字符串，支持 `\n`。
- `NextToken()`：识别运算符和分隔符。

注意 `NextToken()` 会先匹配双字符运算符：

```cpp
&& || == != <= >=
```

再处理单字符运算符。否则 `<=` 会被错误拆成 `<` 和 `=`。

## 3. AST：保存程序结构

语法分析后不直接生成 LLVM IR，而是先构造 AST。这样做的好处是：语法结构、语义信息和代码生成分开，后面处理数组、函数、短路求值和作用域时更清楚。

表达式节点包括：

- `NumberExpr`：整数常量。
- `LValExpr`：变量或数组访问，保存 `name` 和 `indices`。
- `UnaryExpr`：一元 `+ - !`。
- `BinaryExpr`：二元算术、比较、逻辑运算。
- `CallExpr`：函数调用。

语句节点包括：

- `AssignStmt`
- `ExprStmt`
- `BlockStmt`
- `IfStmt`
- `WhileStmt`
- `BreakStmt`
- `ContinueStmt`
- `ReturnStmt`
- `GetIntStmt`
- `PrintfStmt`

声明和程序结构包括：

- `Decl`
- `VarDef`
- `InitVal`
- `Param`
- `FuncDef`
- `Program`

其中比较关键的是 `LValExpr`：

```cpp
struct LValExpr : Expr {
    std::string name;
    std::vector<std::unique_ptr<Expr>> indices;
};
```

例子：

```c
a
a[i]
a[i][j]
```

会被表示为同一个名字 `a`，但 `indices` 数量不同。后续代码生成根据 `indices` 判断这是标量、数组元素，还是数组片段。

## 4. 语法分析：Parser

`Parser` 是手写递归下降语法分析器。每个 `ParseXXX()` 函数基本对应一类文法成分。

顶层入口是：

```cpp
Program ParseProgram()
```

它按顺序解析：

```text
全局变量声明 / 普通函数定义
main 函数定义
文件结束
```

### 4.1 区分变量声明和函数定义

`int a;`、`int f()`、`int main()` 都以 `int` 开头，因此需要向前看 token。

相关函数：

- `IsVarDeclStart()`
- `IsFuncDefStart()`
- `IsMainFuncStart()`

判断逻辑是：

```text
int main (        -> main 函数
int ident (       -> 普通 int 函数
void ident (      -> 普通 void 函数
int ident 非 (    -> 变量声明
```

### 4.2 表达式优先级

表达式按优先级分层解析：

```text
ParseLOrExp
  -> ParseLAndExp
      -> ParseEqExp
          -> ParseRelExp
              -> ParseAddExp
                  -> ParseMulExp
                      -> ParseUnaryExp
                          -> ParsePrimaryExp
```

这样自然保证了：

- `* / %` 优先级高于 `+ -`。
- 关系运算低于加减。
- `&&` 低于相等比较。
- `||` 低于 `&&`。

同一层用 `while` 循环连续吸收操作符，因此大多数二元运算按左结合构造 AST。

### 4.3 语句开头的歧义

下面三种语句都可能以标识符开头：

```c
a = 1;
a = getint();
a + 1;
```

`ParseStmt()` 的处理方式是：

1. 看到 `Identifier` 时，先保存当前位置。
2. 尝试解析一个 `LVal`。
3. 如果后面是 `=`，就是赋值或 `getint`。
4. 如果后面不是 `=`，回退到保存的位置，按普通表达式语句解析。

这就是代码里的：

```cpp
const size_t saved = pos_;
auto lval = ParseLVal();
...
pos_ = saved;
```

## 5. 符号表和语义信息

相关结构：

```cpp
struct TypeInfo
struct FunctionInfo
struct Symbol
```

`TypeInfo` 描述类型：

```cpp
bool is_void;
bool is_array_param;
std::vector<int> dims;
```

`dims` 表示数组形状。例如：

```c
int a[2][3];
```

对应 `dims = {2, 3}`。

数组形参比较特殊：

```c
void f(int a[][3])
```

在 LLVM IR 中不是完整数组对象，而是指针。因此用 `is_array_param` 区分普通数组和数组形参。

`Symbol` 保存变量/常量的语义信息：

```cpp
TypeInfo type;
bool is_const;
bool is_global;
std::string ir_name;
bool has_const_scalar;
int const_scalar;
std::vector<int> const_values;
```

其中：

- `ir_name` 是 LLVM IR 中的名字，例如 `@g` 或 `%t1`。
- `const_scalar` 和 `const_values` 用于编译期常量求值。

作用域用栈表示：

```cpp
std::vector<std::unordered_map<std::string, Symbol>> scopes_;
```

进入新作用域时 `EnterScope()`，离开时 `ExitScope()`。查找变量时 `LookupSymbol()` 从内层往外层找，因此局部变量可以遮蔽外层变量。

## 6. LLVM IR 构造：FunctionIRBuilder

相关结构：

- `BlockIR`
- `FunctionIRBuilder`

`BlockIR` 表示一个 LLVM 基本块：

```cpp
std::string label;
std::vector<std::string> instructions;
bool terminated;
```

`terminated` 用来记录基本块是否已经出现 `ret` 或 `br`。LLVM 中一个基本块终结后不能再追加普通指令。

`FunctionIRBuilder` 负责单个函数内部的 IR 生成：

- `NewTemp()`：生成 `%t1`、`%t2` 等临时 SSA 名。
- `NewLabel(prefix)`：生成 `if.then1`、`while.cond2` 等标签。
- `CreateBlock(label)`：创建基本块。
- `Emit(instruction)`：向当前基本块追加普通指令。
- `Terminate(instruction)`：追加终结指令，并标记基本块结束。
- `CreateEntryAlloca(type)`：把局部变量分配统一放到 entry 块。
- `Render()`：把函数内部结构输出成 LLVM IR 文本。

这就是当前实现的轻量级中间代码结构。它不是完整 LLVM 对象模型，但已经足够表达本实验需要的 LLVM IR 子集。

## 7. 模块生成：CodeGenerator

`CodeGenerator::GenerateModule()` 是 IR 生成总入口：

```cpp
CollectFunctionInfo();
EmitBuiltins();
EmitGlobals();
EmitFunctions();
```

顺序很重要。

### 7.1 先收集函数签名

`CollectFunctionInfo()` 会先扫描所有函数定义，把函数名、返回类型、参数类型放入 `function_table_`。

原因是函数可以先调用后定义：

```c
int main() {
    return f();
}

int f() {
    return 1;
}
```

如果不提前收集签名，生成 `main` 时就不知道 `f` 的返回类型和参数类型。

### 7.2 内置 IO

`EmitBuiltins()` 生成：

- `@getint()`
- `@putint(i32)`
- `@putch(i32)`

它们内部调用 libc 的 `scanf`、`printf` 和 `putchar`。

源码里的：

```c
a = getint();
printf("%d\n", a);
```

最终会变成对这些辅助函数的调用。

## 8. 声明和初始化生成

核心函数：

```cpp
void EmitDecl(const Decl &decl, bool is_global_scope)
```

它同时处理全局声明和局部声明。

### 8.1 全局变量

全局变量直接输出 LLVM 全局定义：

```llvm
@a = global i32 0
@c = constant i32 3
@arr = global [2 x i32] [i32 1, i32 2]
```

LLVM 要求全局初始化必须是常量，所以全局初始化表达式通过 `EvalConstExpr()` 在编译期求值。

### 8.2 局部变量

局部变量用 `alloca` 分配：

```llvm
%p = alloca i32
store i32 3, i32* %p
```

当前实现把局部变量的 `alloca` 放到函数 entry 块，运行期初始化则在声明出现的位置发出 `store`。

### 8.3 数组类型

数组类型由 `ArrayType()` 生成。

例如：

```c
int a[2][3];
```

LLVM 类型是：

```llvm
[2 x [3 x i32]]
```

`ArrayType()` 从内向外拼接：

```text
i32
-> [3 x i32]
-> [2 x [3 x i32]]
```

### 8.4 数组初始化拍平

数组初始化由这些函数处理：

- `FlattenRuntimeInit()`
- `FlattenInitRec()`
- `FlattenConstInit()`
- `UnflattenIndex()`

例如：

```c
int a[2][3] = {{1, 2}, {3}};
```

会按行优先拍平成：

```text
1, 2, 0, 3, 0, 0
```

全局数组用拍平后的常量列表生成全局 initializer。局部数组则逐个元素计算地址并 `store`。

## 9. 表达式 IR 生成

核心函数：

```cpp
std::string EmitScalarExpr(const Expr *expr)
```

它返回一个 LLVM `i32` 值。这个值可能是：

- 立即数，例如 `"3"`。
- SSA 临时名，例如 `"%t5"`。

不同表达式的处理：

### 9.1 整数常量

```cpp
return std::to_string(value);
```

不需要生成指令。

### 9.2 LVal

变量或数组元素先求地址，再 `load`：

```llvm
%t = load i32, i32* %ptr
```

求地址由 `EmitScalarLValue()` 和 `EmitLValueRaw()` 完成。

### 9.3 一元运算

`+x` 直接返回 `x`。

`-x` 生成：

```llvm
%t = sub i32 0, x
```

`!x` 生成：

```llvm
%cmp = icmp eq i32 x, 0
%t = zext i1 %cmp to i32
```

注意 LLVM 的比较结果是 `i1`，而源语言中表达式按 `int` 使用，所以需要 `zext` 扩展成 `i32`。

### 9.4 算术和比较

算术运算：

```llvm
add
sub
mul
sdiv
srem
```

比较运算：

```llvm
icmp slt
icmp sgt
icmp sle
icmp sge
icmp eq
icmp ne
```

比较后同样需要 `zext i1 to i32`。

### 9.5 函数调用

`EmitCallValue()` 处理返回 `int` 的函数：

```llvm
%t = call i32 @f(i32 %x)
```

`EmitVoidCall()` 处理返回 `void` 的函数：

```llvm
call void @f(...)
```

数组参数不会用 `EmitScalarExpr()`，而是用 `EmitArrayArgument()` 生成指针实参。

## 10. 短路求值

短路求值是本实现最关键的控制流部分之一。

逻辑表达式 `&&` 和 `||` 不能在 `EmitScalarExpr()` 中按普通二元运算生成，因为那样会提前计算右侧表达式，破坏短路语义。

当前实现用：

```cpp
void EmitCond(const Expr *expr, const std::string &true_label, const std::string &false_label)
```

直接生成跳转。

### 10.1 `a || b`

逻辑是：

```text
a 为真 -> true_label
a 为假 -> 进入 b 的基本块
```

代码结构：

```cpp
const std::string rhs_label = NewLabel("lor.rhs");
EmitCond(lhs, true_label, rhs_label);
CreateBlock(rhs_label);
EmitCond(rhs, true_label, false_label);
```

### 10.2 `a && b`

逻辑是：

```text
a 为真 -> 进入 b 的基本块
a 为假 -> false_label
```

代码结构：

```cpp
const std::string rhs_label = NewLabel("land.rhs");
EmitCond(lhs, rhs_label, false_label);
CreateBlock(rhs_label);
EmitCond(rhs, true_label, false_label);
```

### 10.3 普通条件

普通表达式作为条件时：

```llvm
%cmp = icmp ne i32 value, 0
br i1 %cmp, label %true, label %false
```

这正好对应 C 语言中“非 0 为真，0 为假”的规则。

## 11. LVal 和数组地址计算

相关函数：

- `EmitScalarLValue()`
- `EmitLValueRaw()`
- `EmitArrayArgument()`
- `EmitNormalArrayElementPtr()`

### 11.1 普通标量

如果符号是普通 `int`：

```c
int a;
```

`EmitLValueRaw(a)` 直接返回符号表里的地址，例如 `%t1` 或 `@a`。

### 11.2 普通数组元素

例如：

```c
int a[2][3];
a[i][j]
```

LLVM GEP 大致是：

```llvm
%p = getelementptr [2 x [3 x i32]], [2 x [3 x i32]]* %a, i32 0, i32 %i, i32 %j
```

第一个 `i32 0` 表示从整个数组对象的起点进入。

### 11.3 数组片段

如果只写：

```c
a[i]
```

对于二维数组，这不是标量，而是一行数组。`EmitLValueRaw()` 会通过 `raw_remaining_dims` 记录“还剩几维”。

这个信息用于数组传参。

### 11.4 数组形参

例如：

```c
void f(int a[][3]) {
    a[i][j] = 1;
}
```

形参 `a` 在 LLVM 里是 `[3 x i32]*`，不是完整的 `[N x [3 x i32]]*`。

当前实现进入函数时会把形参先存入栈槽：

```llvm
%slot = alloca [3 x i32]*
store [3 x i32]* %arg0, [3 x i32]** %slot
```

使用时先 `load` 出真实指针，再按形参指针类型做 GEP。

### 11.5 数组实参

`EmitArrayArgument()` 要求实参必须是 LVal，并且求地址后仍是数组或数组片段。

例如：

```c
sum(a)
sum(a[i])
```

会取首元素地址作为实参。

如果是：

```c
sum(a[i][j])
```

这已经是标量，不能作为数组参数。

## 12. 语句 IR 生成

核心函数：

```cpp
void EmitStmt(const Stmt &stmt)
```

它按 `StmtKind` 分发。

### 12.1 赋值

```text
ptr = EmitScalarLValue(target)
value = EmitScalarExpr(value)
store value -> ptr
```

生成：

```llvm
store i32 %value, i32* %ptr
```

### 12.2 表达式语句

如果是普通表达式，调用 `EmitScalarExpr()` 生成副作用或计算。

如果是 `void` 函数调用，调用 `EmitVoidCall()`。

### 12.3 块语句

块语句会创建新作用域：

```cpp
EnterScope();
...
ExitScope();
```

函数体最外层作用域已经在 `EmitFunction()` 中创建，所以 `EmitBlock(*func.block, false)` 不再额外创建。

### 12.4 if 语句

if 语句创建：

```text
then 块
else 块或 end 块
end 汇合块
```

条件通过 `EmitCond()` 跳转到 then 或 else/end。

then/else 如果没有 `return` 或 `break` 等终结指令，就补一条：

```llvm
br label %if.end
```

### 12.5 while 语句

while 语句拆成：

```text
cond 块
body 块
end 块
```

控制流：

```text
当前块 -> cond
cond 真 -> body
cond 假 -> end
body 结束 -> cond
```

`break_labels_` 和 `continue_labels_` 是栈，用于处理嵌套循环：

- `break` 跳到当前循环的 `end`。
- `continue` 跳到当前循环的 `cond`。

### 12.6 return

`return expr;` 生成：

```llvm
ret i32 value
```

`return;` 生成：

```llvm
ret void
```

函数体结束时，如果没有显式 `return`，`EmitFunction()` 会补默认返回：

- `void` 函数补 `ret void`。
- `int` 函数补 `ret i32 0`。

### 12.7 getint 和 printf

`a = getint();` 生成：

```llvm
%t = call i32 @getint()
store i32 %t, i32* %a
```

`printf` 不生成复杂格式字符串，而是逐字符拆分：

- 遇到 `%d`：生成 `call void @putint(i32 value)`。
- 遇到普通字符：生成 `call void @putch(i32 ascii)`。

## 13. 编译期常量求值

核心函数：

```cpp
int EvalConstExpr(const Expr *expr) const
```

用途：

- 数组维度。
- 全局变量初始化。
- const 标量。
- const 数组元素。

它支持：

- 整数常量。
- 一元运算。
- 二元算术、比较、逻辑运算。
- const 变量和 const 数组元素。

它不支持函数调用，因为函数调用不是编译期常量。

const 数组元素通过行优先下标映射读取：

```cpp
flat_index = flat_index * dim[i] + index;
```

例如 `a[2][3]` 中 `a[i][j]` 的一维下标是：

```text
i * 3 + j
```

## 14. 当前实现与课程要求的对应关系

这份实现对应课件中的几个核心概念：

- 词法分析：`Lexer`。
- 语法分析：`Parser` 和 AST。
- 符号表与作用域：`Symbol`、`TypeInfo`、`scopes_`。
- 临时变量：`FunctionIRBuilder::NewTemp()`。
- 标号和控制流：`NewLabel()`、`BlockIR`、`EmitCond()`、`EmitStmt()`。
- 数组地址计算：`EmitLValueRaw()` 和 `getelementptr`。
- 中间代码输出接口：`FunctionIRBuilder::Emit()`、`Terminate()`、`Render()`。

LLVM IR 在这里就是本次实验选择的中间表示。当前实现没有再额外设计四元式或三地址码数组，而是直接构造 LLVM IR 的轻量结构。

## 15. 为什么没有实现优化开关

`task3.md` 中“提前预留代码优化有关的接口”属于建议，尤其面向后续竞速排序或优化实验。当前实现以正确性为目标，没有真正的优化 pass 管线。

已有的可扩展基础是：

- 函数内部有 `BlockIR`。
- 指令集中保存在基本块中。
- 输出集中经过 `Render()`。

但严格来说，目前还没有：

- `enable_optimization` 开关。
- `RunOptimizationPasses()`。
- DAG 优化。
- 常量传播 pass。
- 死代码删除 pass。
- 复制传播 pass。

如果后续要扩展优化，建议先把字符串指令进一步结构化，例如设计 `Instruction`、`Operand`、`BasicBlock`、`FunctionIR`，再做基本块内或函数内优化。当前满分版本不建议为了形式上的优化接口随意改动核心逻辑。

## 16. 阅读代码的推荐顺序

建议按下面顺序读 `compiler.cpp`：

1. `main()`：理解完整流水线。
2. `TokenKind`、`Token`、`Lexer`：理解字符如何变 token。
3. AST 结构：理解程序如何存储。
4. `Parser::ParseProgram()` 和表达式解析函数：理解 token 如何变 AST。
5. `TypeInfo`、`Symbol`、`FunctionInfo`：理解语义信息。
6. `FunctionIRBuilder`：理解临时变量、基本块和输出。
7. `CodeGenerator::GenerateModule()`：理解模块生成顺序。
8. `EmitDecl()`：理解变量、常量、数组初始化。
9. `EmitScalarExpr()`：理解表达式如何变 LLVM 指令。
10. `EmitCond()`：理解短路求值。
11. `EmitLValueRaw()`：理解数组和形参地址计算。
12. `EmitStmt()`：理解 if/while/break/continue/return 等控制流。

按这个顺序读，比从文件第一行顺序读更容易建立整体模型。

## 17. 一个小程序的完整翻译过程

用这个程序观察整条流水线：

```c
int g = 1;

int inc(int x) {
    return x + 1;
}

int main() {
    int a = 2;
    if (a < 3) {
        a = inc(a);
    }
    printf("%d\n", a);
    return 0;
}
```

### 17.1 词法阶段

`Lexer` 会把源码切成类似下面的 token 序列：

```text
KwInt Identifier(g) Assign Number(1) Semicolon
KwInt Identifier(inc) LParen KwInt Identifier(x) RParen ...
KwInt KwMain LParen RParen ...
```

从这一阶段开始，后续代码不再直接按字符扫描源码。

### 17.2 语法阶段

`Parser::ParseProgram()` 构造出的 `Program` 大致包含：

```text
globals:
    Decl: int g = 1

functions:
    FuncDef: int inc(int x)

main_func:
    FuncDef: int main()
```

`main` 的函数体里有：

```text
Decl: int a = 2
IfStmt:
    cond: BinaryExpr(<, LVal(a), Number(3))
    then: AssignStmt(a, CallExpr(inc, a))
PrintfStmt("%d\n", a)
ReturnStmt(0)
```

### 17.3 语义信息阶段

`CodeGenerator` 会先收集函数签名：

```text
inc: 返回 i32，参数 i32
main: 返回 i32，无参数
```

然后全局变量 `g` 进入全局作用域：

```text
name = g
ir_name = @g
type = i32
```

进入 `main` 后，局部变量 `a` 进入函数作用域：

```text
name = a
ir_name = %t1
type = i32
```

这里 `%t1` 实际是 `alloca i32` 的结果，也就是变量地址。

### 17.4 IR 生成阶段

全局变量生成：

```llvm
@g = global i32 1
```

函数 `inc` 大致生成：

```llvm
define i32 @inc(i32 %arg0) {
entry:
  %t1 = alloca i32
  store i32 %arg0, i32* %t1
  %t2 = load i32, i32* %t1
  %t3 = add i32 %t2, 1
  ret i32 %t3
}
```

`if (a < 3)` 的条件生成：

```llvm
%v = load i32, i32* %a
%cmp1 = icmp slt i32 %v, 3
%cmp2 = zext i1 %cmp1 to i32
%cond = icmp ne i32 %cmp2, 0
br i1 %cond, label %if.then, label %if.end
```

当前实现为了统一表达式结果，会把比较结果先 `zext` 成 `i32`，再在 `EmitCond()` 中和 0 比较。这个 IR 稍微冗长，但语义正确。

## 18. 关键函数速查表

| 目标 | 主要函数/结构 | 说明 |
| --- | --- | --- |
| 读源文件 | `ReadFile()` | 读取 `testfile.txt` |
| 切 token | `Lexer::Tokenize()` | 词法分析总入口 |
| 跳过注释 | `Lexer::SkipWhitespaceAndComments()` | 支持 `//` 和 `/* ... */` |
| 解析整个程序 | `Parser::ParseProgram()` | 区分全局声明、函数和 main |
| 解析语句 | `Parser::ParseStmt()` | 处理 if/while/return/printf/赋值等 |
| 解析表达式 | `ParseAddExp()` 等 | 按优先级递归下降 |
| 收集函数签名 | `CollectFunctionInfo()` | 支持先调用后定义 |
| 生成内置 IO | `EmitBuiltins()` | 包装 `scanf/printf/putchar` |
| 生成声明 | `EmitDecl()` | 处理全局/局部、标量/数组、const |
| 生成语句 | `EmitStmt()` | 构造控制流和普通语句 IR |
| 生成表达式值 | `EmitScalarExpr()` | 返回 LLVM `i32` 值 |
| 生成条件跳转 | `EmitCond()` | 实现短路求值 |
| 求 LVal 地址 | `EmitLValueRaw()` | 统一变量、数组、数组形参 |
| 数组传参 | `EmitArrayArgument()` | 生成数组首元素/片段指针 |
| 常量求值 | `EvalConstExpr()` | 处理维度、const、全局初始化 |
| 写出 IR | `FunctionIRBuilder::Render()` | 渲染函数 IR |

## 19. 常见问题和定位方法

### 19.1 编译器运行时报 `Unexpected token`

通常是 Parser 某个分支没有覆盖当前语法。

定位方法：

1. 看错误行号。
2. 判断这个位置属于声明、语句还是表达式。
3. 优先检查 `ParseStmt()` 和表达式优先级函数。

例如 `a = getint();` 如果没有在赋值分支中特判 `KwGetInt`，就容易被误解析成普通表达式。

### 19.2 生成的 IR 中基本块没有终结指令

LLVM 基本块必须以 `ret` 或 `br` 结束。

相关代码：

- `FunctionIRBuilder::Terminate()`
- `EmitStmt()` 中 if/while/return/break/continue 分支
- `EmitFunction()` 末尾补默认返回

如果某个 if/while 分支生成后没有 `br` 到汇合块，就会产生非法 IR。

### 19.3 短路求值错误

典型测试：

```c
int count = 0;
int f() {
    count = count + 1;
    return count;
}
int main() {
    if (0 && f()) {}
    if (1 || f()) {}
    printf("%d\n", count);
    return 0;
}
```

正确输出是：

```text
0
```

如果输出不是 0，说明 `&&` 或 `||` 的右侧被提前求值了。应该检查 `EmitCond()`，不要让逻辑运算进入 `EmitScalarExpr()` 的普通二元运算流程。

### 19.4 数组传参错误

重点检查：

- `LLVMParamType()`
- `EmitLValueRaw()`
- `EmitArrayArgument()`

普通数组和数组形参的 GEP 规则不同。普通数组有完整数组对象，所以 GEP 通常以 `i32 0` 进入数组对象；数组形参本身已经是指针，不能照搬完整数组对象的 GEP。

### 19.5 const 数组取值错误

重点检查 `EvalConstExpr()` 中 LVal 分支的行优先下标：

```cpp
flat_index = flat_index * symbol.type.dims[i] + index;
```

如果多维数组 initializer 拍平或下标映射不一致，就会导致 const 数组元素求值错误。

## 20. 和 lex/yacc 实现的关系

当前实现手写了 `Lexer` 和 `Parser`。如果改用 lex/yacc，通常会替换这两层：

```text
Lexer          -> flex .l 文件
Parser         -> bison/yacc .y 文件
AST 结构       -> 仍然需要
CodeGenerator  -> 基本仍然需要
```

也就是说，即使用 lex/yacc，也只是改变“字符如何变 token、token 如何变 AST”的实现方式；符号表、数组地址计算、短路求值和 LLVM IR 生成这些核心代码仍然要自己写。

在本项目里不建议改成 lex/yacc，原因是：

- 当前版本已经通过评测。
- 评测环境未必按 flex/bison 流程构建。
- 任务重点是语义分析和中间代码生成，不是替换语法分析工具。
- yacc 的语义值和 C++ `unique_ptr` AST 结合时需要额外工程处理。

如果课程明确允许并且评测会执行你的 Makefile，那么可以用；否则当前单文件手写实现更稳。

## 21. 如果要补优化接口，应该怎么补

当前代码没有真正的优化开关。若后续确实需要，可以按低风险顺序演进。

第一步只加选项结构：

```cpp
struct CodegenOptions {
    bool enable_optimization = false;
};
```

第二步让 `CodeGenerator` 保存选项：

```cpp
explicit CodeGenerator(const Program &program, CodegenOptions options = {})
    : program_(program), options_(options), current_function_(nullptr) {
    scopes_.push_back({});
}
```

第三步预留 pass 入口：

```cpp
void RunOptimizationPasses(FunctionIRBuilder &builder) {
    if (!options_.enable_optimization) {
        return;
    }
    // 后续在这里做基本块内优化或函数内优化。
}
```

但要注意：当前指令是字符串形式，做严肃优化不方便。真正要做课件中的 DAG、常量传播、死代码删除，最好先把指令结构化。

一个可能的方向：

```cpp
struct Operand {
    enum Kind { Imm, Temp, Global, Label } kind;
    std::string text;
};

struct Instruction {
    std::string opcode;
    std::vector<Operand> operands;
    std::string result;
};
```

这样优化 pass 才能可靠判断“这条指令定义了谁、使用了谁、有没有副作用”。

对当前满分版本来说，最稳妥的做法仍然是：保留现状，不为形式上的优化开关改变核心逻辑。

## 22. 这份实现的优点和局限

优点：

- 单文件，容易提交到课程平台。
- 不依赖 flex/bison/LLVM C++ API，构建环境简单。
- AST、符号表、IR 生成分层清楚。
- 短路求值按控制流生成，符合 C 语义。
- 普通数组、数组片段、数组形参有统一的 LVal 地址逻辑。
- `FunctionIRBuilder` 把临时名、标签、基本块和输出集中管理。

局限：

- IR 指令是字符串，后续优化不如结构化 IR 方便。
- 错误处理主要用于定位实现问题，没有完整课程前序实验那种错误恢复。
- 只覆盖本任务需要的整数 SysY/C 子集，不支持 float 等更大语言范围。
- 没有真正的优化 pass 管线。

这些局限不影响本次任务评分，因为 `task3.md` 的核心是生成正确的 LLVM IR，并由评测机用 `lli` 验证运行结果。
