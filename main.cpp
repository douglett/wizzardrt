#include "src/wizzardrt.hpp"
using namespace std;


void parsetest() {
	int ok = 0;
	Tokenizer tok;
	ok = tok.tokenize("scripts/test2.wizz");
	tok.show();
	if (!ok) return;

	Parser p(tok);
	ok = p.parse();
	Show().all();
	if (!ok) return;

	ok = Validate().all();
	if (!ok) return;

	Runtime r;
	ok = r.init();
	if (!ok) return;
	ok = r.call("test", "main");
}


int main() {
	printf("hello world\n");
	try {
		parsetest();
	} catch(exception& e) {
		cout << e.what() << endl;
	}
}
