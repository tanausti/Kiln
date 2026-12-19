int factorial(int n){
	if(n <= 1){
		return 1;
	}
	return n * factorial(n - 1);
}

// fib(10) = 55
int fib(int n){
	if(n < 2){
		return n;
	}
	return fib(n - 1) + fib(n - 2);
}

int main(){
	// 5! = 120
	return factorial(5) + fib(10) - 100;
}
