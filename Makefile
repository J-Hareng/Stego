src_path = src
obj_path = obj

CC = gcc
CFLAGS = -Wall -Wextra -I .
DEPS = $(src_path)/funcs.h
OBJ = $(obj_path)/main.o $(obj_path)/helper.o $(obj_path)/info.o $(obj_path)/reveal.o $(obj_path)/resize.o $(obj_path)/reduce.o $(obj_path)/hide.o

obj/%.o: src/%.c $(DEPS)
		$(CC) -c -o $@ $< $(CFLAGS)

stego: $(OBJ)
		$(CC) -o $@ $^ $(CFLAGS)

clean:
		rm -f obj/*.o stego

dev:
	make clean && make stego
