// loop bodies without braces, an empty body, and else inside a loop
int main(){
	int n = 0;
	int i = 0;
	while(i < 5)
		i = i + 1;
	for(int j = 0; j < 4; j = j + 1)
		if(j % 2 == 0)
			n = n + 10;
		else
			n = n + 1;
	int k = 0;
	for(; k < 3; k = k + 1);
	return n + i + k;
}
