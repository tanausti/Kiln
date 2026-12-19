int printf(const char *format, ...);

int main(){
	printf("hello, world\n");
	printf("no newline, then one: ");
	printf("\n");
	printf("escapes: tab\there, quote \" backslash \\ apostrophe \'\n");
	printf("percent: 100%%\n");
	printf("ints: %d %d %d\n", 0, 0 - 1, 2147483647);
	printf("expression: %d\n", (3 + 4) * 5 - 6 / 2);
	printf("strings: [%s] [%s]\n", "one", "");
	printf("widths: [%5d] [%-5d] [%05d]\n", 42, 42, 42);
	printf("%s=%d, %s=%d\n", "x", 1, "y", 2);
	return 0;
}
