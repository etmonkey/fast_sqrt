example :
	g++ example.cpp -o example.out `pkg-config opencv4 --libs=opencv`
	./example.out

search_const_thread_fast:
	gcc search_const_thread_fast.c -o search_const_thread_fast.out -O3 -march=native -pthread -ffloat-store -lm

float_rep_as_int:
	gcc float_rep_as_int.c -o float_rep_as_int.out

int_rep_as_float:
	gcc int_rep_as_float.c -o int_rep_as_float.out

verify_const:
	gcc verify_const.c -o verify_const.out -lm
#	./verify_const.out

search_const_thread:
	gcc search_const_thread.c -o search_const_thread.out -lm
#	./search_const_thread.out

verify_const_thread:
	gcc -g verify_const_thread.c -o verify_const_thread.out -lm
#	./verify_const_thread.out

test_speed:
	gcc test_speed.c -o test_speed.out -lm
#	./test_speed.out

test_accuracy:
	gcc test_accuracy.c -o test_accuracy.out -lm
#	./test_accuracy.out

test:
	gcc test.c -o test.out -lm
#	./test.out

clean :
	rm *.out
