// recursion that stops on a zero argument (no comparison operators needed)
int depth(int n, int acc){
	if(n){
		return depth(0, acc + 7);
	}
	return acc + 1;
}

int main(){
	return depth(3, 20);
}
