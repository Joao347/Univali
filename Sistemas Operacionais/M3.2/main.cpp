#include <iostream>
#include <fstream>
#include <string>

using namespace std;

//nome do arquivo compartilhado pelos dois processos
const string NOME_ARQUIVO = "dados.txt";

//etapas que cada processo executa, uma por vez
enum Etapa { LEITURA, ATUALIZACAO, ESCRITA, FINALIZACAO, TERMINADO };

//representação simplificada de um processo
struct Processo {
    string nome;      //nome do processo (proc1 ou proc2)
    int pid;          //identificador do processo
    int fd;           //descritor de arquivo (-1 = arquivo fechado)
    int incremento;   //valor que o processo vai somar
    int valor_local;  //valor lido do arquivo guardado no processo
    Etapa etapa;      //etapa atual (mantida entre as chamadas)
};

//tabela de arquivos abertos: a posição é o fd e o conteúdo é o nome do arquivo
//as posições 0, 1 e 2 ficam reservadas (stdin, stdout, stderr) como no linux
string tabela_fd[10];

//controle simples de exclusão mútua (bloqueio)
bool bloqueado = false;
int dono_bloqueio = -1;

//contador para numerar as operações exibidas na tela
int passo = 1;

//valor que estava no dados.txt quando o programa começou
int valor_inicial = 0;

//regrava o valor inicial para que as duas situações comecem iguais
void restaurar_arquivo() {
    ofstream arq(NOME_ARQUIVO);
    arq << valor_inicial;
    arq.close();
}

//equivalente ao open(): procura um fd livre e associa ao arquivo
int abrir(int pid, string nome) {
    for (int fd = 3; fd < 10; fd++) {
        if (tabela_fd[fd] == "") {
            tabela_fd[fd] = nome;
            cout << "   [open]  pid " << pid << " abriu " << nome << " -> fd " << fd << endl;
            return fd;
        }
    }
    return -1;
}

//equivalente ao close(): libera o fd na tabela
void fechar(int pid, int fd) {
    cout << "   [close] pid " << pid << " fechou fd " << fd << endl;
    tabela_fd[fd] = "";
}

//equivalente ao read(): lê o valor inteiro do arquivo ligado ao fd
int ler(int fd) {
    int valor = 0;
    ifstream arq(tabela_fd[fd]);
    arq >> valor;
    arq.close();
    return valor;
}

//equivalente ao write(): sobrescreve o arquivo ligado ao fd com o novo valor
void escrever(int fd, int valor) {
    ofstream arq(tabela_fd[fd]);
    arq << valor;
    arq.close();
}

//função obrigatória: executa somente uma etapa do processo por chamada
//usar_bloqueio = false -> situação a (sem sincronização)
//usar_bloqueio = true  -> situação b (com exclusão mútua)
void executar_etapa(Processo &p, bool usar_bloqueio) {
    switch (p.etapa) {

        case LEITURA:
            //na situação b, se outro processo tem o bloqueio, este espera
            if (usar_bloqueio) {
                if (bloqueado && dono_bloqueio != p.pid) {
                    cout << passo++ << ") " << p.nome << " (pid " << p.pid
                         << ") aguardando o bloqueio..." << endl;
                    return; //não avança de etapa
                }
                bloqueado = true;
                dono_bloqueio = p.pid;
                cout << passo << ") " << p.nome << " obteve o bloqueio" << endl;
            }
            p.fd = abrir(p.pid, NOME_ARQUIVO);
            p.valor_local = ler(p.fd);
            cout << passo++ << ") " << p.nome << " (pid " << p.pid << ") leu o valor "
                 << p.valor_local << " [fd " << p.fd << "]" << endl;
            p.etapa = ATUALIZACAO;
            break;

        case ATUALIZACAO:
            //calcula o novo valor apenas na variável local
            p.valor_local = p.valor_local + p.incremento;
            cout << passo++ << ") " << p.nome << " (pid " << p.pid << ") somou "
                 << p.incremento << " -> valor local = " << p.valor_local << endl;
            p.etapa = ESCRITA;
            break;

        case ESCRITA:
            //grava o valor local no arquivo
            escrever(p.fd, p.valor_local);
            cout << passo++ << ") " << p.nome << " (pid " << p.pid << ") escreveu "
                 << p.valor_local << " no arquivo [fd " << p.fd << "]" << endl;
            p.etapa = FINALIZACAO;
            break;

        case FINALIZACAO:
            //fecha o arquivo e, na situação b, libera o bloqueio
            fechar(p.pid, p.fd);
            p.fd = -1;
            if (usar_bloqueio) {
                bloqueado = false;
                dono_bloqueio = -1;
                cout << passo << ") " << p.nome << " liberou o bloqueio" << endl;
            }
            cout << passo++ << ") " << p.nome << " (pid " << p.pid << ") finalizou" << endl;
            p.etapa = TERMINADO;
            break;

        case TERMINADO:
            //processo já terminou, não faz nada
            break;
    }
}

//executa uma situação intercalando p1 e p2, uma etapa de cada vez
void executar_situacao(string titulo, bool usar_bloqueio) {
    cout << "\n========== " << titulo << " ==========" << endl;

    restaurar_arquivo();
    passo = 1;
    bloqueado = false;
    dono_bloqueio = -1;

    //pids simulados dos dois processos
    Processo p1 = {"proc1", 1001, -1, 50, 0, LEITURA};
    Processo p2 = {"proc2", 1002, -1, 30, 0, LEITURA};

    cout << "valor inicial no arquivo: " << valor_inicial << endl;

    //a mesma ordem de intercalação é usada nas duas situações
    while (p1.etapa != TERMINADO || p2.etapa != TERMINADO) {
        executar_etapa(p1, usar_bloqueio);
        executar_etapa(p2, usar_bloqueio);
    }

    //lê o valor final direto do arquivo
    int valor_final;
    ifstream arq(NOME_ARQUIVO);
    arq >> valor_final;
    arq.close();

    cout << "valor final no arquivo: " << valor_final
         << " (esperado: " << valor_inicial + p1.incremento + p2.incremento << ")" << endl;
}

int main() {
    //o arquivo dados.txt precisa existir antes de executar
    ifstream arq(NOME_ARQUIVO);
    if (!arq) {
        cout << "erro: o arquivo " << NOME_ARQUIVO << " nao existe." << endl;
        cout << "crie o arquivo com o comando: make dados.txt" << endl;
        return 1;
    }

    //lê o valor que está no arquivo e usa como ponto de partida
    if (!(arq >> valor_inicial)) {
        cout << "erro: o arquivo " << NOME_ARQUIVO << " nao contem um numero inteiro." << endl;
        return 1;
    }
    arq.close();

    executar_situacao("situacao a - sem sincronizacao", false);
    executar_situacao("situacao b - com exclusao mutua", true);
    return 0;
}
