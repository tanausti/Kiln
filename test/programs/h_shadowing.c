// an inner declaration hides the outer one only until its block ends
int main(){
	int x = 1;
	int result = 0;
	{
		int x = 20;
		x = x + 1;
		result = result + x;
		{
			int x = 300;
			result = result + x;
		}
		result = result + x;
	}
	x = x + 1;
	return (result + x) % 256;
}
