#include <iostream>
#include <fstream>

using namespace std;

int my_strlen(const char* str) {
    int len = 0;
    while (str[len] != '\0') len++;
    return len;
}

bool my_strcmp(const char* str1, const char* str2) {
    int i = 0;
    while (str1[i] != '\0' && str2[i] != '\0') {
        if (str1[i] != str2[i]) return false;
        i++;
    }
    return str1[i] == str2[i];
}

char* my_strdup(const char* s) {
    int n = my_strlen(s);
    char* r = new char[n + 1];
    for (int i = 0; i <= n; i++) r[i] = s[i];
    return r;
}

struct LexemeBuffer {
    char* data;
    int length;
    int capacity;

    LexemeBuffer() {
        capacity = 16;
        length = 0;
        data = new char[capacity];
        data[0] = '\0';
    }

    ~LexemeBuffer() {
        delete[] data;
    }

    void append(char c) {
        if (length + 1 >= capacity) {
            capacity *= 2;
            char* newData = new char[capacity];
            for (int i = 0; i < length; i++) newData[i] = data[i];
            delete[] data;
            data = newData;
        }
        data[length++] = c;
        data[length] = '\0';
    }

    void clear() {
        length = 0;
        data[0] = '\0';
    }
};

const char* keywords[] = {
    "asm", "Wagarna", "new", "this", "auto", "enum", "operator", "throw", "Mantiqi",
    "explicit", "private", "True", "break", "export", "protected", "try", "case",
    "extern", "public", "typedef", "catch", "False", "register", "typeid", "Harf",
    "Ashriya", "typename", "Adadi", "class", "for", "Wapas", "union", "const",
    "dost", "short", "unsigned", "goto", "signed", "using", "continue", "Agar",
    "sizeof", "virtual", "default", "inline", "static", "Khali", "delete", "volatile",
    "do", "long", "struct", "double", "mutable", "switch", "while", "namespace",
    "template", "Marqazi", "Matn", "input->", "output<-"
};
const int NUM_KEYWORDS = sizeof(keywords) / sizeof(keywords[0]);

bool is_keyword(const char* lexeme) {
    for (int i = 0; i < NUM_KEYWORDS; i++) {
        if (my_strcmp(lexeme, keywords[i])) return true;
    }
    return false;
}

const char* operators[] = {
    "<", ">", "<>", ":=", "==", "+", "-", "++", "+=", "<=", ">=",
    "%", "||", "&&", "!=", "*", "/", "<<", ">>"
};

const int NUM_OPERATORS = sizeof(operators) / sizeof(operators[0]);

bool is_operator(const char* lexeme) {
    for (int i = 0; i < NUM_OPERATORS; i++) {
        if (my_strcmp(lexeme, operators[i])) return true;
    }
    return false;
}

enum CharClass {
    CC_LETTER = 0, CC_E = 1, CC_DIGIT = 2, CC_UNDERSCORE = 3, CC_DOT = 4,
    CC_PLUS_MINUS = 5, CC_QUOTE = 6, CC_OPERATOR = 7, CC_COLON = 8, CC_PUNC = 9,
    CC_SPACE = 10, CC_OTHER = 11, CC_COUNT = 12
};

enum State {
    S_START = 0, S_ID_NO_US = 1, S_ID_VALID = 2, S_NUM_INT = 3, S_SIGN_START = 4,
    S_NUM_FLOAT_WAIT = 5, S_NUM_FLOAT = 6, S_NUM_EXP_WAIT = 7, S_NUM_EXP_SIGN = 8,
    S_NUM_EXP = 9, S_STRING = 10, S_STRING_DONE = 11, S_OP = 12, S_COLON = 13,
    S_COLON_DONE = 14, S_PUNC = 15, S_ERROR = 16, S_DONE = -1
};

CharClass get_char_class(char c) {
    if (c == 'E' || c == 'e') return CC_E;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) return CC_LETTER;
    if (c >= '0' && c <= '9') return CC_DIGIT;
    if (c == '_') return CC_UNDERSCORE;
    if (c == '.') return CC_DOT;
    if (c == '+' || c == '-') return CC_PLUS_MINUS;
    if (c == '"') return CC_QUOTE;
    if (c == '<' || c == '>' || c == '=' || c == '!' || c == '*' || c == '/' || c == '%' || c == '&' || c == '|' || c == ';') return CC_OPERATOR;
    if (c == ':') return CC_COLON;

    if (c == '[' || c == ']' || c == '{' || c == '}' || c == '(' || c == ')' || c == ',') return CC_PUNC;
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') return CC_SPACE;
    return CC_OTHER;
}

int dfa[17][CC_COUNT] = {

    {S_ID_NO_US,   S_ID_NO_US,   S_NUM_INT,  S_ID_VALID, S_ERROR,          S_SIGN_START, S_STRING,      S_OP,     S_COLON,      S_PUNC,  S_START, S_ERROR},
    {S_ID_NO_US,   S_ID_NO_US,   S_ID_NO_US, S_ID_VALID, S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_ID_VALID,   S_ID_VALID,   S_ID_VALID, S_ID_VALID, S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_NUM_EXP_WAIT,S_NUM_INT, S_DONE,     S_NUM_FLOAT_WAIT, S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_DONE,       S_NUM_INT,  S_DONE,     S_NUM_FLOAT_WAIT, S_OP,         S_DONE,        S_OP,     S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_ERROR,      S_ERROR,      S_NUM_FLOAT,S_ERROR,    S_ERROR,          S_ERROR,      S_ERROR,       S_ERROR,  S_ERROR,      S_ERROR, S_ERROR, S_ERROR},
    {S_DONE,       S_NUM_EXP_WAIT,S_NUM_FLOAT,S_DONE,    S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_ERROR,      S_ERROR,      S_NUM_EXP,  S_ERROR,    S_ERROR,          S_NUM_EXP_SIGN,S_ERROR,      S_ERROR,  S_ERROR,      S_ERROR, S_ERROR, S_ERROR},
    {S_ERROR,      S_ERROR,      S_NUM_EXP,  S_ERROR,    S_ERROR,          S_ERROR,      S_ERROR,       S_ERROR,  S_ERROR,      S_ERROR, S_ERROR, S_ERROR},
    {S_DONE,       S_DONE,       S_NUM_EXP,  S_DONE,     S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_STRING,     S_STRING,     S_STRING,   S_STRING,   S_STRING,         S_STRING,     S_STRING_DONE, S_STRING, S_STRING,     S_STRING,S_STRING,S_STRING},
    {S_DONE,       S_DONE,       S_DONE,     S_DONE,     S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_DONE,       S_DONE,     S_DONE,     S_DONE,           S_OP,         S_DONE,        S_OP,     S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_DONE,       S_DONE,     S_DONE,     S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_COLON_DONE, S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_DONE,       S_DONE,     S_DONE,     S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_DONE,       S_DONE,     S_DONE,     S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE},
    {S_DONE,       S_DONE,       S_DONE,     S_DONE,     S_DONE,           S_DONE,       S_DONE,        S_DONE,   S_DONE,       S_DONE,  S_DONE,  S_DONE}
};

#define LEXERR (++lexErrors, errFile)

int gLine = 1, gCol = 0;
int histLine[16], histCol[16], histN = 0;

bool readCh(ifstream& in, char& c) {
    if (!in.get(c)) return false;
    if (histN == 16) {
        for (int i = 1; i < 16; i++) { histLine[i - 1] = histLine[i]; histCol[i - 1] = histCol[i]; }
        histN = 15;
    }
    histLine[histN] = gLine; histCol[histN] = gCol; histN++;
    if (c == '\n') { gLine++; gCol = 0; } else gCol++;
    return true;
}

void unreadCh(ifstream& in, char c) {
    in.putback(c);
    if (histN > 0) { histN--; gLine = histLine[histN]; gCol = histCol[histN]; }
}

void emitTok(ofstream& tok, ofstream& pos, const char* kind, const char* lex, int line, int col) {
    tok << "< " << kind << ", " << lex << " >\n";
    pos << line << " " << col << "\n";
}
#define EMIT(K) emitTok(tokFile, posFile, K, lexeme.data, tokLine, tokCol)

