// blocks as statements, nested, with names scoped to their block
int main(){
	int total = 1;
	{
		int a = 2;
		total = total + a;
		{
			int b = 3;
			total = total + a + b;
		}
	}
	{
		int c = 10;
		total = total + c;
	}
	{}
	return total;
}
