// if bodies without braces, including nested ones
int five(){
	return 5;
}

int main(){
	int x = 0;
	if (1) x = x + 4;
	if (0) x = x + 100;
	if (five()) if (x) x = x + 1;
	if (x) return x + 20;
	return 1;
}