int runLexer(const char* sourcePath, int& lexErrors) {
    ifstream inFile(sourcePath);
    ofstream tokFile("Token.txt");
    ofstream errFile("Error.txt");
    ofstream posFile("TokenPos.txt");
    lexErrors = 0;
    gLine = 1; gCol = 0; histN = 0;
    int tokLine = 1, tokCol = 1;

    if (!inFile.is_open()) {
        cout << "Critical Error: Could not open " << sourcePath << endl;
        return 1;
    }

    LexemeBuffer lexeme;
    int currentState = S_START;
    char c;

    while (readCh(inFile, c)) {
        CharClass cc = get_char_class(c);
        int nextState = dfa[currentState][cc];

        if (nextState == S_DONE) {
            bool consumedCurrentCharacter = false;

            if (currentState == S_ID_NO_US) {

                if ((my_strcmp(lexeme.data, "input") && c == '-') ||
                    (my_strcmp(lexeme.data, "output") && c == '<')) {
                    char second = '\0';
                    bool got = readCh(inFile, second);
                    if (got && ((c == '-' && second == '>') || (c == '<' && second == '-'))) {
                        lexeme.append(c);
                        lexeme.append(second);
                        EMIT("KEYWORD");
                        consumedCurrentCharacter = true;
                    } else {
                        inFile.clear();
                        if (got) unreadCh(inFile, second);
                        LEXERR << "Lexical Error (Invalid arrow keyword): " << lexeme.data << c << "\n";

                    }
                } else if (is_keyword(lexeme.data)) {
                    EMIT("KEYWORD");
                } else {
                    LEXERR << "Lexical Error (Invalid ID, missing underscore): " << lexeme.data << "\n";
                }
            }
            else if (currentState == S_ID_VALID) { EMIT("IDENTIFIER"); }
            else if (currentState == S_NUM_INT || currentState == S_SIGN_START) {

                if (currentState == S_SIGN_START) EMIT("OPERATOR");
                else EMIT("INTEGER");
            }
            else if (currentState == S_NUM_FLOAT) { EMIT("FLOAT"); }
            else if (currentState == S_NUM_EXP) { EMIT("EXPONENTIAL"); }
            else if (currentState == S_STRING_DONE) { EMIT("QUOTED_LITERAL"); }
            else if (currentState == S_OP) {
                if (is_operator(lexeme.data)) EMIT("OPERATOR");
                else LEXERR << "Lexical Error (Invalid operator): " << lexeme.data << "\n";
            }
            else if (currentState == S_COLON && c == '=') {
                lexeme.append(c);
                EMIT("OPERATOR");
                consumedCurrentCharacter = true;
            }
            else if (currentState == S_COLON_DONE || currentState == S_PUNC) {
                EMIT("PUNCTUATION");
            }
            else if (currentState == S_COLON) {
                LEXERR << "Lexical Error (Expected ::): " << lexeme.data << "\n";
            }
            else if (currentState == S_ERROR) {
                LEXERR << "Lexical Error (Malformed token): " << lexeme.data << "\n";
            }

            lexeme.clear();
            currentState = S_START;
            if (!consumedCurrentCharacter) unreadCh(inFile, c);
        }
        else {

            if (nextState != S_START || cc != CC_SPACE) {
                if (lexeme.length == 0) { tokLine = gLine; tokCol = gCol; }
                lexeme.append(c);
            }
            currentState = nextState;
        }
    }

    if (lexeme.length > 0) {
        if (currentState == S_ID_VALID) EMIT("IDENTIFIER");
        else if (currentState == S_ID_NO_US && is_keyword(lexeme.data)) EMIT("KEYWORD");
        else if (currentState == S_NUM_INT) EMIT("INTEGER");
        else if (currentState == S_NUM_FLOAT) EMIT("FLOAT");
        else if (currentState == S_NUM_EXP) EMIT("EXPONENTIAL");
        else if (currentState == S_STRING_DONE) EMIT("QUOTED_LITERAL");
        else if (currentState == S_OP && is_operator(lexeme.data)) EMIT("OPERATOR");
        else if (currentState == S_SIGN_START && is_operator(lexeme.data)) EMIT("OPERATOR");
        else if (currentState == S_PUNC || currentState == S_COLON_DONE) EMIT("PUNCTUATION");
        else if (currentState == S_COLON) LEXERR << "Lexical Error (Expected ::): " << lexeme.data << "\n";
        else if (currentState == S_OP) LEXERR << "Lexical Error (Invalid operator): " << lexeme.data << "\n";
        else LEXERR << "Lexical Error (Unexpected EOF): " << lexeme.data << "\n";
    }

    inFile.close();
    tokFile.close();
    errFile.close();
    posFile.close();

    cout << "Scanning complete. Check Token.txt and Error.txt" << endl;
    return 0;
}

enum Sym {
    T_ADADI = 0, T_ASHRIYA, T_HARF, T_MATN, T_MANTIQI, T_MARQAZI,
    T_FOR, T_WHILE, T_AGAR, T_WAGARNA,
    T_ID, T_NUM,
    T_LPAREN, T_RPAREN, T_LBRACE, T_RBRACE, T_COMMA, T_DCOLON, T_ASSIGN,
    T_EQ, T_LT, T_GT, T_LE, T_GE, T_NE, T_DIAMOND,
    T_PLUS, T_MINUS, T_STAR, T_SLASH,
    T_END,
    T_UNKNOWN,
    T_COUNT,

    N_PROGRAM = T_COUNT, N_PROGTAIL, N_FUNCTAIL, N_TYPE, N_OTYPE, N_ARGLIST, N_ARGTAIL,
    N_ARG, N_DECL, N_IDENTLIST, N_IDENTTAIL, N_STMT, N_FOR, N_OPTEXPR, N_WHILE, N_IF,
    N_ELSE, N_COMP, N_STMTLIST, N_EXPR, N_EXPRTAIL, N_RVREST, N_RVTAIL, N_COMPARE,
    N_MAG, N_MAGTAIL, N_TERM, N_TERMTAIL, N_FACTOR, N_PFACTOR, N_M, N_N,

    ACT_BASE,
    A_END = ACT_BASE, A_STMT_EXPR, A_STMT_NULL, A_STMT_COPY,
    A_FOR_INIT, A_FOR_COND, A_FOR_INCR, A_FOR_BACKN, A_FOR_BODY, A_FOR_END,
    A_OPT_FULL, A_OPT_EMPTY,
    A_WHILE_COND, A_WHILE_BODY, A_WHILE_END,
    A_IF_COND, A_IF_THEN, A_IF_INH, A_IF_COPY,
    A_ELSE_MARK, A_ELSE_END, A_ELSE_EMPTY,
    A_COMP_INIT, A_COMP_COPY,
    A_LIST_MARK, A_LIST_PREV, A_LIST_COPY, A_LIST_EMPTY,
    A_EXPR_ID, A_EXPR_COPY_T, A_EXPR_COPY_R, A_RV_IN,
    A_ASSIGN, A_TAIL_RV, A_TAIL_COPY,
    A_TT_IN, A_MT_IN, A_RT_IN, A_RVREST_COPY,
    A_REL_LEFT, A_REL_EMIT, A_REL_COPY, A_REL_EMPTY, A_CMP_OP,
    A_MAG_IN, A_MAG_COPY, A_ADD, A_SUB, A_MT_COPY, A_MT_EMPTY,
    A_TERM_IN, A_TERM_COPY, A_MUL, A_DIV, A_TTAIL_COPY, A_TT_EMPTY,
    A_FACTOR_ID, A_FACTOR_P, A_PAREN, A_NUM, A_M, A_N,
    SYM_COUNT
};

const char* gramNames[ACT_BASE] = {
    "Adadi", "Ashriya", "Harf", "Matn", "Mantiqi", "Marqazi",
    "for", "while", "Agar", "Wagarna",
    "ID", "NUM",
    "(", ")", "{", "}", ",", "::", ":=",
    "==", "<", ">", "<=", ">=", "!=", "<>",
    "+", "-", "*", "/",
    "$", "other",
    "Program", "ProgTail", "FuncTail", "Type", "OType", "ArgList", "ArgTail",
    "Arg", "Declaration", "IdentList", "IdentTail", "Stmt", "ForStmt", "OptExpr", "WhileStmt", "IfStmt",
    "ElsePart", "CompStmt", "StmtList", "Expr", "ExprTail", "RvRest", "RvalueTail", "Compare",
    "Mag", "MagTail", "Term", "TermTail", "Factor", "PFactor", "M", "N"
};

struct ActInfo { const char* name; const char* sdt; };

