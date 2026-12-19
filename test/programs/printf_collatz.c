int printf(const char *format, ...);

// prints the Collatz sequence from n down to 1 and returns its step count
int collatz(int n){
	int steps = 0;
	printf("%d", n);
	while(n != 1){
		if(n % 2 == 0){
			n = n / 2;
		}
		else{
			n = 3 * n + 1;
		}
		printf(" %d", n);
		steps = steps + 1;
	}
	printf("\n");
	return steps;
}

int main(){
	int total = 0;
	for(int n = 1; n <= 10; n = n + 1){
		total = total + collatz(n);
	}
	collatz(27);
	printf("total steps for 1 to 10: %d\n", total);
	return 0;
}
