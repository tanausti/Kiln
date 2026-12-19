int main(){
	int x = 0;
	int y = 2;
	if(x){
		return 1;
	}
	if(y){
		x = y + 5;
	}
	return x;
}
