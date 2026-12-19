int five(){
	return 5;
}

int main(){
	int zero = 0;
	int r = 0;
	if(!zero){
		r = r + 1;
	}
	if(!five()){
		r = r + 100;
	}
	// !0 is 1, !5 is 0, !!5 is 1, !-1 is 0
	return r + !zero + !five() + !!five() + !-1;
}
