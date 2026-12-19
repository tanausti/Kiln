// sibling blocks and if/else branches can reuse a name
int pick(int n){
	if(n > 0){
		int r = n * 2;
		return r;
	}
	else{
		int r = 0 - n;
		return r + 1;
	}
}

int main(){
	int sum = 0;
	{
		int x = 3;
		sum = sum + x;
	}
	{
		int x = 4;
		sum = sum + x * 10;
	}
	return sum + pick(5) + pick(-2);
}
