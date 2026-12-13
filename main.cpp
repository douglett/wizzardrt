#include "src/wizzardrt.hpp"
using namespace std;


void parsetest() {
	try {
		Tokenizer tok;
		tok.tokenize("scripts/test2.wizz");
		tok.show();

		Parser p(tok);
		p.parse();
		// Show().all();
		
		Validate().all();
		Show().all();

		Runtime r;
		r.init();
		r.call("test", "main");
	} catch(exception& e) {
		cout << e.what() << endl;
	}
}


int main() {
	printf("hello world\n");

	parsetest();
}