const ActInfo actInfo[] = {
    {"#End",        "backpatch(CompStmt.nextlist, nextinstr); emit(\"end\")"},
    {"#StmtExpr",   "discard(Expr); Stmt.nextlist = {}"},
    {"#StmtNull",   "Stmt.nextlist = {}"},
    {"#StmtCopy",   "Stmt.nextlist = ForStmt/WhileStmt/IfStmt/CompStmt.nextlist"},
    {"#ForInit",    "discard(Expr1)"},
    {"#ForCond",    "if OptExpr2.empty: C.truelist = makelist(nextinstr); emit(\"goto _\"); C.falselist = {} else (C.truelist, C.falselist) = toCond(OptExpr2)"},
    {"#ForIncr",    "if not OptExpr3.empty: discard(OptExpr3)"},
    {"#ForBackN",   "backpatch(N.nextlist, M1.instr)"},
    {"#ForBody",    "backpatch(C.truelist, M3.instr)"},
    {"#ForEnd",     "backpatch(Stmt1.nextlist, M2.instr); emit(\"goto\" M2.instr); ForStmt.nextlist = C.falselist"},
    {"#OptFull",    "OptExpr.empty = false; copy all attributes of Expr"},
    {"#OptEmpty",   "OptExpr.empty = true"},
    {"#WhileCond",  "(C.truelist, C.falselist) = toCond(Expr)"},
    {"#WhileBody",  "backpatch(C.truelist, M2.instr)"},
    {"#WhileEnd",   "backpatch(Stmt1.nextlist, M1.instr); emit(\"goto\" M1.instr); WhileStmt.nextlist = C.falselist"},
    {"#IfCond",     "(C.truelist, C.falselist) = toCond(Expr)"},
    {"#IfThen",     "backpatch(C.truelist, M1.instr)"},
    {"#IfInh",      "ElsePart.falselist = C.falselist; ElsePart.thenlist = CompStmt1.nextlist"},
    {"#IfCopy",     "IfStmt.nextlist = ElsePart.nextlist"},
    {"#ElseMark",   "backpatch(ElsePart.falselist, M2.instr)"},
    {"#ElseEnd",    "ElsePart.nextlist = merge(ElsePart.thenlist, N.nextlist, CompStmt2.nextlist)"},
    {"#ElseEmpty",  "ElsePart.nextlist = merge(ElsePart.thenlist, ElsePart.falselist)"},
    {"#CompInit",   "StmtList.prev = {}"},
    {"#CompCopy",   "CompStmt.nextlist = StmtList.nextlist"},
    {"#ListMark",   "backpatch(StmtList.prev, M.instr)"},
    {"#ListPrev",   "StmtList1.prev = Stmt.nextlist"},
    {"#ListCopy",   "StmtList.nextlist = StmtList1.nextlist"},
    {"#ListEmpty",  "StmtList.nextlist = StmtList.prev"},
    {"#ExprId",     "ExprTail.id = identifier.lexeme"},
    {"#ExprCopyT",  "Expr.* = ExprTail.s"},
    {"#ExprCopyR",  "Expr.* = RvRest.s"},
    {"#RvIn",       "RvRest.in = PFactor.place"},
    {"#Assign",     "emit(ExprTail.id \"=\" toValue(Expr1)); ExprTail.s.kind = VAL; ExprTail.s.place = ExprTail.id"},
    {"#TailRv",     "RvRest.in = ExprTail.id"},
    {"#TailCopy",   "ExprTail.s = RvRest.s"},
    {"#TTIn",       "TermTail.in = RvRest.in"},
    {"#MTIn",       "MagTail.in = TermTail.syn"},
    {"#RTIn",       "RvalueTail.i = (VAL, MagTail.syn, {}, {})"},
    {"#RvRestCopy", "RvRest.s = RvalueTail.s"},
    {"#RelLeft",    "p = toValue(RvalueTail.i)"},
    {"#RelEmit",    "RvalueTail1.i = (REL, makelist(nextinstr), makelist(nextinstr + 1)); emit(\"if\" p Compare.op Mag.place \"goto _\"); emit(\"goto _\")"},
    {"#RelCopy",    "RvalueTail.s = RvalueTail1.s"},
    {"#RelEmpty",   "RvalueTail.s = RvalueTail.i"},
    {"#CmpOp",      "Compare.op = operator (<> is written as !=)"},
    {"#MagIn",      "MagTail.in = Term.place"},
    {"#MagCopy",    "Mag.place = MagTail.syn"},
    {"#Add",        "t = newtemp(); emit(t \"=\" MagTail.in \"+\" Term.place); MagTail1.in = t"},
    {"#Sub",        "t = newtemp(); emit(t \"=\" MagTail.in \"-\" Term.place); MagTail1.in = t"},
    {"#MTCopy",     "MagTail.syn = MagTail1.syn"},
    {"#MTEmpty",    "MagTail.syn = MagTail.in"},
    {"#TermIn",     "TermTail.in = Factor.place"},
    {"#TermCopy",   "Term.place = TermTail.syn"},
    {"#Mul",        "t = newtemp(); emit(t \"=\" TermTail.in \"*\" Factor.place); TermTail1.in = t"},
    {"#Div",        "t = newtemp(); emit(t \"=\" TermTail.in \"/\" Factor.place); TermTail1.in = t"},
    {"#TTCopy",     "TermTail.syn = TermTail1.syn"},
    {"#TTEmpty",    "TermTail.syn = TermTail.in"},
    {"#FactorId",   "Factor.place = identifier.lexeme"},
    {"#FactorP",    "Factor.place = PFactor.place"},
    {"#Paren",      "PFactor.place = toValue(Expr)"},
    {"#Num",        "PFactor.place = number.lexeme"},
    {"#M",          "M.instr = nextinstr"},
    {"#N",          "N.nextlist = makelist(nextinstr); emit(\"goto _\")"}
};
static_assert(sizeof(actInfo) / sizeof(actInfo[0]) == SYM_COUNT - ACT_BASE, "one ActInfo per action symbol");

bool isTerminal(int s) { return s < T_COUNT; }
bool isAction(int s) { return s >= ACT_BASE; }
bool isNonTerminal(int s) { return s >= T_COUNT && s < ACT_BASE; }

const char* symName(int s) { return isAction(s) ? actInfo[s - ACT_BASE].name : gramNames[s]; }

const int MAX_RHS = 20;

struct Prod {
    int lhs;
    int a3Rule;
    int len;
    int rhs[MAX_RHS];
};

