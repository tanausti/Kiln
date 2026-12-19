// an if body that is a block holding more blocks, and code after a return in a block
int main(){
	int y = 1;
	if (y) {
		{
			int z = 6;
			y = y + z;
		}
		{ y = y + 1; }
	}
	{
		return y;
		{ y = 50; }
	}
}
