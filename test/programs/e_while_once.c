// the body clears the flag, so it runs exactly once
int main(){
	int flag = 1;
	int n = 0;
	while(flag){
		n = n + 3;
		flag = 0;
	}
	return n + 1;
}