const Prod prods[] = {
    {0, 0, 0, {}},
    {N_PROGRAM,   1, 2, {T_ADADI, N_PROGTAIL}},
    {N_PROGRAM,   1, 2, {N_OTYPE, N_FUNCTAIL}},
    {N_PROGTAIL,  2, 5, {T_MARQAZI, T_LPAREN, T_RPAREN, N_COMP, A_END}},
    {N_PROGTAIL,  2, 1, {N_FUNCTAIL}},
    {N_FUNCTAIL,  3, 6, {T_ID, T_LPAREN, N_ARGLIST, T_RPAREN, N_COMP, A_END}},
    {N_TYPE,      4, 1, {T_ADADI}},
    {N_TYPE,      4, 1, {N_OTYPE}},
    {N_OTYPE,     5, 1, {T_ASHRIYA}},
    {N_OTYPE,     5, 1, {T_HARF}},
    {N_OTYPE,     5, 1, {T_MATN}},
    {N_OTYPE,     5, 1, {T_MANTIQI}},
    {N_ARGLIST,   6, 2, {N_ARG, N_ARGTAIL}},
    {N_ARGTAIL,   7, 3, {T_COMMA, N_ARG, N_ARGTAIL}},
    {N_ARGTAIL,   7, 0, {}},
    {N_ARG,       8, 2, {N_TYPE, T_ID}},
    {N_DECL,      9, 3, {N_TYPE, N_IDENTLIST, T_DCOLON}},
    {N_IDENTLIST, 10, 2, {T_ID, N_IDENTTAIL}},
    {N_IDENTTAIL, 11, 2, {T_COMMA, N_IDENTLIST}},
    {N_IDENTTAIL, 11, 0, {}},
    {N_STMT,      12, 2, {N_FOR, A_STMT_COPY}},
    {N_STMT,      12, 2, {N_WHILE, A_STMT_COPY}},
    {N_STMT,      12, 3, {N_EXPR, A_STMT_EXPR, T_DCOLON}},
    {N_STMT,      12, 2, {N_IF, A_STMT_COPY}},
    {N_STMT,      12, 2, {N_COMP, A_STMT_COPY}},
    {N_STMT,      12, 2, {N_DECL, A_STMT_NULL}},
    {N_STMT,      12, 2, {T_DCOLON, A_STMT_NULL}},
    {N_FOR,       13, 19, {T_FOR, T_LPAREN, N_EXPR, A_FOR_INIT, T_DCOLON,
                           N_M, N_OPTEXPR, A_FOR_COND, T_DCOLON,
                           N_M, N_OPTEXPR, A_FOR_INCR, N_N, A_FOR_BACKN, T_RPAREN,
                           N_M, A_FOR_BODY, N_STMT, A_FOR_END}},
    {N_OPTEXPR,   14, 2, {N_EXPR, A_OPT_FULL}},
    {N_OPTEXPR,   14, 1, {A_OPT_EMPTY}},
    {N_WHILE,     15, 10, {T_WHILE, N_M, T_LPAREN, N_EXPR, A_WHILE_COND, T_RPAREN,
                           N_M, A_WHILE_BODY, N_STMT, A_WHILE_END}},
    {N_IF,        16, 11, {T_AGAR, T_LPAREN, N_EXPR, A_IF_COND, T_RPAREN,
                           N_M, A_IF_THEN, N_COMP, A_IF_INH, N_ELSE, A_IF_COPY}},
    {N_ELSE,      17, 6, {T_WAGARNA, N_N, N_M, A_ELSE_MARK, N_COMP, A_ELSE_END}},
    {N_ELSE,      17, 1, {A_ELSE_EMPTY}},
    {N_COMP,      18, 5, {T_LBRACE, A_COMP_INIT, N_STMTLIST, A_COMP_COPY, T_RBRACE}},
    {N_STMTLIST,  19, 6, {N_M, A_LIST_MARK, N_STMT, A_LIST_PREV, N_STMTLIST, A_LIST_COPY}},
    {N_STMTLIST,  19, 1, {A_LIST_EMPTY}},
    {N_EXPR,      20, 4, {T_ID, A_EXPR_ID, N_EXPRTAIL, A_EXPR_COPY_T}},
    {N_EXPR,      20, 4, {N_PFACTOR, A_RV_IN, N_RVREST, A_EXPR_COPY_R}},
    {N_EXPRTAIL,  21, 3, {T_ASSIGN, N_EXPR, A_ASSIGN}},
    {N_EXPRTAIL,  21, 3, {A_TAIL_RV, N_RVREST, A_TAIL_COPY}},
    {N_RVREST,    22, 7, {A_TT_IN, N_TERMTAIL, A_MT_IN, N_MAGTAIL, A_RT_IN, N_RVTAIL, A_RVREST_COPY}},
    {N_RVTAIL,    23, 6, {A_REL_LEFT, N_COMPARE, N_MAG, A_REL_EMIT, N_RVTAIL, A_REL_COPY}},
    {N_RVTAIL,    23, 1, {A_REL_EMPTY}},
    {N_COMPARE,   24, 2, {T_EQ, A_CMP_OP}},
    {N_COMPARE,   24, 2, {T_LT, A_CMP_OP}},
    {N_COMPARE,   24, 2, {T_GT, A_CMP_OP}},
    {N_COMPARE,   24, 2, {T_LE, A_CMP_OP}},
    {N_COMPARE,   24, 2, {T_GE, A_CMP_OP}},
    {N_COMPARE,   24, 2, {T_NE, A_CMP_OP}},
    {N_COMPARE,   24, 2, {T_DIAMOND, A_CMP_OP}},
    {N_MAG,       25, 4, {N_TERM, A_MAG_IN, N_MAGTAIL, A_MAG_COPY}},
    {N_MAGTAIL,   26, 5, {T_PLUS, N_TERM, A_ADD, N_MAGTAIL, A_MT_COPY}},
    {N_MAGTAIL,   26, 5, {T_MINUS, N_TERM, A_SUB, N_MAGTAIL, A_MT_COPY}},
    {N_MAGTAIL,   26, 1, {A_MT_EMPTY}},
    {N_TERM,      27, 4, {N_FACTOR, A_TERM_IN, N_TERMTAIL, A_TERM_COPY}},
    {N_TERMTAIL,  28, 5, {T_STAR, N_FACTOR, A_MUL, N_TERMTAIL, A_TTAIL_COPY}},
    {N_TERMTAIL,  28, 5, {T_SLASH, N_FACTOR, A_DIV, N_TERMTAIL, A_TTAIL_COPY}},
    {N_TERMTAIL,  28, 1, {A_TT_EMPTY}},
    {N_FACTOR,    29, 2, {T_ID, A_FACTOR_ID}},
    {N_FACTOR,    29, 2, {N_PFACTOR, A_FACTOR_P}},
    {N_PFACTOR,   30, 4, {T_LPAREN, N_EXPR, A_PAREN, T_RPAREN}},
    {N_PFACTOR,   30, 2, {T_NUM, A_NUM}},
    {N_M,         31, 1, {A_M}},
    {N_N,         32, 1, {A_N}}
};
const int NUM_PRODS = sizeof(prods) / sizeof(prods[0]);

bool nullable[SYM_COUNT];
bool firstSet[SYM_COUNT][T_COUNT];
bool followSet[SYM_COUNT][T_COUNT];
int  parseTable[SYM_COUNT][T_COUNT];

void writeProd(ostream& os, int p) {
    os << symName(prods[p].lhs) << " -> ";
    bool onlyActions = true;
    for (int i = 0; i < prods[p].len; i++) if (!isAction(prods[p].rhs[i])) onlyActions = false;
    if (onlyActions) os << "epsilon";
    for (int i = 0; i < prods[p].len; i++) {
        if (i || onlyActions) os << " ";
        os << symName(prods[p].rhs[i]);
    }
}

void firstOfRhs(int p, bool out[T_COUNT], bool& rhsNullable) {
    for (int t = 0; t < T_COUNT; t++) out[t] = false;
    rhsNullable = true;
    for (int i = 0; i < prods[p].len; i++) {
        int s = prods[p].rhs[i];
        for (int t = 0; t < T_COUNT; t++) if (firstSet[s][t]) out[t] = true;
        if (!nullable[s]) { rhsNullable = false; break; }
    }
}

int buildParserTables() {
    for (int s = 0; s < SYM_COUNT; s++) {
        nullable[s] = isAction(s);
        for (int t = 0; t < T_COUNT; t++) { firstSet[s][t] = false; followSet[s][t] = false; parseTable[s][t] = -1; }
    }
    for (int t = 0; t < T_COUNT; t++) firstSet[t][t] = true;

    bool changed = true;
    while (changed) {
        changed = false;
        for (int p = 1; p < NUM_PRODS; p++) {
            if (nullable[prods[p].lhs]) continue;
            bool all = true;
            for (int i = 0; i < prods[p].len; i++) if (!nullable[prods[p].rhs[i]]) { all = false; break; }
            if (all) { nullable[prods[p].lhs] = true; changed = true; }
        }
    }

    changed = true;
    while (changed) {
        changed = false;
        for (int p = 1; p < NUM_PRODS; p++) {
            int A = prods[p].lhs;
            for (int i = 0; i < prods[p].len; i++) {
                int Y = prods[p].rhs[i];
                for (int t = 0; t < T_COUNT; t++)
                    if (firstSet[Y][t] && !firstSet[A][t]) { firstSet[A][t] = true; changed = true; }
                if (!nullable[Y]) break;
            }
        }
    }

    followSet[N_PROGRAM][T_END] = true;
    changed = true;
    while (changed) {
        changed = false;
        for (int p = 1; p < NUM_PRODS; p++) {
            for (int i = 0; i < prods[p].len; i++) {
                int B = prods[p].rhs[i];
                if (!isNonTerminal(B)) continue;
                bool restNullable = true;
                for (int j = i + 1; j < prods[p].len; j++) {
                    int Y = prods[p].rhs[j];
                    for (int t = 0; t < T_COUNT; t++)
                        if (firstSet[Y][t] && !followSet[B][t]) { followSet[B][t] = true; changed = true; }
                    if (!nullable[Y]) { restNullable = false; break; }
                }
                if (restNullable) {
                    int A = prods[p].lhs;
                    for (int t = 0; t < T_COUNT; t++)
                        if (followSet[A][t] && !followSet[B][t]) { followSet[B][t] = true; changed = true; }
                }
            }
        }
    }

    int conflicts = 0;
    for (int p = 1; p < NUM_PRODS; p++) {
        bool f[T_COUNT];
        bool rhsNullable;
        firstOfRhs(p, f, rhsNullable);
        int A = prods[p].lhs;
        for (int t = 0; t < T_COUNT; t++) {
            bool put = f[t] || (rhsNullable && followSet[A][t]);
            if (!put) continue;
            if (parseTable[A][t] != -1 && parseTable[A][t] != p) conflicts++;
            else parseTable[A][t] = p;
        }
    }
    return conflicts;
}

