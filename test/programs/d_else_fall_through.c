int main(){
	int total = 1;
	int flag = 0;
	if(flag){
		return 50;
	}
	else{
		total = total + 10;
	}
	if(total){
		total = total + 100;
	}
	else{
		return 60;
	}
	if(flag){
		total = 0;
	}
	else if(total){
		if(flag){
			total = 1;
		}
		else{
			total = total + 20;
		}
	}
	return total + 3;
}
