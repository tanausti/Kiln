int seven(){
	return 7;
}

int main(){
	int x = seven();
	int neg = 0 - 17;
	int negfive = 0 - 5;
	int q = neg / 5;
	int r = neg % 5;
	int s = 17 % negfive;
	int t = neg / negfive;
	return x / 2 * 10 + x % 4 + q + r + s + t + 30;
}