bool isPopBox(int A, int t) { return followSet[A][t] || t == T_END; }

void dumpTables(int conflicts) {
    ofstream out("ParsingTable.txt");
    out << "=== LL(1) PRODUCTIONS WITH ACTION SYMBOLS (Assignment 3, Task 2) ===\n";
    out << "Numbers on the left are used in the table; [A3 n] is the rule number in Assignment 3.\n";
    for (int p = 1; p < NUM_PRODS; p++) {
        out << p << ": ";
        writeProd(out, p);
        out << "   [A3 " << prods[p].a3Rule << "]\n";
    }

    out << "\n=== ACTION SYMBOLS (semantic actions of the Assignment 3 SDT) ===\n";
    for (int a = ACT_BASE; a < SYM_COUNT; a++) {
        out.setf(ios::left);
        out.width(12);
        out << symName(a);
        out.unsetf(ios::left);
        out << "{ " << actInfo[a - ACT_BASE].sdt << " }\n";
    }

    out << "\n=== FIRST SETS (action symbols derive epsilon) ===\n";
    for (int s = T_COUNT; s < ACT_BASE; s++) {
        out << "FIRST(" << symName(s) << ") = { ";
        bool first = true;
        for (int t = 0; t < T_COUNT; t++) if (firstSet[s][t]) { if (!first) out << ", "; out << symName(t); first = false; }
        if (nullable[s]) { if (!first) out << ", "; out << "epsilon"; }
        out << " }\n";
    }

    out << "\n=== FOLLOW SETS ===\n";
    for (int s = T_COUNT; s < ACT_BASE; s++) {
        out << "FOLLOW(" << symName(s) << ") = { ";
        bool first = true;
        for (int t = 0; t < T_COUNT; t++) if (followSet[s][t]) { if (!first) out << ", "; out << symName(t); first = false; }
        out << " }\n";
    }

    out << "\n=== TABLE M (n = production, Pop, Scan) ===\n";
    out.setf(ios::left);
    out.width(12); out << "M";
    for (int t = 0; t < T_UNKNOWN; t++) { out.width(9); out << symName(t); }
    out << "\n";
    for (int s = T_COUNT; s < ACT_BASE; s++) {
        out.width(12); out << symName(s);
        for (int t = 0; t < T_UNKNOWN; t++) {
            out.width(9);
            if (parseTable[s][t] >= 0) out << parseTable[s][t];
            else out << (isPopBox(s, t) ? "Pop" : "Scan");
        }
        out << "\n";
    }
    out << "(column 'other' = any token outside the grammar: Scan in every row)\n";

    out << "\n=== TABLE M, productions only: M[NonTerminal, Terminal] = n ===\n";
    for (int s = T_COUNT; s < ACT_BASE; s++) {
        for (int t = 0; t < T_COUNT; t++) {
            if (parseTable[s][t] >= 0) {
                out << "M[" << symName(s) << "," << symName(t) << "] = " << parseTable[s][t] << ": ";
                writeProd(out, parseTable[s][t]);
                out << "\n";
            }
        }
    }
    out << "\nTable conflicts: " << conflicts << (conflicts == 0 ? "  (grammar is LL(1))" : "  (NOT LL(1)!)") << "\n";
    out.close();
}

struct Stack {
    int* data;
    int top;
    int capacity;

    Stack() { capacity = 32; top = -1; data = new int[capacity]; }
    ~Stack() { delete[] data; }

    void push(int v) {
        if (top + 1 >= capacity) {
            capacity *= 2;
            int* nd = new int[capacity];
            for (int i = 0; i <= top; i++) nd[i] = data[i];
            delete[] data;
            data = nd;
        }
        data[++top] = v;
    }
    int pop() { return data[top--]; }
    int peek() const { return data[top]; }
};

struct Token {
    int term;
    char* kind;
    char* lexeme;
    int line;
    int col;
};

Token* toks = 0;
int numToks = 0;
int tokCap = 0;

void addToken(int term, const char* kind, const char* lexeme, int line, int col) {
    if (numToks >= tokCap) {
        int newCap = tokCap == 0 ? 64 : tokCap * 2;
        Token* nt = new Token[newCap];
        for (int i = 0; i < numToks; i++) nt[i] = toks[i];
        delete[] toks;
        toks = nt;
        tokCap = newCap;
    }
    toks[numToks].term = term;
    toks[numToks].kind = my_strdup(kind);
    toks[numToks].lexeme = my_strdup(lexeme);
    toks[numToks].line = line;
    toks[numToks].col = col;
    numToks++;
}

void freeTokens() {
    for (int i = 0; i < numToks; i++) { delete[] toks[i].kind; delete[] toks[i].lexeme; }
    delete[] toks;
    toks = 0; numToks = 0; tokCap = 0;
}

struct LexMap { const char* text; int term; };
const LexMap lexMap[] = {
    {"Adadi", T_ADADI}, {"Ashriya", T_ASHRIYA}, {"Harf", T_HARF}, {"Matn", T_MATN},
    {"Mantiqi", T_MANTIQI}, {"Marqazi", T_MARQAZI}, {"for", T_FOR}, {"while", T_WHILE},
    {"Agar", T_AGAR}, {"Wagarna", T_WAGARNA},
    {"(", T_LPAREN}, {")", T_RPAREN}, {"{", T_LBRACE}, {"}", T_RBRACE},
    {",", T_COMMA}, {"::", T_DCOLON}, {":=", T_ASSIGN},
    {"==", T_EQ}, {"<", T_LT}, {">", T_GT}, {"<=", T_LE}, {">=", T_GE},
    {"!=", T_NE}, {"<>", T_DIAMOND},
    {"+", T_PLUS}, {"-", T_MINUS}, {"*", T_STAR}, {"/", T_SLASH}
};
const int NUM_LEXMAP = sizeof(lexMap) / sizeof(lexMap[0]);

int mapToken(const char* kind, const char* lexeme) {
    if (my_strcmp(kind, "IDENTIFIER")) return T_ID;
    if (my_strcmp(kind, "INTEGER") || my_strcmp(kind, "FLOAT") || my_strcmp(kind, "EXPONENTIAL")) return T_NUM;
    if (my_strcmp(kind, "KEYWORD") || my_strcmp(kind, "OPERATOR") || my_strcmp(kind, "PUNCTUATION")) {
        for (int i = 0; i < NUM_LEXMAP; i++)
            if (my_strcmp(lexeme, lexMap[i].text)) return lexMap[i].term;
    }
    return T_UNKNOWN;
}

bool loadTokens(const char* path, const char* posPath) {
    ifstream in(path);
    if (!in.is_open()) return false;
    ifstream posIn(posPath);
    char line[4096];
    while (in.getline(line, sizeof(line))) {
        int len = my_strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) line[--len] = '\0';
        if (len < 6 || line[0] != '<') continue;
        int comma = -1;
        for (int i = 2; i < len; i++) if (line[i] == ',') { comma = i; break; }
        if (comma < 0) continue;
        char kind[32];
        int k = 0;
        for (int i = 2; i < comma && k < 31; i++) kind[k++] = line[i];
        kind[k] = '\0';
        char lex[4096];
        int l = 0;
        for (int i = comma + 2; i <= len - 3 && l < 4095; i++) lex[l++] = line[i];
        lex[l] = '\0';
        int tl = 0, tc = 0;
        if (posIn.is_open()) { if (!(posIn >> tl >> tc)) { tl = 0; tc = 0; } }
        addToken(mapToken(kind, lex), kind, lex, tl, tc);
    }
    addToken(T_END, "END", "$", 0, 0);
    in.close();
    return true;
}

void writeStack(ostream& os, const Stack& st) {
    for (int i = st.top; i >= 0; i--) {
        os << symName(st.data[i]);
        if (i > 0) os << " ";
    }
}

void writeInput(ostream& os, int pos) {
    for (int i = pos; i < numToks; i++) {
        if (toks[i].term == T_UNKNOWN) os << toks[i].lexeme;
        else os << symName(toks[i].term);
        if (i + 1 < numToks) os << " ";
    }
}

void writeTokText(ostream& os, int pos) {
    if (toks[pos].term == T_END) os << "end of input";
    else os << "\"" << toks[pos].lexeme << "\"";
}

