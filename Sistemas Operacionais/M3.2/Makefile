#compila o programa e cria o dados.txt se ele nao existir
all: main dados.txt

#compila o codigo
main: main.cpp
	g++ main.cpp -o main

#cria o arquivo com o valor inicial 100 (so roda se o arquivo nao existir)
dados.txt:
	echo 100 > dados.txt

#apaga o executavel e o arquivo de dados
clean:
	rm -f main dados.txt
