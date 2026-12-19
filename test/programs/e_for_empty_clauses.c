// each for clause can be empty; an empty condition loops until a return
int all_empty(){
	int n = 4;
	for(;;){
		n = n + 1;
		return n;
	}
	return 99;
}

int no_init(){
	int run = 1;
	int n = 0;
	for(; run; run = 0){
		n = n + 6;
	}
	return n;
}

int no_condition(){
	int n = 0;
	for(n = 2; ; n = n + 1){
		if(n){
			return n + 20;
		}
	}
	return 99;
}

int no_increment(){
	int run = 1;
	int n = 0;
	for(int i = 3; run; ){
		n = n + i;
		run = 0;
	}
	return n;
}

int expression_init(){
	int n = 1;
	int run = 1;
	for(n = n + 8; run; run = 0){
		n = n + 1;
	}
	return n;
}

int main(){
	return all_empty() + no_init() + no_condition() + no_increment() + expression_init();
}