void writeLoc(ostream& os, int pos) {
    if (toks[pos].line > 0) os << "line " << toks[pos].line << " col " << toks[pos].col;
    else if (toks[pos].term == T_END) os << "end of input";
    else os << "token #" << (pos + 1);
}

void writeShortError(ostream& os, int errNo, int kind, int X, int pos) {
    os << "E" << errNo << " ";
    writeLoc(os, pos);
    os << ": ";
    if (kind == 0) { os << "unexpected "; writeTokText(os, pos); os << " in " << symName(X); }
    else if (kind == 1) { os << "expected \"" << symName(X) << "\" but found "; writeTokText(os, pos); }
    else { os << "unexpected "; writeTokText(os, pos); os << " after the end of the program"; }
}

void logError(ostream& os, int errNo, int step, int kind, int X, int pos) {
    writeShortError(os, errNo, kind, X, pos);
    os << "   [parser step " << step << "]\n";
    if (kind == 0) {
        os << "    expected one of: ";
        bool first = true;
        for (int t = 0; t < T_UNKNOWN; t++) {
            if (parseTable[X][t] >= 0) { if (!first) os << ", "; os << symName(t); first = false; }
        }
        os << "\n";
    }
}

const int FIRST_INSTR = 100;

struct StrPool {
    char** items;
    int n;
    int cap;

    StrPool() { items = 0; n = 0; cap = 0; }

    const char* add(const char* s) {
        if (n >= cap) {
            int newCap = cap == 0 ? 64 : cap * 2;
            char** ni = new char*[newCap];
            for (int i = 0; i < n; i++) ni[i] = items[i];
            delete[] items;
            items = ni;
            cap = newCap;
        }
        items[n] = my_strdup(s);
        return items[n++];
    }

    void clear() {
        for (int i = 0; i < n; i++) delete[] items[i];
        delete[] items;
        items = 0; n = 0; cap = 0;
    }
};

StrPool strPool;

const char* intToStr(int v) {
    char buf[16];
    int len = 0;
    bool neg = v < 0;
    if (neg) v = -v;
    do { buf[len++] = (char)('0' + v % 10); v /= 10; } while (v > 0);
    if (neg) buf[len++] = '-';
    char out[16];
    for (int i = 0; i < len; i++) out[i] = buf[len - 1 - i];
    out[len] = '\0';
    return strPool.add(out);
}

const char* concat2(const char* a, const char* b) {
    int la = my_strlen(a), lb = my_strlen(b);
    char* r = new char[la + lb + 1];
    for (int i = 0; i < la; i++) r[i] = a[i];
    for (int i = 0; i <= lb; i++) r[la + i] = b[i];
    const char* pooled = strPool.add(r);
    delete[] r;
    return pooled;
}

struct IntList {
    int* data;
    int n;
};

struct ListPool {
    IntList* lists;
    int n;
    int cap;

    ListPool() { lists = 0; n = 0; cap = 0; }

    int create() {
        if (n >= cap) {
            int newCap = cap == 0 ? 32 : cap * 2;
            IntList* nl = new IntList[newCap];
            for (int i = 0; i < n; i++) nl[i] = lists[i];
            delete[] lists;
            lists = nl;
            cap = newCap;
        }
        lists[n].data = 0;
        lists[n].n = 0;
        return n++;
    }

    void append(int id, int v) {
        IntList& l = lists[id];
        int* nd = new int[l.n + 1];
        for (int i = 0; i < l.n; i++) nd[i] = l.data[i];
        nd[l.n] = v;
        delete[] l.data;
        l.data = nd;
        l.n++;
    }

    void clear() {
        for (int i = 0; i < n; i++) delete[] lists[i].data;
        delete[] lists;
        lists = 0; n = 0; cap = 0;
    }
};

ListPool listPool;
int EMPTY_LIST = -1;

enum QuadOp { Q_COPY, Q_BIN, Q_IF, Q_GOTO, Q_END };

struct Quad {
    int op;
    const char* result;
    const char* arg1;
    const char* oper;
    const char* arg2;
    int target;
};

struct QuadArray {
    Quad* q;
    int n;
    int cap;

    QuadArray() { q = 0; n = 0; cap = 0; }

    int nextinstr() const { return FIRST_INSTR + n; }

    int add(int op, const char* result, const char* arg1, const char* oper, const char* arg2, int target) {
        if (n >= cap) {
            int newCap = cap == 0 ? 64 : cap * 2;
            Quad* nq = new Quad[newCap];
            for (int i = 0; i < n; i++) nq[i] = q[i];
            delete[] q;
            q = nq;
            cap = newCap;
        }
        q[n].op = op; q[n].result = result; q[n].arg1 = arg1;
        q[n].oper = oper; q[n].arg2 = arg2; q[n].target = target;
        return FIRST_INSTR + n++;
    }

    Quad& at(int instr) { return q[instr - FIRST_INSTR]; }

    void clear() { delete[] q; q = 0; n = 0; cap = 0; }
};

QuadArray quads;
int tempCount = 0;
int logCount = 0;
ostream* gTrace = 0;
ofstream* gLog = 0;
bool semFailed = false;
const char* lastLexeme = "";

void writeQuad(ostream& os, int instr) {
    Quad& x = quads.at(instr);
    os << instr << ": ";
    switch (x.op) {
        case Q_COPY: os << x.result << " = " << x.arg1; break;
        case Q_BIN:  os << x.result << " = " << x.arg1 << " " << x.oper << " " << x.arg2; break;
        case Q_IF:   os << "if " << x.arg1 << " " << x.oper << " " << x.arg2 << " goto "; break;
        case Q_GOTO: os << "goto "; break;
        case Q_END:  os << "end"; break;
    }
    if (x.op == Q_IF || x.op == Q_GOTO) {
        if (x.target < 0) os << "_";
        else os << x.target;
    }
}

int emitQuad(int op, const char* result, const char* arg1, const char* oper, const char* arg2, int target) {
    int instr = quads.add(op, result, arg1, oper, arg2, target);
    if (gTrace) { *gTrace << " => emit "; writeQuad(*gTrace, instr); }
    return instr;
}

const char* newtemp() { return concat2("t", intToStr(++tempCount)); }

ostream& logEvent() {
    ++logCount;
    if (logCount < 10) *gLog << "  ";
    else if (logCount < 100) *gLog << " ";
    *gLog << logCount << ". ";
    return *gLog;
}

void writeList(ostream& os, int id) {
    os << "{";
    if (id >= 0) {
        for (int i = 0; i < listPool.lists[id].n; i++) {
            if (i) os << ", ";
            os << listPool.lists[id].data[i];
        }
    }
    os << "}";
}

int makelist(int instr, const char* role) {
    int id = listPool.create();
    listPool.append(id, instr);
    logEvent() << "makelist(" << instr << ") = ";
    writeList(*gLog, id);
    *gLog << "   [" << role << "]\n";
    return id;
}

int mergeRaw(int a, int b) {
    int id = listPool.create();
    if (a >= 0) for (int i = 0; i < listPool.lists[a].n; i++) listPool.append(id, listPool.lists[a].data[i]);
    if (b >= 0) for (int i = 0; i < listPool.lists[b].n; i++) listPool.append(id, listPool.lists[b].data[i]);
    return id;
}

int merge2(int a, int b, const char* role) {
    int id = mergeRaw(a, b);
    logEvent() << "merge(";
    writeList(*gLog, a); *gLog << ", "; writeList(*gLog, b);
    *gLog << ") = "; writeList(*gLog, id);
    *gLog << "   [" << role << "]\n";
    return id;
}

int merge3(int a, int b, int c, const char* role) {
    int ab = mergeRaw(a, b);
    int id = mergeRaw(ab, c);
    logEvent() << "merge(";
    writeList(*gLog, a); *gLog << ", "; writeList(*gLog, b); *gLog << ", "; writeList(*gLog, c);
    *gLog << ") = "; writeList(*gLog, id);
    *gLog << "   [" << role << "]\n";
    return id;
}

void backpatch(int list, int target) {
    logEvent() << "backpatch(";
    writeList(*gLog, list);
    *gLog << ", " << target << ")";
    if (list >= 0) {
        for (int i = 0; i < listPool.lists[list].n; i++) {
            int instr = listPool.lists[list].data[i];
            quads.at(instr).target = target;
            *gLog << (i == 0 ? "   -> " : "; ");
            writeQuad(*gLog, instr);
        }
    }
    *gLog << "\n";
}

