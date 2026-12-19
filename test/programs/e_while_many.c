// a, b, c, d shift down one place per iteration, so the loop runs 4 times
int main(){
	int a = 1;
	int b = 1;
	int c = 1;
	int d = 1;
	int zero = 0;
	int n = 0;
	while(a){
		n = n + 10;
		a = b;
		b = c;
		c = d;
		d = zero;
	}
	return n + 2;
}
