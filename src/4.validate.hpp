#pragma once
#include "wizzardrt.hpp"

// === Validate code structure & types ===
struct Validate {
	struct DimDef   { string name, type; };
	struct ClassDef { string name; vector<DimDef> statics, functions; };
	const int flag_throwerror = 1;
	LOG_LEVEL loglevel = LOG_WARNING;
	map<string, ClassDef> classes;
	vector<DimDef> locals;
	string classname;
	int errors = 0;

	// validate everything
	int all() {
		log(LOG_INFO, "validating all");
		errors = 0;
		// validate all class member definitions
		for (auto& cl : wizclass)
			vclass(cl);
		// validate all class functions
		for (auto& cl : wizclass)
			vclassfunc(cl);
		// result
		if (errors == 0)
			return log(LOG_INFO, "Successful!"), true;
		else if (flag_throwerror)
			throw runtime_error(format("[Validate] {} errors found.", errors));
		else
			return log(LOG_INFO, format("{} errors found.", errors)), false;
	}

	void vclass(WizClass& cl) {
		// duplicate name
		if (classes.count(cl.name))
			error("vclass", "duplicate class: " + cl.name);
		classname = cl.name;
		classes[classname] = { classname };
		log(LOG_INFO, "validating class");
		// define static members
		for (auto& dim : cl.members) {
			if (contains(getclass().statics, dim.name))
				error("vclass", "duplicate static member: " + dim.name);
			vtype(dim.type);
			// TODO: dim expr
			getclass().statics.push_back({ dim.name, dim.type });
		}
		// define functions
		for (auto& func : cl.functions) {
			if (contains(getclass().functions, func.name))
				error("vclass", "duplicate function: " + func.name);
			vtype(func.type);
			getclass().functions.push_back({ func.name, func.type });
		}
		classname = "";
	}

	void vclassfunc(WizClass& cl) {
		classname = cl.name;
		for (auto& func : cl.functions)
			vfunction(func);
		classname = "";
	}

	void vfunction(Func& func) {
		// TODO: remove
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
		else if (auto* dim = get_if<Dim>(&st)) {
			vtype(dim->type);
			locals.push_back({ dim->name, dim->type });
			if (dim->expr)
				vexpression(dim->expr.value(), dim->type);
		}
		// Let
		else if (auto* let = get_if<Let>(&st))
			vvariable(let->var),
			vexpression(let->expr);
		// Input
		else if (auto* input = get_if<Input>(&st))
			vvariable(input->var);
		// If
		else if (auto* ifst = get_if<If>(&st))
			for (auto& cond : ifst->conditions) {
				vexpression(cond.expr);
				for (auto& st : cond.block)
					vstatement(st);
			}
		// Return
		else if (auto* ret = get_if<Return>(&st))
			vexpression(ret->expr, "int");
		// unknown
		else
			error("vstatement", format("unknown statement {}", st.index()));
	}

	// void vexpression_(Expr& ex, const string& type = "*") {
	// 	// Value
	// 	if (auto* val = get_if<Val>(&ex)) {
	// 		string t2;
	// 		if      (get_if<int   >(val))  t2 = "int";
	// 		else if (get_if<double>(val))  t2 = "double";
	// 		else if (get_if<string>(val))  t2 = "string";
	// 		if (type != "*" && type != t2)
	// 			error("vexpression", format("expected '{}', got '{}'", type, t2));
	// 	}
	// 	// Variable
	// 	else if (auto* var = get_if<Variable>(&ex))
	// 		vvariable(*var);
	// 	// Operator
	// 	else if (auto* op = get_if<Operator>(&ex)) {
	// 		if (op->lr.size() != 2)
	// 			error("vexpression", format("wrong number of operator args ({})", op->lr.size()));
	// 		else if (op->op == "==") {
	// 			vexpression(op->lr.at(0), "int");
	// 			vexpression(op->lr.at(1), "int");
	// 			op->op += "i";
	// 		} else if (op->op == "..") {
	// 			vexpression(op->lr.at(0), "string");
	// 			vexpression(op->lr.at(1), "string");
	// 			op->op += "s";
	// 		} else if (contains({ "+" }, op->op)) {
	// 			vexpression(op->lr.at(0), "int");
	// 			vexpression(op->lr.at(1), "int");
	// 			op->op += "i";
	// 		} else
	// 			error("vexpression", format("unknown operator '{}'", op->op));
	// 	}
	// 	// Call
	// 	else if (auto* call = get_if<Call>(&ex)) {
	// 		// check if function exists
	// 		if (classes.count(call->classname) && contains(getclass(call->classname).functions, call->name))
	// 			log(LOG_INFO, format("found function {}.{}() (static)", call->classname, call->name));
	// 		else if (call->classname == "" && contains(getclass().functions, call->name))
	// 			log(LOG_INFO, format("found function {}() (static)", call->name)),
	// 			call->classname = classname;
	// 		else if (call->classname != "")
	// 			error("vexpression", format("missing function '{}.{}()'", call->classname, call->name));
	// 		else
	// 			error("vexpression", format("missing function '{}'", call->name));
	// 		// type check (always int for now)
	// 		if (type != "*" && type != "int")
	// 			error("vexpression", format("expected '{}', got '{}'", type, "int"));
	// 	}
	// 	// unknown
	// 	else
	// 		error("vexpression", format("unknown vexpression {}", ex.index()));
	// }

