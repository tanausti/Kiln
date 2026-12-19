// declarations inside a loop body get a fresh value each iteration;
// the outer loop runs 3 times and the inner loop 2 times per outer pass
int main(){
	int n = 0;
	int zero = 0;
	int o2 = 1;
	int o3 = 1;
	int outer = 1;
	while(outer){
		int i2 = 1;
		for(int inner = 1; inner; inner = i2){
			int step = 5;
			n = n + step;
			i2 = zero;
		}
		outer = o2;
		o2 = o3;
		o3 = zero;
	}
	return n;
}
