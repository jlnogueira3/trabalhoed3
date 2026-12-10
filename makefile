# Integrantes: João Lucas Almeida Nogueira (NUSP 16986970)
#             José Eduardo Constantino Nordemann (NUSP 16877738)
.PHONY: all run clean

all:
	gcc -Wall -Wextra -IHeaders -o programaTrab \
	Source/*.c

run:
	./programaTrab

clean:
	rm -f programaTrab