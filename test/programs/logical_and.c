int main(){
	int a = 1 && 7;
	int b = 0 && 1;
	int c = 3 && 0;
	int d = 4 && 5 && 6;
	int e = 2 && 0 && 9;
	return a + b + b + c + c + c + d + d + d + d + d + d + d + d + e + e;
}
