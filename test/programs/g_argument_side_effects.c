// each argument is evaluated once, and the callee sees the assigned value
int keep(int a, int b){
	return a + b;
}

int main(){
	int x = 1;
	int y = keep(x = 5, 2);
	return x + y;
}
