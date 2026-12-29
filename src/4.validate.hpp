#pragma once
#include "wizzardrt.hpp"

// === Validate code structure & types ===
struct Validate {
	struct DimDef   { string name, type; };
	struct FuncDef  { string name, type; vector<DimDef> arguments; };
	struct ClassDef { string name; vector<DimDef> statics; vector<FuncDef> functions; };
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
		// validate all libraries
		for (auto& lib : libraries.libraries)
			vlibrary(lib);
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

	void vlibrary(Libraries::LibraryDef& lib) {
		// duplicate name
		if (classes.count(lib.name))
			error("vlibrary", "duplicate library: " + lib.name);
		classname = lib.name;
		classes[classname] = { classname };
		log(LOG_INFO, "validating library");
		// define functions
		for (auto& func : lib.functions) {
			if (getfunction(classname, func.name))
				error("vlibrary", "duplicate function: " + func.name);
			vtype(func.type);
			auto& funcdef = getclass(classname).functions.emplace_back(FuncDef{ func.name, func.type });
			// function arguments
			for (auto& dim : func.arguments) {
				for (auto& arg : funcdef.arguments)
					if (arg.name == dim.name)
						error("vlibrary", format("duplicate argument '{}'", dim.name));
				vtype(dim.type);
				funcdef.arguments.push_back({ dim.name, dim.type });
			}
		}
		classname = "";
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
			if (getstatic(classname, dim.name))
				error("vclass", "duplicate static member: " + dim.name);
			vtype(dim.type);
			if (dim.expr)
				vexpression(dim.expr.value(), dim.type);
			getclass().statics.push_back({ dim.name, dim.type });
		}
		// define functions
		for (auto& func : cl.functions) {
			if (getfunction(classname, func.name))
				error("vclass", "duplicate function: " + func.name);
			vtype(func.type);
			auto& funcdef = getclass().functions.emplace_back(FuncDef{ func.name, func.type });
			// function arguments
			for (auto& dim : func.arguments) {
				for (auto& arg : funcdef.arguments)
					if (arg.name == dim.name)
						error("vclass", format("duplicate argument '{}'", dim.name));
				vtype(dim.type);
				funcdef.arguments.push_back({ dim.name, dim.type });
			}
		}
		classname = "";
	}

	void vclassfunc(WizClass& cl) {
		classname = cl.name;
		for (auto& func : cl.functions) {
			locals = {};
			for (auto& dim : func.arguments)
				locals.push_back({ dim.name, dim.type });
			for (auto& st : func.block)
				vstatement(st);
		}
		locals = {}, classname = "";
	}
	
	void vstatement(Stmt& st) {
		// Expression
		if (auto* ex = get_if<Expr>(&st))
			vexpression(*ex);
		// Print
		else if (auto* print = get_if<Print>(&st))
			for (auto& ex : print->arguments)
				vexpression(ex, "int string");
		// Dim
		else if (auto* dim = get_if<Dim>(&st)) {
			vtype(dim->type);
			locals.push_back({ dim->name, dim->type });
			if (dim->expr)
				vexpression(dim->expr.value(), dim->type);
		}
		// Let
		else if (auto* let = get_if<Let>(&st)) {
			auto type = vvariable(let->var);
			vexpression(let->expr, type);
		}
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
		// While
		else if (auto* whl = get_if<While>(&st)) {
			vexpression(whl->expr, "int");
			for (auto& st : whl->block)
				vstatement(st);
		}
		// Return
		else if (auto* ret = get_if<Return>(&st))
			vexpression(ret->expr, "int");
		// unknown
		else
			error("vstatement", format("unknown statement {}", st.index()));
	}

	string vexpression(Expr& ex, const string& typelist) {
		auto type = vexpression(ex);
		if (!Tokenizer::vscontains(Tokenizer::splitstr(typelist), type))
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
		else if (auto* op = get_if<Operator>(&ex))
			return voperator(*op);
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

	string voperator(Operator& op) {
		if (op.lr.size() != 2) {
			error("vexpression", format("wrong number of operator args ({})", op.lr.size()));
			return "void";
		} else if (op.op == "||") {
			vexpression(op.lr.at(0), "int");
			vexpression(op.lr.at(1), "int");
			op.op = "or";
			return "int";
		} else if (op.op == "==") {
			auto type = vexpression(op.lr.at(0), "int string");
			vexpression(op.lr.at(1), type);
			if      (type == "int"   )  op.op += "i";
			else if (type == "string")  op.op += "s";
			return "int";
		} else if (op.op == "..") {
			vexpression(op.lr.at(0), "string");
			vexpression(op.lr.at(1), "string");
			op.op += "s";
			return "string";
		} else if (Tokenizer::vscontains({ "+", "-", "*", "/" }, op.op)) {
			vexpression(op.lr.at(0), "int");
			vexpression(op.lr.at(1), "int");
			op.op += "i";
			return "int";
		} else {
			error("vexpression", format("unknown operator '{}'", op.op));
			return "void";
		}
	}

	string vcall(Call& call) {
		if (call.classname == "")
			call.classname = classname;
		if (!getfunction(call.classname, call.name))
			return error("vcall", format("missing function '{}.{}()'", call.classname, call.name)), "void";
		auto& funcdef = *getfunction(call.classname, call.name);
		// argument count
		if (call.arguments.size() != funcdef.arguments.size())
			return error("vcall", format("incorrect arguments count. expected {}, got {}", funcdef.arguments.size(), call.arguments.size())), "void";
		// argument validate && type check
		for (size_t i = 0; i < call.arguments.size(); i++) {
			auto type = vexpression(call.arguments.at(i));
			auto argtype = funcdef.arguments.at(i).type;
			if (argtype != type)
				error("vcall", format("incorrect type for argument {}: expected {}, got {}", i, argtype, type));
		}
		return funcdef.type;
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
	FuncDef* getfunction(const string& classname, const string& name) {
		if (classes.count(classname))
			for (auto& fn : classes.at(classname).functions)
				if (fn.name == name)
					return &fn;
		return NULL;
	}
};
