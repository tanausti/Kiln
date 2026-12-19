// a loop variable and a nested block can shadow a parameter, each with its own slot
int f(int n){
	int count = 0;
	for(int n = 0; n < 3; n = n + 1){
		int count = 100;
		count = count + n;
	}
	{
		int n = 7;
		count = count + n;
	}
	for(int i = 0; i < 2; i = i + 1){
		int i = 5;
		count = count + i;
	}
	return count + n;
}

int main(){
	return f(40);
}
