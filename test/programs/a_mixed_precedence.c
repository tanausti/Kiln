int main(){
	int x = 6;
	int a = x * 2 > x + 5;
	int b = 1 + 2 < 4 == 1;
	int c = 3 != 2 + 1;
	int d = x - 2 * 3 == 0;
	int e = 1 < 2 < 3;
	return a + b * 2 + c * 4 + d * 8 + e * 16;
}
