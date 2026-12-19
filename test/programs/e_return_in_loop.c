// a return inside a loop leaves the function, even from a nested loop
int find(){
	int n = 0;
	while(1){
		n = n + 1;
		for(int k = 1; k; k = 0){
			n = n + 1;
			if(n){
				return n + 40;
			}
		}
	}
	return 0;
}

int main(){
	int total = 0;
	while(1){
		total = find() + 1;
		return total;
	}
	return 1;
}
