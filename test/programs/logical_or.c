int main(){
	int a = 0 || 7;
	int b = 0 || 0;
	int c = 3 || 0;
	int d = 0 || 0 || 9;
	int e = 0 || 0 || 0;
	return a + b + b + c + c + c + d + d + d + d + d + d + d + d + e + e;
}
