// the condition is false at the start, so the body never runs
int main(){
	int x = 0;
	int n = 5;
	while(x){
		n = n + 100;
		return 1;
	}
	return n;
}
