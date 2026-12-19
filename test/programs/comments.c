// Line comments and block comments are skipped by the lexer.
/* A block comment
   over several lines. */
int seven() { return 7; } // after code

int main() {
	int x = 1; /* inline */ int y = 2;
	/**/ x = x + y; /* stars ** inside */
	// return 0;
	return x + seven(); /* 10 */
}
