int printf(const char *format, ...);

// prints every comparison of a and b, so a wrong result shows which one
int compare(int a, int b){
	printf("%d < %d: %d\n", a, b, a < b);
	printf("%d <= %d: %d\n", a, b, a <= b);
	printf("%d > %d: %d\n", a, b, a > b);
	printf("%d >= %d: %d\n", a, b, a >= b);
	printf("%d == %d: %d\n", a, b, a == b);
	printf("%d != %d: %d\n", a, b, a != b);
	return 0;
}

int main(){
	compare(3, 5);
	compare(5, 3);
	compare(4, 4);
	compare(0 - 2, 1);
	compare(0 - 2, 0 - 7);
	return 0;
}
