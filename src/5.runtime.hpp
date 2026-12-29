#pragma once
#include "wizzardrt.hpp"

// === Run from AST ===
struct Runtime {
	struct CtrlReturn : runtime_error { CtrlReturn(const string& msg, const Val& v) : runtime_error(msg), val(v) {}; const Val val; };
	struct Instance  { string name; map<string, Val> statics; };
	struct Frame     { map<string, Val> dims; };
	LOG_LEVEL loglevel = LOG_WARNING;
	vector<Instance> staticinstance;
	vector<Frame> stackframe;

	int init() {
		int errors = 0;
		for (const auto& cl : wizclass) {
			// create static instance
			auto& self = staticinstance.emplace_back();
			self.name  = cl.name;
			// init members
			for (const auto& dim : cl.members) {
				auto& global = self.statics[dim.name];
				if      (dim.type == "int"   )  global =  0;
				else if (dim.type == "string")  global = "";
				else    log(LOG_ERROR, format("init error in '{}': unknown type '{}'", self.name, dim.type)), errors++;
				if (dim.expr) {
					auto val = rexpr(dim.expr.value());
					setglobal(dim.name, self.name, val);
				}
			}
		}
		if (errors)
			throw error("init", format("{} errors found", errors));
		return log(LOG_INFO, "init OK!"), true;
	}

	// === Memory ===

	Frame& frametop() {
		if (stackframe.size())
			return stackframe.back();
		throw error("frametop", "stackframe empty");
	}
	Instance& getclass(const string& classname) {
		for (auto& inst : staticinstance)
			if (inst.name == classname)
				return inst;
		throw error("getclass", format("missing class '{}'", classname));
	}
	Val& setlocal (const string& name, const Val& val) {
		auto& dim = frametop().dims[name];
		if (dim.index() != val.index())
			throw error("setlocal", "type mismatch");
		dim = val;
		return dim;
	}
	Val& getlocal (const string& name) {
		if (frametop().dims.count(name))
			return frametop().dims.at(name);
		throw error("getlocal", "missing local '" + name + "'");
	}
	Val& setglobal(const string& name, const string& classname, Val& val) {
		auto& dim = getclass(classname).statics[name];
		if (dim.index() != val.index())
			throw error("setglobal", "type mismatch");
		dim = val;
		return dim;
	}
	Val& getglobal(const string& name, const string& classname) {
		auto& cl = getclass(classname);
		if (cl.statics.count(name))
			return cl.statics.at(name);
		throw error("getglobal", format("missing global '{}' in class '{}'", name, classname));
	}
	Val& getvar   (const Variable& var) {
		return var.global ? getglobal(var.name, var.classname) : getlocal(var.name);
	}
	Val& setvar   (const Variable& var, Val& val) {
		return var.global ? setglobal(var.name, var.classname, val) : setlocal(var.name, val);
	}

	// === Run AST ===

	const WizClass& findclass(const string& name) const {
		for (const auto& cl : wizclass)
			if (cl.name == name)
				return cl;
		throw error("findclass", format("missing class AST '{}'", name));
	}
	const Func& findfunc(const string& classname, const string& funcname) const {
		auto& cl = findclass(classname);
		for (auto& fn : cl.functions)
			if (fn.name == funcname)
				return fn;
		throw error("findfunc", format("missing function AST '{}' :: '{}'", classname, funcname));
	}

	int call(const string& classname, const string& funcname, const vector<Val>& arguments = {}) {
		// log(LOG_INFO, format("::Call: {}::{}", classname, funcname));
		// check for external library call
		if (libraries.contains(classname))
			return libraries.call(classname, funcname, arguments);
		// call internal function
		auto& func = findfunc(classname, funcname);
		stackframe.push_back({});
		int rval = 0;
		// set arguments as local variables
		size_t argcount = 0;
		for (auto& dim : func.arguments) {
			rdimlocal(dim);
			if (argcount < arguments.size())
				setlocal(dim.name, arguments.at(argcount));
			argcount++;
		}
		// argument count check
		if (argcount != arguments.size())
			throw error("call", format("incorrect argument count: expected {}, got {}", argcount, arguments.size()));
		// run function body
		try {
			for (auto& stmt : func.block)
				rstmt(stmt);
		} catch (CtrlReturn& ret) {
			rval = get<int>(ret.val);
		}
		stackframe.pop_back();
		return rval;
	}

	void rdimlocal(const Dim& dim) {
		auto& local = frametop().dims[dim.name];
		if      (dim.type == "int"   )  local =  0;
		else if (dim.type == "string")  local = "";
		if (dim.expr) {
			auto val = rexpr(dim.expr.value());
			setlocal(dim.name, val);
		}
	}

