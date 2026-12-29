#pragma once
#include <iostream>
#include <format>
#include <string>
#include <vector>
#include <variant>
#include <optional>
#include <memory>
#include <map>
#include <fstream>
using namespace std;

// === Runtime structures ===
// expressions
using  Val        = variant<int, double, string>;
struct Variable;
struct Operator;
struct Call;
using  Expr       = variant<Val, Variable, Operator, Call>;
struct Variable   { string name, classname; bool global; };
struct Operator   { string op; vector<Expr> lr; };
struct Call       { string name, classname; vector<Expr> arguments; };
// statements
struct Dim;
struct Print      { vector<Expr> arguments; };
struct Let        { Variable var; Expr expr; };
struct Input      { Variable var; string prompt = "> "; };
struct IfCond;
struct If         { vector<IfCond> conditions; };
struct While;
struct Return     { Expr expr; };
using  Stmt       = variant<Expr, Print, Dim, Let, Input, If, While, Return>;
struct IfCond     { Expr expr; vector<Stmt> block; };
struct While      { Expr expr; vector<Stmt> block; };
// class members
struct  Dim       { string type, name; optional<Expr> expr; };
struct  Func      { string type, name; vector<Dim> arguments; vector<Stmt> block; };
struct  WizClass  { string name; bool isstatic; vector<Dim> members; vector<Func> functions; };
// logging
enum LOG_LEVEL { LOG_NONE, LOG_ERROR, LOG_WARNING, LOG_INFO, LOG_TRACE };
// classes list
vector<WizClass>  wizclass;

// === Other includes ===
#include "1.tokenizer.hpp"
#include "2.parser.hpp"
#include "3.show.hpp"
#include "6.libraries.hpp"
Tokenizer  tokenizer;
Parser     parser(tokenizer);
Libraries  libraries;

#include "4.validate.hpp"
#include "5.runtime.hpp"
Validate   validate;
Runtime    runtime;
