int printf(const char *format, ...);

// printf returns the number of characters it wrote
int main(){
	int n = printf("12345\n");
	int m = printf("%d\n", 100);
	printf("wrote %d then %d\n", n, m);
	return n * 10 + m;
}
