int zero(){
	return 0;
}

int pick(){
	int a = 0;
	int b = 0;
	int c = 5;
	if(a){
		return 1;
	}
	else if(b){
		return 2;
	}
	else if(c){
		return 3;
	}
	else{
		return 4;
	}
}

int none(){
	if(zero()){
		return 10;
	}
	else if(zero()){
		return 20;
	}
	else{
		return 30;
	}
}

int first(){
	int r = 0;
	if(1){
		r = 7;
	}
	else if(1){
		r = 8;
	}
	return r;
}

int no_final_else(){
	int r = 9;
	if(zero()){
		r = 1;
	}
	else if(zero()){
		r = 2;
	}
	return r;
}

int main(){
	return pick() + none() + first() + no_final_else();
}
