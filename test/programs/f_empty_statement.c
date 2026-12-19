// ";" alone does nothing, as a statement and as an if body
int main(){
	int x = 3;
	;
	;;
	if (x) ;
	if (0) ; x = x + 1;
	if (x) { ; }
	return x;
}
