int printf(const char *format, ...);

int factorial(int n){
	if(n <= 1){
		return 1;
	}
	return n * factorial(n - 1);
}

int fib(int n){
	if(n < 2){
		return n;
	}
	return fib(n - 1) + fib(n - 2);
}

int main(){
	// 12! is the largest factorial that fits in an int
	for(int i = 0; i <= 12; i = i + 1){
		printf("%d! = %d\n", i, factorial(i));
	}
	for(int i = 0; i <= 20; i = i + 1){
		printf("fib(%d) = %d\n", i, fib(i));
	}
	return 0;
}
