int printf(const char *format, ...);

// each call prints, so the output shows exactly which operands ran
int say(int value){
	printf("say(%d)\n", value);
	return value;
}

int main(){
	printf("a: %d\n", say(0) && say(1));
	printf("b: %d\n", say(1) || say(2));
	printf("c: %d\n", say(1) && say(0) && say(3));
	printf("d: %d\n", say(0) || say(0) || say(5));
	if(say(0) && say(9)){
		printf("not reached\n");
	}
	return 0;
}
