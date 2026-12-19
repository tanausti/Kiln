int printf(const char *format, ...);
int square(int x);
int square(int y);
int printf(const char *fmt, ...);

int main(){
	for(int i = 1; i <= 5; i = i + 1){
		printf("%d squared is %d\n", i, square(i));
	}
	return 0;
}

int square(int x){
	return x * x;
}
