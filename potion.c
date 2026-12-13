/*
Nome: Raika Aguilar Alves
Matrícula: 26.2.4221
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "modo_texto.h" // biblioteca de cores e desenhos 

// constantes globais do jogo
#define CAPACIDADE_FRASCO 4            // limite de pocoes por frasco
#define MAX_NOME 50                    // tamanho maximo do nome do jogador
#define MAX_RANKING 10                 // maximo de posicoes no ranking
#define ARQUIVO_RANKING "ranking.rnk" // nome do arquivo binario do ranking

// estrutura que armazena todos os dados da partida atual
typedef struct {
    char nomeJogador[MAX_NOME]; // nome do jogador
    int dificuldade;            // 1 = Facil, 2 = Medio, 3 = Dificil
    int numFrascos;             // total de frascos (5, 7 ou 9)
    int numCores;               // total de cores (3, 5 ou 7)
    int movimentos;             // quantidade de jogadas feitas
    int **frascos;              // matriz dos frascos (alocada dinamicamente)
    int jogoAtivo;              // 1 = jogando, 0 = sem partida
} Jogo;

// estrutura usada para salvar e ler os recordes no ranking
typedef struct {
    char nome[MAX_NOME]; // nome do jogador
    int nivel;           // nivel jogado (1, 2 ou 3)
    int movimentos;      // quantidade de movimentos ate vencer
} Ranking;

// prototipos das funcoes do jogo
void limparBuffer(void);                                    
void pausarTela(void);                                      
void removerEnter(char texto[]);                           
void exibirCabecalho(void);                                 
void inicializarJogo(Jogo *j);                              
void alocarMatrizFrascos(Jogo *j);                          
void liberarMemoria(Jogo *j);                               
void gerarTabuleiroAleatorio(Jogo *j);                      
void novoJogo(Jogo *j);                                     
void exibirTabuleiro(const Jogo *j);                       
int validarEMover(Jogo *j, int origem, int destino);        
int verificarVitoria(const Jogo *j);                        
void loopPartida(Jogo *j);                                  
void salvarJogo(const Jogo *j);                             
int carregarJogo(Jogo *j);                                  
void atualizarRanking(const Jogo *j);                       
void exibirRanking(void);                                   
void exibirMenu(void);                                      
void exibirInstrucoes(void);                                

// limpa o que sobrou no teclado ate encontrar o ENTER
void limparBuffer(void) {
    char c;
    c = getchar();
    while (c != '\n') {
        c = getchar();
    }
}

void pausarTela(void) {  // pausa a tela ate o jogador pressionar enter
    printf("\n  Pressione " TEXTO_AMARELO "ENTER" COR_RESET " para continuar...");
    limparBuffer();
}

void removerEnter(char texto[]) { // substitui o '\n' lido pelo fgets pelo fim de string '\0'
    int i = 0;
    while (texto[i] != '\0') {
        if (texto[i] == '\n') {
            texto[i] = '\0';
            break;
        }
        i++;
    }
}

void exibirCabecalho(void) { // desenha a moldura superior com o nome do jogo
    printf("\n  " BOX_SE);
    repetir(BOX_H, 56);
    printf(BOX_SD "\n");

    printf("  " BOX_V "                " TEXTO_CIANO "POTION SORT - ALQUIMISTA" COR_RESET "                " BOX_V "\n");

    printf("  " BOX_IE);
    repetir(BOX_H, 56);
    printf(BOX_ID "\n\n");
}

void inicializarJogo(Jogo *j) {  // define valores iniciais seguros antes de comecar qualquer partida
    strcpy(j->nomeJogador, "");
    j->dificuldade = 0;
    j->numFrascos = 0;
    j->numCores = 0;
    j->movimentos = 0;
    j->frascos = NULL;
    j->jogoAtivo = 0;
}

void alocarMatrizFrascos(Jogo *j) {  // aloca dinamicamente a matriz dos frascos
    int i;

    // cria as 4 linhas da matriz
    j->frascos = (int **)malloc(CAPACIDADE_FRASCO * sizeof(int *));
    if (j->frascos == NULL) {
        printf("Erro fatal: falha na alocacao de memoria.\n");
        exit(1);
    }
    // cria as colunas (frascos) de cada linha ja zeradas com calloc
    for (i = 0; i < CAPACIDADE_FRASCO; i++) {
        j->frascos[i] = (int *)calloc(j->numFrascos, sizeof(int));
        if (j->frascos[i] == NULL) {
            printf("Erro fatal: falha na alocacao de memoria.\n");
            exit(1);
        }
    }
}

void liberarMemoria(Jogo *j) { // libera a memoria alocada para a matriz dos frascos
    int i;

    if (j->frascos != NULL) {
        for (i = 0; i < CAPACIDADE_FRASCO; i++) {
            free(j->frascos[i]);
        }
        free(j->frascos);
        j->frascos = NULL;
    }
    j->jogoAtivo = 0;
}

void gerarTabuleiroAleatorio(Jogo *j) {  // preenche os frascos com as cores sorteadas, deixando 2 frascos vazios no final
    int totalUnidades = j->numCores * CAPACIDADE_FRASCO;
    int *pool;
    int idx, cor, k, i, r, temp, f, alt;

    pool = (int *)malloc(totalUnidades * sizeof(int));
    if (pool == NULL) {
        printf("Erro fatal: falha na alocacao de memoria.\n");
        exit(1);
    }
    // coloca 4 unidades de cada cor no vetor auxiliar
    idx = 0;
    for (cor = 1; cor <= j->numCores; cor++) {
        for (k = 0; k < CAPACIDADE_FRASCO; k++) {
            pool[idx] = cor;
            idx++;
        }
    }

   // mistura as cores do vetor trocando posicoes aleatorias
    for (i = totalUnidades - 1; i > 0; i--) {
        r = rand() % (i + 1);
        temp = pool[i];
        pool[i] = pool[r];
        pool[r] = temp;
    }
    // distribui as cores misturadas nos primeiros frascos
    idx = 0;
    for (f = 0; f < j->numCores; f++) {
        for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
            j->frascos[alt][f] = pool[idx];
            idx++;
        }
    }

    free(pool);
}

void novoJogo(Jogo *j) {  // pede o nome e a dificuldade e monta uma nova partida
    int opcaoNivel = 0;

    liberarMemoria(j);
    limparTela();
    exibirCabecalho();

    printf("  === NOVO JOGO ===\n\n");

    do {
        printf("  Digite seu nome: ");
        fgets(j->nomeJogador, MAX_NOME, stdin);
        removerEnter(j->nomeJogador);
        if (strlen(j->nomeJogador) == 0) {
            printf("  " TEXTO_VERMELHO "Digite um nome valido!" COR_RESET "\n");
        }
    } while (strlen(j->nomeJogador) == 0);

    do {
        printf("\n  Escolha o nivel de dificuldade:\n");
        printf("  " TEXTO_VERDE "[1]" COR_RESET " Facil   (3 cores, 5 frascos)\n");
        printf("  " TEXTO_AMARELO "[2]" COR_RESET " Medio   (5 cores, 7 frascos)\n");
        printf("  " TEXTO_VERMELHO "[3]" COR_RESET " Dificil (7 cores, 9 frascos)\n");
        printf("  Opcao: ");
        if (scanf("%d", &opcaoNivel) != 1) {
            limparBuffer();
            opcaoNivel = 0;
        } else {
            limparBuffer();
        }
        if (opcaoNivel < 1 || opcaoNivel > 3) {
            printf("  " TEXTO_VERMELHO "Nivel invalido! Tente novamente." COR_RESET "\n");
        }
    } while (opcaoNivel < 1 || opcaoNivel > 3);

    j->dificuldade = opcaoNivel;
    if (opcaoNivel == 1) {
        j->numCores = 3;
        j->numFrascos = 5;
    } else if (opcaoNivel == 2) {
        j->numCores = 5;
        j->numFrascos = 7;
    } else {
        j->numCores = 7;
        j->numFrascos = 9;
    }

    j->movimentos = 0;
    alocarMatrizFrascos(j);
    gerarTabuleiroAleatorio(j);
    j->jogoAtivo = 1;
}

void exibirTabuleiro(const Jogo *j) {  // mostra o tabuleiro atual do jogo na tela
    int alt, f, cor;

    limparTela();
    exibirCabecalho();

    printf("  Nivel: " TEXTO_AMARELO);
    if (j->dificuldade == 1) {
        printf("Facil");
    } else if (j->dificuldade == 2) {
        printf("Medio");
    } else {
        printf("Dificil");
    }
    printf(COR_RESET " | Jogador: " TEXTO_CIANO "%s" COR_RESET "\n", j->nomeJogador);

    printf("  Dica: Digite 'origem destino' (ex: 1 2) ou 0 para o menu\n  ");
    repetir(BOX_H, 68);
    printf("\n\n");

    // desenha as 4 linhas dos frascos usando caixinhas coloridas da paleta
    for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
        printf("   ");
        for (f = 0; f < j->numFrascos; f++) {
            cor = j->frascos[alt][f];
            printf(BOX_V);
            if (cor == 0) {
                printf("     ");
            } else {
                printf("%s  %d  " COR_RESET, corPaleta(cor), cor);
            }
            printf(BOX_V " ");
        }
        printf("\n");
    }

    // base lisa dos frascos
    printf("   ");
    for (f = 0; f < j->numFrascos; f++) {
        printf(BOX_IE BOX_H BOX_H BOX_H BOX_H BOX_H BOX_ID " ");
    }
    printf("\n");

    // numeração dos frascos: F1, F2, F3...
    printf("   ");
    for (f = 0; f < j->numFrascos; f++) {
        printf("  F%d    ", f + 1);
    }
    printf("\n\n  ");

    repetir(BOX_H, 68);
    printf("\n  Movimentos realizados: " TEXTO_AMARELO "%d" COR_RESET "\n", j->movimentos);
}

int validarEMover(Jogo *j, int origem, int destino) { // verifica as regras e realiza a jogada entre origem e destino
    int idxOrig = origem - 1;
    int idxDest = destino - 1;
    int linhaTopoOrig = -1;
    int linhaTopoDest = -1;
    int alt, corOrig, linhaInsercao;

    // verifica se os numeros dos frascos digitados realmente existem
    if (idxOrig < 0 || idxOrig >= j->numFrascos || idxDest < 0 || idxDest >= j->numFrascos) {
        printf("\n  " TEXTO_VERMELHO "Erro: Frasco inexistente!" COR_RESET "\n");
        return 0;
    }
    // impede mover de um frasco para ele mesmo
    if (idxOrig == idxDest) {
        printf("\n  " TEXTO_VERMELHO "Erro: Origem e destino devem ser diferentes!" COR_RESET "\n");
        return 0;
    }

    // procura de cima para baixo a primeira pocao no frasco de origem
    for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
        if (j->frascos[alt][idxOrig] != 0) {
            linhaTopoOrig = alt;
            break;
        }
    }
    // se nao encontrou nenhuma pocao, o frasco de origem esta vazio
    if (linhaTopoOrig == -1) {
        printf("\n  " TEXTO_VERMELHO "Erro: O frasco de origem F%d esta vazio!" COR_RESET "\n", origem);
        return 0;
    }

    // procura a pocao mais alta no frasco de destino
    for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
        if (j->frascos[alt][idxDest] != 0) {
            linhaTopoDest = alt;
            break;
        }
    }
    // se o topo do destino esta na linha 0, o frasco ja esta cheio
    if (linhaTopoDest == 0) {
        printf("\n  " TEXTO_VERMELHO "Erro: O frasco de destino F%d esta cheio!" COR_RESET "\n", destino);
        return 0;
    }

    // guarda a cor da pocao que vai sair da origem
    corOrig = j->frascos[linhaTopoOrig][idxOrig];

    // se o destino nao esta vazio, a cor do topo precisa ser igual a da origem
    if (linhaTopoDest != -1 && j->frascos[linhaTopoDest][idxDest] != corOrig) {
        printf("\n  " TEXTO_VERMELHO "Erro: Cores diferentes no topo dos frascos!" COR_RESET "\n");
        return 0;
    }
    // calcula onde a pocao vai cair no destino (no fundo se vazio, ou uma linha acima do topo)
    if (linhaTopoDest == -1) {
        linhaInsercao = CAPACIDADE_FRASCO - 1;
    } else {
        linhaInsercao = linhaTopoDest - 1;
    }

    j->frascos[linhaInsercao][idxDest] = corOrig;
    j->frascos[linhaTopoOrig][idxOrig] = 0;
    j->movimentos++;

    return 1;  // retorna 1 indicando que a jogada deu certo
}

int verificarVitoria(const Jogo *j) {  // verifica se todos os frascos estao vazios ou cheios com a mesma cor
    int f, alt, base;

    for (f = 0; f < j->numFrascos; f++) {
        base = j->frascos[CAPACIDADE_FRASCO - 1][f];

        if (base == 0) {
            for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
                if (j->frascos[alt][f] != 0) return 0;
            }
        } else {
            for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
                if (j->frascos[alt][f] != base) return 0;
            }
        }
    }
    return 1;  // se passou por todos os frascos sem erro, o jogador venceu
}

void loopPartida(Jogo *j) {  // controla o andamento da partida enquanto o jogador nao vencer ou sair
    int orig, dest;
    char confirmacao;

    while (j->jogoAtivo) {
        exibirTabuleiro(j);

        if (verificarVitoria(j)) {
            printf("\n  " TEXTO_VERDE "PARABENS! Voce ajudou o Alquimista em %d movimentos!" COR_RESET "\n", j->movimentos);
            atualizarRanking(j);
            liberarMemoria(j);
            pausarTela();
            break;
        }

        printf("  Digite origem e destino (ou 0 para voltar ao menu): ");

        if (scanf("%d", &orig) != 1) {
            limparBuffer();
            printf("\n  " TEXTO_VERMELHO "Entrada invalida!" COR_RESET "\n");
            pausarTela();
            continue;
        }

        if (orig == 0) {
            limparBuffer();
            printf("  Deseja voltar ao menu principal (S/N)? ");
            scanf(" %c", &confirmacao);
            limparBuffer();
            if (confirmacao == 'S' || confirmacao == 's') {
                return;
            }
            continue;
        }

        if (scanf("%d", &dest) != 1) {
            limparBuffer();
            printf("\n  " TEXTO_VERMELHO "Entrada invalida! Informe origem e destino." COR_RESET "\n");
            pausarTela();
            continue;
        }
        limparBuffer();

        if (!validarEMover(j, orig, dest)) {
            pausarTela();
        }
    }
}

void salvarJogo(const Jogo *j) {  // salva o estado da partida atual em um arquivo texto .potion
    char nomeArquivo[100];
    char letraNivel;
    int alt, f;
    FILE *fp;

    // impede salvar se nenhuma partida foi iniciada
    if (!j->jogoAtivo) {
        printf("\n  " TEXTO_VERMELHO "Nao ha nenhum jogo em andamento para salvar!" COR_RESET "\n");
        pausarTela();
        return;
    }

    // le o nome do arquivo desejado pelo usuario
    printf("\n  Digite o nome do arquivo para salvar (sem extensao): ");
    fgets(nomeArquivo, 90, stdin);
    removerEnter(nomeArquivo);

    if (strlen(nomeArquivo) == 0) {
        printf("  " TEXTO_VERMELHO "Nome de arquivo invalido!" COR_RESET "\n");
        pausarTela();
        return;
    }

    // adiciona a extensao .potion e abre o arquivo para escrita
    strcat(nomeArquivo, ".potion");

    fp = fopen(nomeArquivo, "w");
    if (fp == NULL) {
        printf("  " TEXTO_VERMELHO "Erro ao criar o arquivo %s." COR_RESET "\n", nomeArquivo);
        pausarTela();
        return;
    }

    // converte o numero da dificuldade para a letra correspondente (F, M ou D)
    if (j->dificuldade == 1) {
        letraNivel = 'F';
    } else if (j->dificuldade == 2) {
        letraNivel = 'M';
    } else {
        letraNivel = 'D';
    }

    // grava o cabecalho da partida (nome, nivel e movimentos)
    fprintf(fp, "%s\n", j->nomeJogador);
    fprintf(fp, "%c\n", letraNivel);
    fprintf(fp, "%d\n", j->movimentos);

    // grava o conteudo de cada frasco linha por linha
    for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
        for (f = 0; f < j->numFrascos; f++) {
            fprintf(fp, "%d ", j->frascos[alt][f]);
        }
        fprintf(fp, "\n");
    }

    // fecha o arquivo e confirma o salvamento na tela
    fclose(fp);
    printf("  " TEXTO_VERDE "Jogo salvo com sucesso em '%s'!" COR_RESET "\n", nomeArquivo);
    pausarTela();
}

int carregarJogo(Jogo *j) {  // carrega uma partida salva a partir de um arquivo texto .potion
    char nomeArquivo[100];
    char letraNivel;
    int tam, alt, f;
    FILE *fp;

    // le o nome do arquivo desejado pelo usuario
    printf("\n  Digite o nome do arquivo salvo (ex: jogo.potion): ");
    fgets(nomeArquivo, 90, stdin);
    removerEnter(nomeArquivo);

    if (strlen(nomeArquivo) == 0) {
        printf("  " TEXTO_VERMELHO "Nome de arquivo invalido!" COR_RESET "\n");
        pausarTela();
        return 0;
    }

    // adiciona ".potion" automaticamente caso o usuario nao tenha digitado a extensao
    tam = strlen(nomeArquivo);
    if (tam < 7 || strcmp(&nomeArquivo[tam - 7], ".potion") != 0) {
        strcat(nomeArquivo, ".potion");
    }

    fp = fopen(nomeArquivo, "r");      // abre o arquivo para leitura
    if (fp == NULL) {
        printf("  " TEXTO_VERMELHO "Erro: Arquivo '%s' nao encontrado." COR_RESET "\n", nomeArquivo);
        pausarTela();
        return 0;
    }

    liberarMemoria(j); // libera qualquer matriz de um jogo anterior antes de carregar o novo

    // le o cabecalho da partida (nome, nivel e movimentos)
    fgets(j->nomeJogador, MAX_NOME, fp);
    removerEnter(j->nomeJogador);

    fscanf(fp, " %c", &letraNivel);
    fscanf(fp, "%d", &j->movimentos);

    // define a dificuldade e o tamanho do tabuleiro com base na letra lida
    if (letraNivel == 'F' || letraNivel == 'f') {
        j->dificuldade = 1; j->numCores = 3; j->numFrascos = 5;
    } else if (letraNivel == 'M' || letraNivel == 'm') {
        j->dificuldade = 2; j->numCores = 5; j->numFrascos = 7;
    } else {
        j->dificuldade = 3; j->numCores = 7; j->numFrascos = 9;
    }

    alocarMatrizFrascos(j);   // cria a matriz na memoria e preenche os frascos com os valores salvos

    for (alt = 0; alt < CAPACIDADE_FRASCO; alt++) {
        for (f = 0; f < j->numFrascos; f++) {
            fscanf(fp, "%d", &j->frascos[alt][f]);
        }
    }

    // fecha o arquivo, ativa a partida e confirma o carregamento
    fclose(fp);
    j->jogoAtivo = 1;
    printf("  " TEXTO_VERDE "Jogo carregado com sucesso! Bem-vindo de volta, %s." COR_RESET "\n", j->nomeJogador);
    pausarTela();
    return 1;
}

void atualizarRanking(const Jogo *j) {  // atualiza e ordena o arquivo binario com os 10 melhores resultados
    Ranking lista[MAX_RANKING + 1];
    Ranking temp;
    int qtd = 0;
    int i, k, trocar;
    FILE *fp;

    fp = fopen(ARQUIVO_RANKING, "rb");
    if (fp != NULL) {
        qtd = fread(lista, sizeof(Ranking), MAX_RANKING, fp);
        fclose(fp);
    }

    strcpy(lista[qtd].nome, j->nomeJogador);
    lista[qtd].nivel = j->dificuldade;
    lista[qtd].movimentos = j->movimentos;
    qtd++;

/*Ordena do menor numero de movimentos para o maior
 (desempate pela dificuldade mais alta)*/

    for (i = 0; i < qtd - 1; i++) {
        for (k = 0; k < qtd - i - 1; k++) {
            trocar = 0;
            if (lista[k].movimentos > lista[k + 1].movimentos) {
                trocar = 1;
            } else if (lista[k].movimentos == lista[k + 1].movimentos &&
                       lista[k].nivel < lista[k + 1].nivel) {
                trocar = 1;
            }
            if (trocar) {
                temp = lista[k];
                lista[k] = lista[k + 1];
                lista[k + 1] = temp;
            }
        }
    }

    if (qtd > MAX_RANKING) qtd = MAX_RANKING;

    // verifica se o jogador entrou no Top Ranking e mostra sua posicao
    for (i = 0; i < qtd; i++) {
        if (strcmp(lista[i].nome, j->nomeJogador) == 0 &&
            lista[i].movimentos == j->movimentos &&
            lista[i].nivel == j->dificuldade) {
            printf("  " TEXTO_AMARELO "Voce entrou no Ranking na %da posicao!" COR_RESET "\n", i + 1);
            break;
        }
    }

    // grava o ranking atualizado no arquivo binario
    fp = fopen(ARQUIVO_RANKING, "wb");
    if (fp != NULL) {
        fwrite(lista, sizeof(Ranking), qtd, fp);
        fclose(fp);
    }
}

