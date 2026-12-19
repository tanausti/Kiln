// counting loops with comparisons and subtraction
int sum_to_ten(){
	int sum = 0;
	for(int i = 1; i <= 10; i = i + 1){
		sum = sum + i;
	}
	return sum;
}

int count_down(){
	int n = 7;
	int steps = 0;
	while(n > 0){
		n = n - 1;
		steps = steps + 1;
	}
	return steps;
}

int never_runs(){
	int hits = 0;
	for(int j = 5; j < 5; j = j + 1){
		hits = hits + 1;
	}
	return hits;
}

int many_iterations(){
	// a declaration in the body runs 100000 times without growing the stack
	int total = 0;
	int i = 0;
	while(i < 100000){
		int odd = i % 2;
		total = (total + odd) % 199;
		i = i + 1;
	}
	return total;
}

int main(){
	return sum_to_ten() + count_down() + never_runs() + many_iterations() + 1;
}