enum AttrKind { K_VAL, K_REL, K_MARK, K_LIST, K_INH, K_OP };

struct Attr {
    int kind;
    const char* place;
    int truelist;
    int falselist;
    int thenlist;
    int nextlist;
    int instr;
    bool empty;
};

Attr makeAttr(int kind) {
    Attr a;
    a.kind = kind; a.place = "";
    a.truelist = EMPTY_LIST; a.falselist = EMPTY_LIST;
    a.thenlist = EMPTY_LIST; a.nextlist = EMPTY_LIST;
    a.instr = 0; a.empty = false;
    return a;
}

Attr valAttr(const char* place) { Attr a = makeAttr(K_VAL); a.place = place; return a; }
Attr listAttr(int list) { Attr a = makeAttr(K_LIST); a.nextlist = list; return a; }

struct SemStack {
    Attr* data;
    int top;
    int cap;

    SemStack() { cap = 32; top = -1; data = new Attr[cap]; }
    ~SemStack() { delete[] data; }

    void push(const Attr& a) {
        if (top + 1 >= cap) {
            cap *= 2;
            Attr* nd = new Attr[cap];
            for (int i = 0; i <= top; i++) nd[i] = data[i];
            delete[] data;
            data = nd;
        }
        data[++top] = a;
    }

    Attr pop() {
        if (top < 0) { semFailed = true; return makeAttr(K_VAL); }
        return data[top--];
    }

    Attr& below(int depth) {
        static Attr dummy;
        if (top - depth < 0) { semFailed = true; dummy = makeAttr(K_VAL); return dummy; }
        return data[top - depth];
    }
};

SemStack sem;

const char* toValue(const Attr& e) {
    if (e.kind != K_REL) return e.place;
    const char* t = newtemp();
    backpatch(e.truelist, quads.nextinstr());
    emitQuad(Q_COPY, t, "1", "", "", -1);
    emitQuad(Q_GOTO, "", "", "", "", quads.nextinstr() + 2);
    backpatch(e.falselist, quads.nextinstr());
    emitQuad(Q_COPY, t, "0", "", "", -1);
    return t;
}

Attr toCond(const Attr& e) {
    if (e.kind == K_REL) return e;
    Attr c = makeAttr(K_REL);
    int n = quads.nextinstr();
    c.truelist = makelist(n, "C.truelist (toCond)");
    c.falselist = makelist(n + 1, "C.falselist (toCond)");
    emitQuad(Q_IF, "", e.place, "!=", "0", -1);
    emitQuad(Q_GOTO, "", "", "", "", -1);
    return c;
}

void discard(const Attr& e) {
    if (e.kind != K_REL) return;
    backpatch(e.truelist, quads.nextinstr());
    backpatch(e.falselist, quads.nextinstr());
}

void runAction(int act, ostream& trace) {
    trace << "action " << symName(act) << " { " << actInfo[act - ACT_BASE].sdt << " }";
    gTrace = &trace;

    switch (act) {
        case A_END: {
            Attr c = sem.pop();
            backpatch(c.nextlist, quads.nextinstr());
            emitQuad(Q_END, "", "", "", "", -1);
            break;
        }
        case A_STMT_EXPR: {
            discard(sem.pop());
            sem.push(listAttr(EMPTY_LIST));
            break;
        }
        case A_STMT_NULL:
        case A_COMP_INIT:
            sem.push(listAttr(EMPTY_LIST));
            break;
        case A_FOR_INIT:
            discard(sem.pop());
            break;
        case A_FOR_COND: {
            Attr o = sem.pop();
            Attr c = makeAttr(K_REL);
            if (o.empty) {
                c.truelist = makelist(quads.nextinstr(), "C.truelist (empty condition)");
                emitQuad(Q_GOTO, "", "", "", "", -1);
                c.falselist = EMPTY_LIST;
            } else {
                c = toCond(o);
            }
            sem.push(c);
            break;
        }
        case A_FOR_INCR: {
            Attr o = sem.pop();
            if (!o.empty) discard(o);
            break;
        }
        case A_FOR_BACKN: {
            Attr n = sem.pop();
            backpatch(n.nextlist, sem.below(2).instr);
            break;
        }
        case A_FOR_BODY: {
            Attr m3 = sem.pop();
            backpatch(sem.below(1).truelist, m3.instr);
            break;
        }
        case A_WHILE_BODY:
        case A_IF_THEN: {
            Attr m = sem.pop();
            backpatch(sem.below(0).truelist, m.instr);
            break;
        }
        case A_FOR_END: {
            Attr s = sem.pop();
            Attr m2 = sem.pop();
            Attr c = sem.pop();
            sem.pop();
            backpatch(s.nextlist, m2.instr);
            emitQuad(Q_GOTO, "", "", "", "", m2.instr);
            sem.push(listAttr(c.falselist));
            break;
        }
        case A_OPT_FULL:
            sem.below(0).empty = false;
            break;
        case A_OPT_EMPTY: {
            Attr o = makeAttr(K_VAL);
            o.empty = true;
            sem.push(o);
            break;
        }
        case A_WHILE_COND:
        case A_IF_COND: {
            Attr e = sem.pop();
            sem.push(toCond(e));
            break;
        }
        case A_WHILE_END: {
            Attr s = sem.pop();
            Attr c = sem.pop();
            Attr m1 = sem.pop();
            backpatch(s.nextlist, m1.instr);
            emitQuad(Q_GOTO, "", "", "", "", m1.instr);
            sem.push(listAttr(c.falselist));
            break;
        }
        case A_IF_INH: {
            Attr s1 = sem.pop();
            Attr c = sem.pop();
            Attr inh = makeAttr(K_INH);
            inh.falselist = c.falselist;
            inh.thenlist = s1.nextlist;
            sem.push(inh);
            break;
        }
        case A_ELSE_MARK: {
            Attr m2 = sem.pop();
            backpatch(sem.below(1).falselist, m2.instr);
            break;
        }
        case A_ELSE_END: {
            Attr s2 = sem.pop();
            Attr n = sem.pop();
            Attr inh = sem.pop();
            sem.push(listAttr(merge3(inh.thenlist, n.nextlist, s2.nextlist, "ElsePart.nextlist")));
            break;
        }
        case A_ELSE_EMPTY: {
            Attr inh = sem.pop();
            sem.push(listAttr(merge2(inh.thenlist, inh.falselist, "ElsePart.nextlist")));
            break;
        }
        case A_LIST_MARK: {
            Attr m = sem.pop();
            Attr prev = sem.pop();
            backpatch(prev.nextlist, m.instr);
            break;
        }
        case A_EXPR_ID:
        case A_FACTOR_ID:
        case A_NUM:
            sem.push(valAttr(strPool.add(lastLexeme)));
            break;
        case A_ASSIGN: {
            Attr e1 = sem.pop();
            Attr id = sem.pop();
            const char* v = toValue(e1);
            emitQuad(Q_COPY, id.place, v, "", "", -1);
            sem.push(valAttr(id.place));
            break;
        }
        case A_REL_LEFT: {
            Attr i = sem.pop();
            sem.push(valAttr(toValue(i)));
            break;
        }
        case A_REL_EMIT: {
            Attr mag = sem.pop();
            Attr op = sem.pop();
            Attr p = sem.pop();
            Attr r = makeAttr(K_REL);
            int n = quads.nextinstr();
            r.truelist = makelist(n, "RvalueTail.truelist");
            r.falselist = makelist(n + 1, "RvalueTail.falselist");
            emitQuad(Q_IF, "", p.place, op.place, mag.place, -1);
            emitQuad(Q_GOTO, "", "", "", "", -1);
            sem.push(r);
            break;
        }
        case A_CMP_OP: {
            Attr op = makeAttr(K_OP);
            op.place = my_strcmp(lastLexeme, "<>") ? "!=" : strPool.add(lastLexeme);
            sem.push(op);
            break;
        }
        case A_ADD:
        case A_SUB:
        case A_MUL:
        case A_DIV: {
            Attr right = sem.pop();
            Attr left = sem.pop();
            const char* oper = act == A_ADD ? "+" : act == A_SUB ? "-" : act == A_MUL ? "*" : "/";
            const char* t = newtemp();
            emitQuad(Q_BIN, t, left.place, oper, right.place, -1);
            sem.push(valAttr(t));
            break;
        }
        case A_PAREN: {
            Attr e = sem.pop();
            sem.push(valAttr(toValue(e)));
            break;
        }
        case A_M: {
            Attr m = makeAttr(K_MARK);
            m.instr = quads.nextinstr();
            logEvent() << "M.instr = " << m.instr << "\n";
            sem.push(m);
            trace << " => M.instr = " << m.instr;
            break;
        }
        case A_N: {
            int l = makelist(quads.nextinstr(), "N.nextlist");
            emitQuad(Q_GOTO, "", "", "", "", -1);
            sem.push(listAttr(l));
            break;
        }
        default:
            break;
    }
    gTrace = 0;
}