void exibirRanking(void) {       // le e mostra os registros salvos no arquivo binario de ranking
    Ranking lista[MAX_RANKING];
    int qtd, i;
    FILE *fp;

    limparTela();
    exibirCabecalho();

    fp = fopen(ARQUIVO_RANKING, "rb");       // tenta abrir o arquivo binario do ranking para leitura
    if (fp == NULL) {
        printf("  Nenhum ranking registrado ainda.\n");
        pausarTela();
        return;
    }

    qtd = fread(lista, sizeof(Ranking), MAX_RANKING, fp);
    fclose(fp);

    // mostra a lista ordenada do primeiro ao ultimo colocado
    printf("  === RANKING TOP 10 ===\n\n");
    for (i = 0; i < qtd; i++) {
        printf("  %d. -  %s | Nivel: ", i + 1, lista[i].nome);
        if (lista[i].nivel == 1) {
            printf("Facil");
        } else if (lista[i].nivel == 2) {
            printf("Medio");
        } else {
            printf("Dificil");
        }
        printf(" | Movimentos: %d\n", lista[i].movimentos);
    }
    printf("\n");
    pausarTela();
}

void exibirMenu(void) { // exibe o menu principal com as opcoes do jogo
    limparTela();
    exibirCabecalho();
    printf("                    === MENU PRINCIPAL ===\n\n");
    printf("  " TEXTO_VERDE    "[N]" COR_RESET " Novo Jogo\n");
    printf("  " TEXTO_AZUL     "[C]" COR_RESET " Carregar Jogo Salvo\n");
    printf("  " TEXTO_AMARELO  "[R]" COR_RESET " Ranking (Top 10)\n");
    printf("  " TEXTO_CIANO    "[S]" COR_RESET " Salvar Jogo Atual\n");
    printf("  " TEXTO_MAGENTA  "[A]" COR_RESET " Ajuda / Instrucoes\n");
    printf("  " TEXTO_VERMELHO "[X]" COR_RESET " Sair\n\n");
    printf("  Escolha uma opcao: ");
}

