#include "src/wizzardrt.hpp"
using namespace std;


void parsetest() {
	try {
		tokenizer.tokenize("scripts/test2.wizz");
		parser.parse();
		tokenizer.tokenize("scripts/test3.wizz");
		parser.parse();
		Validate().all();
		Show().all();

		runtime.init();
		runtime.call("test2", "main");
	} catch(exception& e) {
		cout << e.what() << endl;
	}
}


int main() {
	printf("hello world\n");

	parsetest();
}
