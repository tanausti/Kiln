// i is declared by the for and shifts to 0 after 3 iterations
int main(){
	int b = 1;
	int c = 1;
	int zero = 0;
	int n = 0;
	for(int i = 1; i; i = b){
		n = n + 7;
		b = c;
		c = zero;
	}
	return n;
}