	void rstmt(const Stmt& st) {
		auto* ex   = get_if<Expr  >(&st);
		auto* pr   = get_if<Print >(&st);
		auto* dim  = get_if<Dim   >(&st);
		auto* let  = get_if<Let   >(&st);
		auto* inp  = get_if<Input >(&st);
		auto* ifst = get_if<If    >(&st);
		auto* whl  = get_if<While >(&st);
		auto* ret  = get_if<Return>(&st);
		// Expression
		if (ex) {
			return rexpr(*ex), void();
		}
		// Print
		else if (pr) {
			for (auto& ex : pr->arguments) {
				auto val = rexpr(ex);
				printf("%s ", tostring(val).c_str());
			}
			return printf("\n"), void();
		}
		// Dim
		else if (dim) {
			rdimlocal(*dim);
			return;
		}
		// Let
		else if (let) {
			auto val = rexpr(let->expr);
			return setvar(let->var, val), void();
		}
		// Input
		else if (inp) {
			printf("%s", inp->prompt.c_str());
			string line;
			getline(cin, line);
			auto& var = getvar(inp->var);
			if      (get_if<int   >(&var))  return var = atoi(line.c_str()), void();
			else if (get_if<double>(&var))  return var = atof(line.c_str()), void();
			else if (get_if<string>(&var))  return var = line, void();
		}
		// If block
		else if (ifst) {
			for (auto& cond : ifst->conditions)
				if (truthy(rexpr(cond.expr))) {
					for (auto& st2 : cond.block)
						rstmt(st2);
					break;
				}
			return;
		}
		// If block
		else if (whl) {
			while (truthy(rexpr(whl->expr)))
				for (auto& st : whl->block)
					rstmt(st);
			return;
		}
		// Return
		else if (ret) {
			auto val = rexpr(ret->expr);
			throw CtrlReturn("return", val);
		}
		throw error("rstmt", "unknown statement " + to_string(st.index()));
	}

	// --- run expressions ---
	Val rexpr(const Expr& ex) {
		// Value
		if (auto* val = get_if<Val>(&ex))
			return *val;
		// Variable (get)
		else if (auto* var = get_if<Variable>(&ex))
			return getvar(*var);
		// Operator (a + b)
		else if (auto* op = get_if<Operator>(&ex)) {
			// calculate LHS & short circuit
			auto l = rexpr(op->lr.at(0));
			if      (op->op ==  "or" &&  truthy(l))  return true;
			else if (op->op == "and" && !truthy(l))  return false;
			// RHS
			auto r = rexpr(op->lr.at(1));
			// integers
			if      (op->op ==  "or")  return truthy(r);
			else if (op->op == "and")  return truthy(r);
			else if (op->op == "==i")  return get<int>(l) == get<int>(r);
			else if (op->op ==  "+i")  return get<int>(l)  + get<int>(r);
			else if (op->op ==  "-i")  return get<int>(l)  - get<int>(r);
			else if (op->op ==  "*i")  return get<int>(l)  * get<int>(r);
			else if (op->op ==  "/i")  return get<int>(l)  / get<int>(r);
			// strings
			else if (op->op == "..s")  return get<string>(l)  + get<string>(r);
			else if (op->op == "==s")  return get<string>(l) == get<string>(r);
			else    throw error("rexpr", format("unknown operator: '{}'", op->op));
		}
		// Call
		else if (auto* fncall = get_if<Call>(&ex)) {
			vector<Val> arguments;
			for (auto& arg : fncall->arguments)
				arguments.push_back( rexpr(arg) );
			return call(fncall->classname, fncall->name, arguments);
		}
		throw error("rexpr", "error in type " + to_string(ex.index()));
	}

	string tostring(const Val& val) {
		if      (auto* i = get_if<int   >(&val))  return to_string(*i);
		else if (auto* d = get_if<double>(&val))  return to_string(*d);
		else if (auto* s = get_if<string>(&val))  return *s;
		throw error("tostring", "unknown type");
	}

	bool truthy(const Val& val) {
		if      (auto* i = get_if<int   >(&val))  return *i;
		else if (auto* d = get_if<double>(&val))  return *d;
		throw error("truthy", "unknown conversion");
	}

	// === Helpers ===

	int log(LOG_LEVEL level, const string& msg) {
		if (loglevel >= level)
			printf("[Runtime] %s\n", msg.c_str());
		return true;
	}
	runtime_error error(const string& type, const string& msg) const {
		return runtime_error("[Runtime] Error " + type + ": " + msg);
	}
};
