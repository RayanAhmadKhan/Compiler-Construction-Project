# Phase 3 Documentation - TAC Generation with Backpatching

This document shows how `main.cpp` implements the LL(1) SDT from
Assignment 3 (Task 2). It covers the grammar with its action symbols, how
the actions run on the parse stack, and how attributes are passed between
them.

## 1. Grammar and parsing table

The parsing table is built at run time from the 32 rules of the
Assignment 3 LL(1) grammar. One numbered production is used per
alternative. `ParsingTable.txt` lists every production next to its
Assignment 3 rule number (`[A3 n]`), followed by FIRST, FOLLOW, the table
and the line `Table conflicts: 0 (grammar is LL(1))`.

```text
Program    -> Adadi ProgTail | OType FuncTail
ProgTail   -> Marqazi ( ) CompStmt #End | FuncTail
FuncTail   -> ID ( ArgList ) CompStmt #End
Type       -> Adadi | OType
OType      -> Ashriya | Harf | Matn | Mantiqi
ArgList    -> Arg ArgTail
ArgTail    -> , Arg ArgTail | epsilon
Arg        -> Type ID
Declaration-> Type IdentList ::
IdentList  -> ID IdentTail
IdentTail  -> , IdentList | epsilon
Stmt       -> ForStmt #StmtCopy | WhileStmt #StmtCopy | Expr #StmtExpr ::
            | IfStmt #StmtCopy | CompStmt #StmtCopy | Declaration #StmtNull
            | :: #StmtNull
ForStmt    -> for ( Expr #ForInit :: M OptExpr #ForCond :: M OptExpr #ForIncr
              N #ForBackN ) M #ForBody Stmt #ForEnd
OptExpr    -> Expr #OptFull | epsilon #OptEmpty
WhileStmt  -> while M ( Expr #WhileCond ) M #WhileBody Stmt #WhileEnd
IfStmt     -> Agar ( Expr #IfCond ) M #IfThen CompStmt #IfInh ElsePart #IfCopy
ElsePart   -> Wagarna N M #ElseMark CompStmt #ElseEnd | epsilon #ElseEmpty
CompStmt   -> { #CompInit StmtList #CompCopy }
StmtList   -> M #ListMark Stmt #ListPrev StmtList #ListCopy | epsilon #ListEmpty
Expr       -> ID #ExprId ExprTail #ExprCopyT | PFactor #RvIn RvRest #ExprCopyR
ExprTail   -> := Expr #Assign | #TailRv RvRest #TailCopy
RvRest     -> #TTIn TermTail #MTIn MagTail #RTIn RvalueTail #RvRestCopy
RvalueTail -> #RelLeft Compare Mag #RelEmit RvalueTail #RelCopy | epsilon #RelEmpty
Compare    -> == #CmpOp | < #CmpOp | > #CmpOp | <= #CmpOp | >= #CmpOp
            | != #CmpOp | <> #CmpOp
Mag        -> Term #MagIn MagTail #MagCopy
MagTail    -> + Term #Add MagTail #MTCopy | - Term #Sub MagTail #MTCopy
            | epsilon #MTEmpty
Term       -> Factor #TermIn TermTail #TermCopy
TermTail   -> * Factor #Mul TermTail #TTCopy | / Factor #Div TermTail #TTCopy
            | epsilon #TTEmpty
Factor     -> ID #FactorId | PFactor #FactorP
PFactor    -> ( Expr #Paren ) | NUM #Num
M          -> epsilon #M
N          -> epsilon #N
```

Each `#Name` is an action symbol placed exactly where its action sits in
the Assignment 3 SDT. `ParsingTable.txt` prints the SDT text of every
action, for example `#ForBody { backpatch(C.truelist, M3.instr) }`.

FIRST and FOLLOW treat an action symbol as deriving epsilon. Adding the
actions therefore leaves every predict set unchanged, and the table has
the same LL(1) property as the grammar in Assignment 3.

## 2. Action symbols on the parse stack

When a nonterminal is expanded, its whole right-hand side, action symbols
included, is pushed onto the parse stack. When an action symbol reaches
the top, it is popped and its semantic routine runs. `ParseTrace.txt`
shows this as, for example:

```text
action #RelEmit { ... } => emit 103: if idx_i <= limit_n goto _ => emit 104: goto _
```

The routine uses the lexeme of the token matched most recently, which is
how `identifier.lexeme`, `number.lexeme` and `Compare.op` are read.

After the first syntax error, and from the start if the lexer reported an
error, action symbols are still popped but no longer run. Panic-mode
SCAN/POP recovery from Phase 2 is unchanged.

