#pragma once
#include "wizzardrt.hpp"

// === External C++ code libraries ===
struct Libraries {
	struct LibraryDef { string name; vector<Func> functions; };
	vector<LibraryDef> libraries;

	Libraries() {
		make_std();
	}

	int contains(const string& classname) {
		for (const auto& lib : libraries)
			if (lib.name == classname)
				return true;
		return false;
	}

	int call(const string& classname, const string& funcname, const vector<Val>& arguments = {}) {
		// simple stdlib implementation
		if (classname == "std" && funcname == "strlen") {
			string s = get<string>(arguments.at(0));
			return (int)s.length();
		}
		throw runtime_error(format("unknown library call: {}.{}", classname, funcname));
	}

	// === Internal Libraries ===
	void make_std() {
		auto& lib = libraries.emplace_back(LibraryDef{ "std" });
		lib.functions.push_back({ "int", "strlen", { { "string", "str" } } });
	}
};