void exibirInstrucoes(void) { // exibe as regras e comandos basicos para o jogador

    limparTela();
    exibirCabecalho();
    printf("  --- COMO JOGAR --- \n\n");
    printf("  - Objetivo: deixar cada frasco com 4 pocoes da mesma cor\n\n");
    printf("  - Jogada: digite a origem e o destino (ex: 1 3)\n\n");
    printf("  - Regra: so pode mover para frasco vazio ou de mesma cor no topo\n\n");
    printf("  - Digite 0 durante o jogo para voltar ao menu\n\n");
    pausarTela();
}

int main(void) {  

    Jogo jogoAtual;
    char opcao, resp;
    int sair = 0;

    // prepara o terminal, o sorteio aleatorio e o estado inicial do jogo:
    iniciarModoTexto();
    srand((unsigned int)time(NULL));
    inicializarJogo(&jogoAtual);

    while (!sair) {     // loop principal do menu: continua rodando ate o usuario escolher sair
        exibirMenu();
        if (scanf(" %c", &opcao) != 1) {
            limparBuffer();
            continue;
        }
        limparBuffer();

        switch (opcao) {
            case 'N':
            case 'n':
                novoJogo(&jogoAtual);
                loopPartida(&jogoAtual);
                break;

            case 'C':
            case 'c':
                if (carregarJogo(&jogoAtual)) {
                    loopPartida(&jogoAtual);
                }
                break;

            case 'R':
            case 'r':
                exibirRanking();
                break;

            case 'S':
            case 's':
                salvarJogo(&jogoAtual);
                break;

            case 'A':
            case 'a':
                exibirInstrucoes();
                break;

            case 'X':
            case 'x':

                    // pergunta se quer salvar antes de fechar caso haja um jogo ativo
                if (jogoAtual.jogoAtivo) {
                    printf("  Ha um jogo em andamento. Deseja salvar antes de sair (S/N)? ");
                    scanf(" %c", &resp);
                    limparBuffer();
                    if (resp == 'S' || resp == 's') {
                        salvarJogo(&jogoAtual);
                    }
                }

                // libera a memoria alocada e encerra o loop
                liberarMemoria(&jogoAtual);
                sair = 1;
                printf("\n  JOGO ENCERRADO! \n");
                break;

            default:
                printf("\n  " TEXTO_VERMELHO "Opcao invalida! Escolha uma letra valida do menu" COR_RESET "\n");
                pausarTela();
                break;
        }
    }

    // restaura as configuracoes padrao do terminal e finaliza o programa
    finalizarModoTexto();
    return 0;
}