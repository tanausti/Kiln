// two loops in one function each declare their own i
int main(){
	int total = 0;
	for(int i = 0; i < 4; i = i + 1){
		total = total + i;
	}
	for(int i = 10; i < 13; i = i + 1){
		total = total + i;
	}
	return total;
}
