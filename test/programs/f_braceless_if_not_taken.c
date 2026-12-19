// a braceless if body that doesn't run must not swallow the rest of the function
int main(){
	int x = 0;
	if (x) return 1;
	x = 9;
	if (0) return 2;
	return x;
}
