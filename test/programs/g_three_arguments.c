int sum3(int a, int b, int c){
	return a + b + c;
}

int main(){
	int x = 4;
	return sum3(1, x, 30) + sum3(x, x, x);
}
