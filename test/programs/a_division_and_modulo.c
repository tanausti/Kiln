int printf(const char *format, ...);

int seven(){
	return 7;
}

// C division truncates toward zero, and the remainder takes the sign of the
// dividend, so every sign combination is printed
int show(int a, int b){
	printf("%d / %d = %d, %d %% %d = %d\n", a, b, a / b, a, b, a % b);
	return 0;
}

int main(){
	int x = seven();
	show(x, 2);
	show(x, 4);
	show(17, 5);
	show(0 - 17, 5);
	show(17, 0 - 5);
	show(0 - 17, 0 - 5);
	show(0, 3);
	show(4, 7);
	return x / 2 * 10 + x % 4;
}
