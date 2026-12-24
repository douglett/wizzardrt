#pragma once
#include "wizzardrt.hpp"

// === Validate code structure & types ===
struct Validate {
	const LOG_LEVEL loglevel = LOG_TRACE;
	const int flag_throwerror = 1;
	vector<string> classes, functions, statics, locals;
	string classname;
	int errors = 0;

	// validate everything
	int all() {
		log(LOG_INFO, "validating all");
		errors = 0;
		for (auto& cl : wizclass)
			functions = statics = {},
			vclass(cl);
		if (errors == 0)
			return log(LOG_INFO, "Successful!"), true;
		else if (flag_throwerror)
			throw runtime_error(format("[Validate] {} errors found.", errors));
		else
			return log(LOG_INFO, format("{} errors found.", errors)), false;
	}

	void vclass(WizClass& cl) {
		// duplicate name
		if (contains(classes, cl.name))
			error("vclass", "duplicate class: " + cl.name);
		classes.push_back(cl.name);
		classname = cl.name;
		log(LOG_INFO, "validating class");
		// define static members
		for (auto& dim : cl.members) {
			if (contains(statics, dim.name))
				error("vclass", "duplicate static member: " + dim.name);
			vtype(dim.type);
			statics.push_back(dim.name);
		}
		// define functions
		for (auto& func : cl.functions) {
			if (contains(functions, func.name))
				error("vclass", "duplicate function: " + func.name);
			vtype(func.type);
			functions.push_back(func.name);
			vfunction(func);
		}
		classname = "";
	}

	void vfunction(Func& func) {
		locals = {};
		for (auto& st : func.block)
			vstatement(st);
	}
	
	void vstatement(Stmt& st) {
		// Expression
		if (auto* ex = get_if<Expr>(&st))
			vexpression(*ex);
		// Print
		else if (auto* print = get_if<Print>(&st))
			for (auto& ex : print->arguments)
				vexpression(ex);
		// Dim
		else if (auto* dim = get_if<Dim>(&st))
			vtype(dim->type),
			locals.push_back(dim->name);
		// Let
		else if (auto* let = get_if<Let>(&st))
			vvariable(let->var),
			vexpression(let->expr);
		// Input
		// If
		// Return
		else if (auto* ret = get_if<Return>(&st))
			vexpression(ret->expr, "int");
	}

	void vexpression(Expr& ex, const string& type = "*") {
		// Value
		if (auto* val = get_if<Val>(&ex)) {
			string t2;
			if      (get_if<int   >(val))  t2 = "int";
			else if (get_if<double>(val))  t2 = "double";
			else if (get_if<string>(val))  t2 = "string";
			if (type != "*" && type != t2)
				error("vexpression", format("expected '{}', got '{}'", type, t2));
		}
		// Variable
		else if (auto* var = get_if<Variable>(&ex))
			vvariable(*var);
		// Operator
		else if (auto* op = get_if<Operator>(&ex)) {
			if (op->lr.size() != 2)
				return error("vexpression", format("wrong number of operator args ({})", op->lr.size())), void();
			else if (op->op == "..") {
				vexpression(op->lr.at(0), "string");
				vexpression(op->lr.at(1), "string");
				op->op += "s";
			} else {
				vexpression(op->lr.at(0), "int");
				vexpression(op->lr.at(1), "int");
				op->op += "i";
			}
		}
		// Call
		else if (auto* call = get_if<Call>(&ex)) {
			string t2 = "int";
			if (type != "*" && type != t2)
				error("vexpression", format("expected '{}', got '{}'", type, t2));
			call->classname = classname;
		}
	}

	void vvariable(Variable& var) {
		if (contains(statics, var.name) && var.classname.length())
			log(LOG_TRACE, format("found variable {}.{} (static)", var.classname, var.name)),
			var.global = true;
		else if (contains(locals, var.name))
			log(LOG_TRACE, "found variable " + var.name + " (local)"),
			var.global = false;
		else if (contains(statics, var.name))
			log(LOG_TRACE, "found variable " + var.name + " (static)"),
			var.classname = classname,
			var.global = true;
		else
			error("vvariable", "undefined variable: " + var.name);
	}

	void vtype(const string& type) {
		// basic types
		if      (type == "int") ;
		else if (type == "string") ;
		// user types
		// unknown
		else    error("vtype", "unknown type '" + type + "'");
	}

	// === Helpers ===

	int log(LOG_LEVEL level, const string& msg) {
		if (loglevel >= level)
			printf("[Validate] (%s) %s\n", classname.c_str(), msg.c_str());
		return true;
	}
	int error(const string& type, const string& msg) {
		fprintf(stderr, "[Validate] (%s) Error %s: %s\n", classname.c_str(), type.c_str(), msg.c_str());
		return errors++, false;
	}
	int contains(const vector<string>& vs, const string& str) {
		for (auto& s : vs)
			if (str == s)  return true;
		return false;
	}
};
