# Simulação de Gerenciamento de Arquivos Abertos e Acesso Concorrente

## Sobre o trabalho

O programa simula dois processos (Proc1 e Proc2) acessando o mesmo arquivo, `dados.txt`, que começa com o valor 100:

- **Proc1** (pid 1001) soma 50;
- **Proc2** (pid 1002) soma 30;
- resultado esperado: 100 + 50 + 30 = **180**.

São demonstradas duas situações:

| Situação | Descrição | Valor final |
| --- | --- | --- |
| A | Acesso sem sincronização (condição de corrida) | 130 |
| B | Acesso com exclusão mútua (bloqueio) | 180 |

## Como funciona

- `abrir`, `fechar`, `ler` e `escrever` representam `open()`, `close()`, `read()` e `write()`.
- Cada processo recebe um descritor de arquivo (FD) de uma tabela simulada; os FDs 0, 1 e 2 ficam reservados, como no Linux.
- A função `executar_etapa` executa **uma etapa por vez** de um processo: leitura, atualização, escrita e finalização. A etapa atual fica guardada no próprio processo, o que permite intercalar P1 e P2.
- As duas situações usam a mesma função e a mesma ordem de intercalação. Na Situação B, o processo só lê se conseguir o bloqueio; caso contrário, aguarda.

## Como compilar e executar (Linux / GitHub Codespaces)

O arquivo `dados.txt` precisa existir antes da execução, pois o programa abre esse arquivo e usa o valor que está nele como ponto de partida. Se ele não existir, o programa mostra um erro e encerra.

```bash
make      # compila o programa e cria o dados.txt (com 100) se ele não existir
./main
```

Ao final da execução, o `dados.txt` fica com o resultado da Situação B. Para voltar ao valor 100:

```bash
make clean
make
```

## Arquivos

| Arquivo | Conteúdo |
| --- | --- |
| `main.cpp` | Código-fonte da simulação |
| `dados.txt` | Arquivo compartilhado pelos processos; começa com o valor 100 |
| `Makefile` | Compila o programa e cria o `dados.txt` quando ele não existe |
