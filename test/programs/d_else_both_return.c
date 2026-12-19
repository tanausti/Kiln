int choose(){
	int x = 0;
	if(x){
		return 11;
	}
	else{
		return 22;
	}
}

int main(){
	if(choose()){
		return choose() + 1;
	}
	else{
		return 1;
	}
}
