int main(){
	int a = 3;
	int b = 5;
	int lt = a < b;
	int le = a <= a;
	int gt = a > b;
	int ge = b >= a;
	int eq = a == b;
	int ne = a != b;
	int bits = lt + le * 2 + gt * 4 + ge * 8 + eq * 16 + ne * 32;
	int f1 = b < a;
	int f2 = b <= a;
	int f3 = a > a;
	int f4 = a >= b;
	int f5 = a == a;
	int f6 = a != a;
	return bits + f1 + f2 + f3 + f4 + f5 * 64 + f6;
}