## 3. Attributes: the semantic stack

Attributes live on a separate semantic stack of records with these
fields: kind (VAL, REL, marker, list, inherited ElsePart record, operator),
place, truelist, falselist, thenlist, nextlist, instr and empty.

Inherited attributes in the SDT (`TermTail.in`, `MagTail.in`,
`RvalueTail.i`, `ExprTail.id`, `StmtList.prev`, `ElsePart.falselist` and
`thenlist`) are values that are already on the semantic stack when the
nonterminal that uses them is expanded. Synthesized attributes are left on
the stack when the nonterminal is finished. A copy rule such as
`Term.place = TermTail.syn` therefore leaves the stack unchanged. Its
action symbol (`#TermCopy`) is kept so that the code follows the SDT.

Semantic stack layouts at the key points:

| Construct | Stack (top on the right) | Action |
| --- | --- | --- |
| `for` after `N` | `M1 C M2 N` | `#ForBackN`: backpatch(N.nextlist, M1.instr) |
| `for` after `M3` | `M1 C M2 M3` | `#ForBody`: backpatch(C.truelist, M3.instr) |
| `for` after body | `M1 C M2 Stmt1` | `#ForEnd`: backpatch(Stmt1.nextlist, M2.instr); goto M2; push C.falselist |
| `while` after body | `M1 C Stmt1` | `#WhileEnd`: backpatch(Stmt1.nextlist, M1.instr); goto M1; push C.falselist |
| `Agar` after then-part | `C CompStmt1` | `#IfInh`: replace with {falselist, thenlist} |
| `Wagarna` after else-part | `Inh N CompStmt2` | `#ElseEnd`: push merge(thenlist, N.nextlist, CompStmt2.nextlist) |
| `StmtList` after `M` | `prev M` | `#ListMark`: backpatch(prev, M.instr) |
| comparison | `p op Mag` | `#RelEmit`: makelist x2, emit `if p op Mag goto _` and `goto _` |
| `+ - * /` | `in Term` | `#Add` and the others: t = newtemp(); emit; push t |

## 4. Helper routines

| Routine | Behaviour |
| --- | --- |
| `toValue(E)` | VAL: returns E.place. REL: t = newtemp(); backpatch(E.truelist, nextinstr); emit `t = 1`; emit `goto nextinstr+2`; backpatch(E.falselist, nextinstr); emit `t = 0`; returns t. |
| `toCond(E)` | REL: returns its lists. VAL: makelist(nextinstr) and makelist(nextinstr+1); emit `if place != 0 goto _` and `goto _`. |
| `discard(E)` | REL: backpatches both lists to nextinstr. VAL: does nothing. |
| `makelist`, `merge`, `backpatch` | Work on a self-implemented pool of integer lists. backpatch writes the target into the quadruple array. |
| `newtemp` | Returns `t1`, `t2` and so on. |

Instructions are stored in a quadruple array (`QuadArray`) of
`{op, result, arg1, oper, arg2, target}` records numbered from 100. A jump
whose target is not yet known has `target = -1`. Before writing
`ThreeAddressCode.txt`, the program checks that no `goto _` is left, that
the semantic stack is empty and that parsing finished without errors.

## 5. Verification

`tests/run_tests.sh` compares the outputs with the specification:

- **Input A:** 36 instructions (100-135), identical line for line.
- **Input B:** 15 instructions (100-114), identical line for line. This
  includes the jump chain 108 -> 105 -> 103, which is not optimised away.
- **Input C:** 1 syntax error at line 4 col 19 (`)` where `Mag` was
  expected), recovered with POP Mag. `ThreeAddressCode.txt` is empty and
  `TACResult.txt` reads `TAC NOT GENERATED: syntax errors found`.

The program from the Assignment 3 Task 3 hand trace (`p_a`, `q_b`) also
produces exactly the hand-traced TAC, instructions 100-112.

## 6. Demo outline

1. Run `build_and_run.bat`.
2. Open `outputs/InputA/ThreeAddressCode.txt` and `TACResult.txt`, and
   compare them with the specification.
3. Open `outputs/InputA/BackpatchLog.txt` to show the markers, makelists,
   merges and backpatches.
4. Show `ParseTrace.txt` with action symbols popped from the parse stack
   and emitting instructions.
5. Repeat steps 2 and 3 for Input B and point out the jump chain
   108 -> 105 -> 103.
6. Run Input C. Show the POP recovery in `SyntaxErrors.txt`, the empty
   `ThreeAddressCode.txt` and `TAC NOT GENERATED: syntax errors found`.