const char* tacFailReason(int lexErrors, int synErrors) {
    if (lexErrors > 0 && synErrors > 0) return "lexical and syntax errors found";
    if (lexErrors > 0) return "lexical errors found";
    if (synErrors > 0) return "syntax errors found";
    return "internal translation error";
}

void writeTacOutputs(bool accepted, int lexErrors, int synErrors) {
    bool ok = accepted && !semFailed && sem.top == -1 && quads.n > 0;
    for (int i = 0; ok && i < quads.n; i++)
        if ((quads.q[i].op == Q_IF || quads.q[i].op == Q_GOTO) && quads.q[i].target < 0) ok = false;

    ofstream tac("ThreeAddressCode.txt");
    ofstream res("TACResult.txt");
    if (ok) {
        int last = quads.nextinstr() - 1;
        for (int instr = FIRST_INSTR; instr <= last; instr++) { writeQuad(tac, instr); tac << "\n"; }
        res << "TAC GENERATED: " << quads.n << " instructions (" << FIRST_INSTR << "-" << last << ")\n";
        *gLog << "\nTAC GENERATED: " << quads.n << " instructions (" << FIRST_INSTR << "-" << last << ")\n";
        cout << "TAC GENERATED: " << quads.n << " instructions (" << FIRST_INSTR << "-" << last << ")" << endl;
    } else {
        const char* reason = tacFailReason(lexErrors, synErrors);
        res << "TAC NOT GENERATED: " << reason << "\n";
        gLog->close();
        gLog->open("BackpatchLog.txt");
        *gLog << "TAC NOT GENERATED: " << reason << "\n";
        cout << "TAC NOT GENERATED: " << reason << endl;
    }
    cout << "Check ThreeAddressCode.txt, BackpatchLog.txt and TACResult.txt" << endl;
    tac.close();
    res.close();
}

int runParser(int lexErrors) {
    if (!loadTokens("Token.txt", "TokenPos.txt")) {
        cout << "Critical Error: Could not open Token.txt" << endl;
        return 1;
    }

    ofstream trace("ParseTrace.txt");
    ofstream synFile("SyntaxErrors.txt");
    ofstream resFile("ParseResult.txt");
    ofstream logFile("BackpatchLog.txt");
    gLog = &logFile;
    logFile << "Backpatch log: every marker value, list created, merge and backpatch, in execution order\n";
    logFile << "(instruction numbering starts at " << FIRST_INSTR << "; {} is the empty list)\n\n";

    trace << "Step | Stack (top left) | Input | Production / Action | Error\n";
    trace << "-----------------------------------------------------------------------\n";

    Stack st;
    st.push(T_END);
    st.push(N_PROGRAM);

    int pos = 0, step = 0, synErrors = 0, scans = 0, pops = 0;
    bool recovering = false;
    bool semActive = (lexErrors == 0);

    while (true) {
        int X = st.peek();
        int a = toks[pos].term;
        int errPos = pos;
        int errKind = -1;
        step++;

        trace << step << " | ";
        writeStack(trace, st);
        trace << " | ";
        writeInput(trace, pos);
        trace << " | ";

        bool finished = false;

        if (isAction(X)) {
            st.pop();
            if (semActive) runAction(X, trace);
            else trace << "skip action " << symName(X) << " (no TAC after an error)";
        }
        else if (X == T_END) {
            if (a == T_END) {
                trace << "accept";
                finished = true;
            } else {
                if (!recovering) { errKind = 2; recovering = true; synErrors++; logError(synFile, synErrors, step, 2, X, pos); }
                trace << "stack is $ but input remains -> SCAN " << toks[pos].lexeme;
                synFile << "    step " << step << ": SCAN " << toks[pos].lexeme << "\n";
                scans++; pos++;
            }
        }
        else if (isTerminal(X)) {
            if (X == a) {
                trace << "match " << symName(X);
                lastLexeme = toks[pos].lexeme;
                st.pop();
                pos++;
                recovering = false;
            } else {
                if (!recovering) { errKind = 1; recovering = true; synErrors++; logError(synFile, synErrors, step, 1, X, pos); }
                if (a == T_UNKNOWN) {
                    trace << "expected " << symName(X) << ", found other -> SCAN " << toks[pos].lexeme;
                    synFile << "    step " << step << ": SCAN " << toks[pos].lexeme << "\n";
                    scans++; pos++;
                } else {
                    trace << "expected " << symName(X) << ", found " << symName(a) << " -> POP " << symName(X);
                    synFile << "    step " << step << ": POP " << symName(X) << " (treated as missing)\n";
                    pops++; st.pop();
                }
            }
        }
        else {
            int p = parseTable[X][a];
            if (p >= 0) {
                trace << "M[" << symName(X) << "," << symName(a) << "] = " << p << ": ";
                writeProd(trace, p);
                st.pop();
                for (int i = prods[p].len - 1; i >= 0; i--) st.push(prods[p].rhs[i]);
            } else {
                if (!recovering) { errKind = 0; recovering = true; synErrors++; logError(synFile, synErrors, step, 0, X, pos); }
                if (isPopBox(X, a)) {
                    trace << "M[" << symName(X) << "," << symName(a) << "] empty, ";
                    if (a == T_END) trace << "$ is the end marker";
                    else trace << symName(a) << " in FOLLOW(" << symName(X) << ")";
                    trace << " -> POP " << symName(X);
                    synFile << "    step " << step << ": POP " << symName(X) << "\n";
                    pops++; st.pop();
                } else {
                    trace << "M[" << symName(X) << "," << symName(a) << "] empty, " << symName(a)
                          << " not in FOLLOW(" << symName(X) << ") -> SCAN " << toks[pos].lexeme;
                    synFile << "    step " << step << ": SCAN " << toks[pos].lexeme << "\n";
                    scans++; pos++;
                }
            }
        }

        if (errKind >= 0) semActive = false;

        trace << " | ";
        if (errKind >= 0) writeShortError(trace, synErrors, errKind, X, errPos);
        trace << "\n";

        if (finished) break;
    }

    bool accepted = (synErrors == 0 && lexErrors == 0);

    if (synErrors == 0) synFile << "No syntax errors found.\n";

    trace << "\n";
    if (accepted) {
        trace << "Result: ACCEPT - stack and input both reduced to $ with 0 errors.\n";
        resFile << "Result: ACCEPT - stack and input both reduced to $ with 0 errors.\n";
    } else {
        trace << "Result: REJECT - " << synErrors << " syntax error(s), all recovered with panic mode ("
              << scans << " SCAN, " << pops << " POP); the input is not accepted.\n";
        resFile << "Result: REJECT - " << synErrors << " syntax error(s), all recovered with panic mode ("
                << scans << " SCAN, " << pops << " POP); the input is not accepted.\n";
    }
    resFile << "Syntax errors: " << synErrors << "\n";
    resFile << "Lexical errors: " << lexErrors << "\n";

    cout << "Parsing complete: " << (accepted ? "ACCEPTED" : "REJECTED")
         << " (" << lexErrors << " lexical error(s), " << synErrors << " syntax error(s), "
         << scans << " SCAN, " << pops << " POP)" << endl;
    cout << "Check ParseTrace.txt, SyntaxErrors.txt and ParseResult.txt" << endl;

    trace.close();
    synFile.close();
    resFile.close();

    writeTacOutputs(accepted, lexErrors, synErrors);

    logFile.close();
    gLog = 0;
    lastLexeme = "";
    freeTokens();
    quads.clear();
    listPool.clear();
    strPool.clear();
    return 0;
}

int main(int argc, char** argv) {
    const char* sourcePath = (argc > 1) ? argv[1] : "Sourcecode.txt";

    int lexErrors = 0;
    if (runLexer(sourcePath, lexErrors) != 0) return 1;

    int conflicts = buildParserTables();
    dumpTables(conflicts);
    if (conflicts != 0) {
        cout << "Warning: grammar has " << conflicts << " LL(1) table conflict(s). See ParsingTable.txt" << endl;
    }

    return runParser(lexErrors);
}
