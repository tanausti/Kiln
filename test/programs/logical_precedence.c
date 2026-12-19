int zero(){
	return 0;
}

int seven(){
	return 7;
}

int main(){
	int a = 1 || 0 && 0;
	int b = 0 && 0 || 1;
	int c = 0 && 1 + 1;
	int d = 0;
	d = zero() || seven() && 2;
	int e = 0 || 2 + 3;
	int x = 0;
	int y = x = 3 && 4;
	int r = 0;
	if(seven() && zero() || a){
		r = r + 10;
	}
	if(zero() || zero() && seven()){
		r = r + 100;
	}
	if(a && b && d || zero()){
		r = r + 50;
	}
	return r + a + b + c + c + d + d + d + e + e + e + e + x + y;
}
