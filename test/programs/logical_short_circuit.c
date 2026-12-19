// never() recurses until the stack overflows, so calling it crashes the
// program. Each call below must be skipped by short-circuiting.
int never(){
	return never();
}

int zero(){
	return 0;
}

int main(){
	int a = 0 && never();
	int b = 1 || never();
	int c = zero() && never() && never();
	int d = zero() || 1 || never();
	int r = 0;
	if(zero() && never()){
		r = 100;
	}
	return a + b + c + d + d + r;
}
