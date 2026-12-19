int main(){
	int x = 0;
	if(1){
		if(x){
			return 1;
		}
		x = 2;
		if(x){
			x = x + 10;
		}
	}
	return x;
}
