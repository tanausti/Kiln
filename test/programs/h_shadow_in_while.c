// each iteration's inner variable is fresh, and the outer one keeps counting
int main(){
	int i = 0;
	int total = 0;
	while(i < 5){
		int i2 = i;
		{
			int i = i2 * 2;
			total = total + i;
		}
		i = i + 1;
	}
	return total;
}
