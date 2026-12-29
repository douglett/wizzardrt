#pragma once
#include "wizzardrt.hpp"

// === Parse AST grammar from tokens ===
struct Parser {
	LOG_LEVEL loglevel = LOG_WARNING;
	Tokenizer& tok;
	vector<string> presult;
	int presultline = 0;

	Parser(Tokenizer& mtok) : tok(mtok) { }

	// === Parse ===

	int parse() {
		// parse single class
		log(LOG_INFO, "syntax parsing (" + tok.fname + ")...");
		pclass();
		log(LOG_INFO, "file parsed successfully!");
		// ok
		return true;
	}

	int pclass() {
		log(LOG_TRACE, "(trace) pclass");
		// parse header
		require("static class $identifier ;");
		// create object
		auto& mclass    = wizclass.emplace_back();
		mclass.name     = presult.at(2);
		mclass.isstatic = true;
		// class members
		while (!accept("$eof"))
			if      (pfunction(mclass.functions)) ;
			else if (pdimstatic(mclass.members)) ;
			else    break;
		// class end
		require("$eof");
		return true;
	}
	
	int pfunction(vector<Func>& functions) {
		if (!accept("int $identifier ("))
			return false;
		log(LOG_TRACE, "(trace) pfunction");
		// create object
		auto& func = functions.emplace_back();
		func.type  = presult.at(0);
		func.name  = presult.at(1);
		// arguments
		int first = true;
		while (!peek(")")) {
			log(LOG_TRACE, "(trace) pfunction argument");
			if (!first)  require(",");
			first = false;
			require("$identifier $identifier");
			func.arguments.push_back({ presult.at(0), presult.at(1) });
		}
		require(")");
		// function body
		pblock(func.block);
		return true;
	}

	int pdimstatic(vector<Dim>& members) {
		if (Dim d; pdim(d)) {
			log(LOG_TRACE, "(trace) pdimstatic");
			members.push_back(d);
			return true;
		}
		return false;
	}
	int pdimlocal(vector<Stmt>& block) {
		if (Dim d; pdim(d)) {
			log(LOG_TRACE, "(trace) pdimlocal");
			block.push_back(d);
			return true;
		}
		return false;
	}
	
	int pdim(Dim& dim) {
		if (!accept("$identifier $identifier"))
			return false;
		log(LOG_TRACE, "(trace) pdim");
		// create object
		dim.type  = presult.at(0);
		dim.name  = presult.at(1);
		// assignment
		if (accept("=")) {
			dim.expr = Expr{};
			pexpression(dim.expr.value(), true);
		}
		require(";");
		return true;
	}

	int pblock(vector<Stmt>& block) {
		log(LOG_TRACE, "(trace) pblock");
		require("{");
		while (!tok.eof())
			if      (peek("}"))  break;
			else if (plet(block)) ;
			else if (pprint(block)) ;
			else if (pinput(block)) ;
			else if (pif(block)) ;
			else if (pwhile(block)) ;
			// else if (pbreak(block)) ;
			else if (preturn(block)) ;
			else if (pdimlocal(block)) ;
			else if (pexpressionline(block)) ;
			else    { error("pblock", "unknown statement");  break; }
		require("}");
		return true;
	}

	// === Statements ===

	int plet(vector<Stmt>& block) {
		if (!accept("$identifier ="))
			return false;
		log(LOG_TRACE, "(trace) passign");
		// create object
		auto& p   = block.emplace_back(Let{});
		auto& let = get<Let>(p);
		let.var   = { presult.at(0) };
		// parse expression
		pexpression(let.expr);
		require(";");
		return true;
	}

	int pprint(vector<Stmt>& block) {
		if (!accept("print"))
			return false;
		log(LOG_TRACE, "(trace) pprint");
		// create object
		auto& print = get<Print>( block.emplace_back(Print{}) );
		// parse expressions
		Expr expr;
		if (pexpression(expr)) {
			print.arguments.push_back(expr);
			while (accept(",")) {
				pexpression(expr, true);
				print.arguments.push_back(expr);
			}
		}
		// eol
		require(";");
		return true;
	}

	int pinput(vector<Stmt>& block) {
		if (!accept("input"))
			return false;
		log(LOG_TRACE, "(trace) pinput");
		// create object
		auto& input = get<Input>( block.emplace_back(Input{}) );
		// parse variable
		Expr ex;
		Variable* var = NULL;
		if (patom(ex) && (var = get_if<Variable>(&ex)))
			input.var = *var;
		else
			error("pinput", "expected variable");
		// eol
		require(";");
		return true;
	}

	int pif(vector<Stmt>& block) {
		if (!accept("if"))
			return false;
		log(LOG_TRACE, "(trace) pif");
		// create object
		auto& ifst = get<If>( block.emplace_back(If{}) );
		// get if-conditions in order
		int if_start = true;
		while (true) {
			if (if_start || accept("else if")) {
				if_start = false;
				// parse conditions
				auto& cond = ifst.conditions.emplace_back(IfCond{});
				require("(");
				pexpression(cond.expr);
				require(")");
				// parse block
				pblock(cond.block);
				continue;
			} else if (accept("else")) {
				// parse conditions (else cond is always true)
				auto& cond = ifst.conditions.emplace_back(IfCond{});
				cond.expr = Val{1};
				// parse block
				pblock(cond.block);
			}
			break;
		}
		// end-of-ctrl
		return true;
	}

