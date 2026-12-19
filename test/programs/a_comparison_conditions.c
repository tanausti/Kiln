int main(){
	int a = 4;
	int b = 9;
	int result = 0;
	if(a < b){
		result = result + 1;
	}
	if(b < a){
		result = result + 100;
	}
	if(a <= 4){
		result = result + 2;
	}
	if(a > b){
		result = result + 100;
	}
	if(b >= 10){
		result = result + 100;
	}
	if(b >= 9){
		result = result + 4;
	}
	if(a == 4){
		result = result + 8;
	}
	if(a != 4){
		result = result + 100;
	}
	if(a - 4){
		result = result + 100;
	}
	if(b % 2){
		result = result + 16;
	}
	return result;
}
