// a parameter is a local copy: assigning to it doesn't change the caller's variable
int bump(int n){
	n = n + 1;
	n = n + 1;
	return n;
}

int main(){
	int x = 40;
	int y = bump(x);
	return x + y;
}
