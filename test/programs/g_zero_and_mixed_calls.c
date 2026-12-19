// a call with no arguments next to calls with arguments, and calls as arguments
int five(){
	return 5;
}

int twice(int n){
	return n + n;
}

int pair(int a, int b){
	return a + twice(b);
}

int main(){
	return pair(five(), twice(five())) + twice(pair(1, 2));
}
