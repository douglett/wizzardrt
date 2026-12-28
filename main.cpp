#include "src/wizzardrt.hpp"
using namespace std;


void loglevel(LOG_LEVEL loglevel) {
	tokenizer.loglevel
		= parser.loglevel
		= validate.loglevel
		= runtime.loglevel
		= loglevel;
}

void parsetest() {
	try {
		loglevel(LOG_INFO);
		printf("Compiling...\n");
		tokenizer.tokenize("scripts/test2.wizz");
		parser.parse();
		tokenizer.tokenize("scripts/test3.wizz");
		parser.parse();
		validate.all();
		// Show().all();

		printf("Compile OK. Running...\n");
		runtime.init();
		runtime.call("test2", "main");
	} catch(exception& e) {
		cout << e.what() << endl;
	}
}


void doug1() {
	try {
		// loglevel(LOG_INFO);
		printf("Compiling...\n");
		tokenizer.tokenize("scripts/doug1.wizz");
		parser.parse();
		validate.all();
		// Show().all();

		printf("Compile OK. Running...\n");
		runtime.init();
		runtime.call("doug1", "main");
	} catch(exception& e) {
		cout << e.what() << endl;
	}
}

void doug2() {
	try {
		loglevel(LOG_TRACE);
		printf("Compiling...\n");
		tokenizer.tokenize("scripts/doug2.wizz");
		parser.parse();
		validate.all();
		// Show().all();

		printf("Compile OK. Running...\n");
		runtime.init();
		runtime.call("doug2", "main");
	} catch(exception& e) {
		cout << e.what() << endl;
	}
}


int main() {
	printf("[Program Start]\n");

	// parsetest();
	// doug1();
	doug2();
}