	string vexpression(Expr& ex, const string& typelist) {
		auto type = vexpression(ex);
		// TODO: as list
		if (type != typelist)
			error("vexpression-as", format("expected type '{}', got '{}'", typelist, type));
		return type;
	}

	string vexpression(Expr& ex) {
		// Value
		if (auto* val = get_if<Val>(&ex)) {
			if      (get_if<int   >(val))  return "int";
			else if (get_if<double>(val))  return "double";
			else if (get_if<string>(val))  return "string";
			else    throw runtime_error("[Validate] vexpression value critical error");
		}
		// Variable
		else if (auto* var = get_if<Variable>(&ex))
			return vvariable(*var);
		// Operator
		// Call
		else if (auto* call = get_if<Call>(&ex))
			return vcall(*call);
		// unknown
		else {
			error("vexpression", format("unknown vexpression {}", ex.index()));
			return "void";
		}
	}

	string vvariable(Variable& var) {
		if (auto* dim = getstatic(var.classname, var.name)) {
			log(LOG_INFO, format("found variable {}.{} (static)", var.classname, var.name));
			var.global = true;
			return dim->type;
		} else if (auto* dim = getlocal(var.name)) {
			log(LOG_INFO, format("found variable '{}' (local)", var.name));
			var.global = false;
			return dim->type;
		} else if (DimDef* dim; var.classname == "" && (dim = getstatic(classname, var.name))) {
			log(LOG_INFO, format("found variable '{}' (static)", var.name));
			var.classname = classname, var.global = true;
			return dim->type;
		} else if (var.classname != "") {
			error("vvariable", format("undefined variable '{}.{}'", var.classname, var.name));
			return "void";
		} else {
			error("vvariable", format("undefined variable '{}'", var.name));
			return "void";
		}
	}

	string vcall(Call& call) {
		string rtype = "void";
		if (auto* fn = getfunction(call.classname, call.name))
			log(LOG_INFO, format("found function {}.{}() (static)", call.classname, call.name)),
			rtype = fn->type;
		else if (DimDef* fn; call.classname == "" && (fn = getfunction(classname, call.name)))
			log(LOG_INFO, format("found function {}() (static)", call.name)),
			call.classname = classname,
			rtype = fn->type;
		else if (call.classname != "")
			error("vexpression", format("missing function '{}.{}()'", call.classname, call.name));
		else
			error("vexpression", format("missing function '{}'", call.name));
		return rtype;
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
	int contains(const vector<DimDef>& vdef, const string& str) {
		for (auto& def : vdef)
			if (def.name == str)  return true;
		return false;
	}
	ClassDef& getclass() { return getclass(classname); }
	ClassDef& getclass(const string& classname) {
		if (classes.count(classname))
			return classes.at(classname);
		throw runtime_error("[Validate] getclass error '" + classname + "'");
	}
	DimDef* getstatic(const string& classname, const string& name) {
		if (classes.count(classname))
			for (auto& dim : classes.at(classname).statics)
				if (dim.name == name)
					return &dim;
		return NULL;
	}
	DimDef* getlocal(const string& name) {
		for (auto& dim : locals)
			if (dim.name == name)
				return &dim;
		return NULL;
	}
	DimDef* getfunction(const string& classname, const string& name) {
		if (classes.count(classname))
			for (auto& fn : classes.at(classname).functions)
				if (fn.name == name)
					return &fn;
		return NULL;
	}
};