	int pwhile(vector<Stmt>& block) {
		if (!accept("while"))
			return false;
		log(LOG_TRACE, "(trace) pwhile");
		// create object
		auto& whl = get<While>( block.emplace_back(While{}) );
		// parse expression
		require("(");
		pexpression(whl.expr, true);
		require(")");
		// parse block
		pblock(whl.block);
		return true;
	}

	int preturn(vector<Stmt>& block) {
		if (!accept("return"))
			return false;
		log(LOG_TRACE, "(trace) preturn");
		// create object
		auto& ret = get<Return>( block.emplace_back(Return{}) );
		// parse expression
		if (!pexpression(ret.expr))
			ret.expr = Val(0);
		// eol
		require(";");
		return true;
	}

	int pexpressionline(vector<Stmt>& block) {
		log(LOG_TRACE, "(trace) pexpressionline");
		// parse expression
		Expr ex;
		if (!pexpression(ex))
			return false;
		// add to block
		block.push_back(ex);
		require(";");
		return true;
	}

	// === Expressions ===

	int pexpression(Expr& expr, bool require=false) {
		log(LOG_TRACE, "(trace) prexpression");
		if      (por(expr))  return true;
		else if (require)    return error("syntax-error", "expected expression");
		else                 return false;
	}

	int por(Expr& expr) {
		log(LOG_TRACE, "(trace) por");
		if (!pcomparison(expr))  return false;
		if (accept("| |")) {
			auto tmp = expr;
			expr = Operator{ "||", { tmp, Expr() } };
			auto* op = get_if<Operator>(&expr);
			por(op->lr.at(1)) || error("por", "error in expression");
		}
		return true;
	}

	int pcomparison(Expr& expr) {
		log(LOG_TRACE, "(trace) pcomparison");
		if (!pconcat(expr))  return false;
		if (accept("= =")) {
			auto tmp = expr;
			expr = Operator{ tok.joinstr(presult, ""), { tmp, Expr() } };
			auto* op = get_if<Operator>(&expr);
			pcomparison(op->lr.at(1)) || error("pcomparison", "error in expression");
		}
		return true;
	}

	int pconcat(Expr& expr) {
		log(LOG_TRACE, "(trace) pconcat");
		if (!padd(expr))  return false;
		if (accept(". .")) {
			auto tmp = expr;
			expr = Operator{ "..", { tmp, Expr() } };
			auto* op = get_if<Operator>(&expr);
			pconcat(op->lr.at(1)) || error("pconcat", "error in expression");
		}
		return true;
	}

	int padd(Expr& expr) {
		log(LOG_TRACE, "(trace) padd");
		if (!pmul(expr))  return false;
		if (accept("+") || accept("-")) {
			auto tmp = expr;
			expr = Operator{ tok.presult.at(0), { tmp, Expr() } };
			auto* op = get_if<Operator>(&expr);
			padd(op->lr.at(1)) || error("padd", "error in expression");
		}
		return true;
	}

	int pmul(Expr& expr) {
		log(LOG_TRACE, "(trace) pmul");
		if (!patom(expr))  return false;
		if (accept("*") || accept("/")) {
			auto tmp = expr;
			expr = Operator{ tok.presult.at(0), { tmp, Expr() } };
			auto& op = get<Operator>(expr);
			// auto& op = get<Operator>(expr) = Operator{ tok.presult.at(0), { tmp, Expr() } };
			pmul(op.lr.at(1)) || error("padd", "error in expression");
		}
		return true;
	}

	int patom(Expr& expr) {
		log(LOG_TRACE, "(trace) patom");
		if (accept("true"))
			return expr = Val{ 1 }, true;
		else if (accept("false"))
			return expr = Val{ 0 }, true;
		else if (accept("$number"))
			return expr = Val{ stoi(presult.at(0)) }, true;
		else if (pcall(expr))
			return true;
		else if (accept("$identifier . $identifier"))
			return expr = Variable{ presult.at(2), presult.at(0) }, true;
		else if (accept("$identifier"))
			return expr = Variable{ presult.at(0) }, true;
		else if (accept("$strlit"))
			return expr = Val{ Tokenizer::stripliteral(presult.at(0)) }, true;
		return false;
	}

	int pcall(Expr& expr) {
		if (accept("$identifier . $identifier ("))
			expr = Call{ presult.at(2), presult.at(0) };
		else if (accept("$identifier ("))
			expr = Call{ presult.at(0) };
		else
			return false;
		log(LOG_TRACE, "(trace) pcall");
		// call arguments
		auto& call = get<Call>(expr);
		int first = true;
		while (!peek(")")) {
			log(LOG_TRACE, "(trace) pcall argument");
			if (!first)  require(",");
			first = false;
			auto& arg = call.arguments.emplace_back(Expr{});
			pexpression(arg);
		}
		require(")");
		return true;
	}

	// === Helpers ===

	int log(LOG_LEVEL level, const string& msg) {
		if (loglevel >= level)
			printf("[Parser] %s\n", msg.c_str());
		return true;
	}
	int error(const string& type, const string& msg) {
		throw runtime_error("[Parser] Error " + type + ": " + msg 
			+ "\n\t\tline-" + to_string(tok.linepos()) 
			+ " @ '" + tok.peek() + "'" );
		return false;
	}
	int accept(const string& rulestr) {
		int ok = tok.accept(rulestr);
		return presult = tok.presult, ok;
	}
	int require(const string& rule) {
		if (accept(rule))
			return true;
		return error("syntax-error", "expected '" + rule + "'");
	}
	int peek(const string& rule) {
		int mpos = tok.pos;
		int ok = accept(rule);
		return tok.pos = mpos, ok;
	}
};
