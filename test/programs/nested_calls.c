int one(){
	return 1;
}

int two(){
	return one() + one();
}

int four(){
	int x = two();
	return x + two();
}

int main(){
	return four() + two() + one();
}
