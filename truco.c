/*
 * ================================================================
 *  TRUCO SIMPLIFICADO - USF 2026
 *  Projeto N1 - Estruturas de Dados
 *
 *  Estrutura principal: FILA ENCADEADA (implementada do zero)
 *
 *  Compilar:
 *    gcc -o truco main.c -Wall -std=c99
 *  Executar:
 *    ./truco      (Linux/Mac)
 *    truco.exe    (Windows)
 * ================================================================
 */

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ================================================================
 *  COMPATIBILIDADE WINDOWS / LINUX
 * ================================================================ */
#ifdef _WIN32
  #include <windows.h>
  #define LIMPAR()   system("cls")
  #define DORMIR(ms) Sleep(ms)
  static void habilitarCores(void) {
      HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
      DWORD m = 0;
      GetConsoleMode(h, &m);
      #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
        #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
      #endif
      SetConsoleMode(h, m | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
      SetConsoleOutputCP(65001);
  }
#else
  #include <unistd.h>
  #define LIMPAR() system("clear")
  static void habilitarCores(void) {}
  static void DORMIR(int ms) {
      struct timespec ts;
      ts.tv_sec  = ms / 1000;
      ts.tv_nsec = (ms % 1000) * 1000000L;
      nanosleep(&ts, NULL);
  }
#endif

/* ================================================================
 *  CORES ANSI
 * ================================================================ */
#define RST  "\033[0m"
#define BOLD "\033[1m"
#define DIM  "\033[2m"
#define VRM  "\033[31m"
#define VRD  "\033[32m"
#define AMR  "\033[33m"
#define AZL  "\033[34m"
#define MAG  "\033[35m"
#define CYN  "\033[36m"
#define BCO  "\033[37m"

/* ================================================================
 *  SIMBOLOS
 *  Naipes: bytes UTF-8 explicitos (Copas, Ouros, Espadas, Paus)
 *  Demais: ASCII puro - funciona em qualquer terminal
 * ================================================================ */
#define SIM_COPAS   "\xe2\x99\xa5"   /* Copas   */
#define SIM_OUROS   "\xe2\x99\xa6"   /* Ouros   */
#define SIM_ESPADAS "\xe2\x99\xa0"   /* Espadas */
#define SIM_PAUS    "\xe2\x99\xa3"   /* Paus    */
#define EM_DASH     "-"
#define BOLA_CH     "o"
#define BOLA_VA     "."
#define SETA        ">>"

/* ================================================================
 *  BORDAS DAS CARTAS - ASCII puro
 * ================================================================ */
#define C_TL "+"
#define C_TR "+"
#define C_BL "+"
#define C_BR "+"
#define C_H  "-"
#define C_V  "|"
#define BLOC "#"

/* ================================================================
 *  STRUCT CARTA - No' da fila encadeada
 *  6 campos de dados + ponteiro de encadeamento
 * ================================================================ */
typedef struct Carta {
    int  id;
    int  valor;        /* forca numerica (1=mais fraca, 10=manilha) */
    char nome[5];      /* "A","2","3","4","5","6","7","J","Q","K"   */
    char naipe[10];    /* "Paus","Copas","Espadas","Ouros"           */
    int  manilha;      /* 1 se for o 7                              */
    int  descartada;   /* 1 se ja foi jogada nesta rodada           */
    struct Carta* prox;
} Carta;

/* ================================================================
 *  STRUCT FILA - Estrutura principal (FIFO encadeada)
 * ================================================================ */
typedef struct {
    Carta* frente;
    Carta* fundo;
    int    tamanho;
} Fila;

/* ================================================================
 *  STRUCT JOGADOR
 * ================================================================ */
#define MAX_JOGADORES 4
#define MAX_NOME      30

typedef struct {
    char   nome[MAX_NOME];
    Carta* mao[3];
    int    n_cartas;
    int    vitorias;
} Jogador;

/* ================================================================
 *  SECAO 1 - FILA ENCADEADA (implementada do zero)
 *  Esta secao nao foi alterada - e' o nucleo do projeto.
 * ================================================================ */

/* criarFila - aloca e inicializa fila vazia. O(1) */
Fila* criarFila(void) {
    Fila* f = (Fila*)malloc(sizeof(Fila));
    f->frente = f->fundo = NULL;
    f->tamanho = 0;
    return f;
}

/* filaVazia - verifica se a fila nao tem elementos. O(1) */
int filaVazia(Fila* f) {
    return (!f || f->tamanho == 0);
}

/* enfileirar - insere no' no fundo da fila (pushBack). O(1) */
void enfileirar(Fila* f, Carta* c) {
    if (!f || !c) return;
    c->prox = NULL;
    if (f->fundo) f->fundo->prox = c;
    else          f->frente      = c;
    f->fundo = c;
    f->tamanho++;
}

/* desenfileirar - remove e retorna no' da frente (popFront). O(1) */
Carta* desenfileirar(Fila* f) {
    if (filaVazia(f)) return NULL;
    Carta* c  = f->frente;
    f->frente = c->prox;
    if (!f->frente) f->fundo = NULL;
    c->prox = NULL;
    f->tamanho--;
    return c;
}

/* liberarFila - percorre e libera todos os nos' da fila. O(n) */
void liberarFila(Fila* f) {
    if (!f) return;
    Carta* c = f->frente;
    while (c) { Carta* p = c->prox; free(c); c = p; }
    free(f);
}

/* ================================================================
 *  SECAO 2 - BARALHO (nao alterado)
 * ================================================================ */

/*
 * Hierarquia: 7(manilha)=10 > 3=9 > 2=8 > A=7 > K=6 >
 *             J=5 > Q=4 > 6=3 > 5=2 > 4=1
 */
static int calcValor(const char* n) {
    if (!strcmp(n,"7")) return 10;
    if (!strcmp(n,"3")) return  9;
    if (!strcmp(n,"2")) return  8;
    if (!strcmp(n,"A")) return  7;
    if (!strcmp(n,"K")) return  6;
    if (!strcmp(n,"J")) return  5;
    if (!strcmp(n,"Q")) return  4;
    if (!strcmp(n,"6")) return  3;
    if (!strcmp(n,"5")) return  2;
    return 1;
}

/* criarBaralho - cria fila com 40 cartas (baralho sem 8, 9 e 10) */
Fila* criarBaralho(void) {
    const char* naipes[] = {"Paus","Copas","Espadas","Ouros"};
    const char* nomes[]  = {"A","2","3","4","5","6","7","J","Q","K"};
    Fila* b = criarFila();
    int id = 0;
    for (int n = 0; n < 4; n++)
        for (int v = 0; v < 10; v++) {
            Carta* c = (Carta*)malloc(sizeof(Carta));
            c->id         = id++;
            strcpy(c->nome,  nomes[v]);
            strcpy(c->naipe, naipes[n]);
            c->valor      = calcValor(nomes[v]);
            c->manilha    = !strcmp(nomes[v],"7") ? 1 : 0;
            c->descartada = 0;
            c->prox       = NULL;
            enfileirar(b, c);
        }
    return b;
}

/* embaralhar - Fisher-Yates sobre vetor auxiliar de ponteiros */
void embaralhar(Fila* f) {
    if (filaVazia(f)) return;
    int n = f->tamanho;
    Carta** v = (Carta**)malloc(n * sizeof(Carta*));
    Carta* c = f->frente;
    for (int i = 0; i < n; i++) { v[i] = c; c = c->prox; }
    for (int i = n-1; i > 0; i--) {
        int j = rand() % (i+1);
        Carta* t = v[i]; v[i] = v[j]; v[j] = t;
    }
    f->frente = v[0]; f->fundo = v[n-1];
    for (int i = 0; i < n; i++)
        v[i]->prox = (i+1 < n) ? v[i+1] : NULL;
    free(v);
}

/* distribuirCartas - retira 3 cartas da frente da fila para cada jogador */
void distribuirCartas(Fila* baralho, Jogador* jogadores, int n) {
    for (int i = 0; i < n; i++) {
        jogadores[i].n_cartas = 0;
        jogadores[i].vitorias = 0;
        for (int k = 0; k < 3; k++) {
            jogadores[i].mao[k] = desenfileirar(baralho);
            if (jogadores[i].mao[k]) {
                jogadores[i].mao[k]->descartada = 0;
                jogadores[i].n_cartas++;
            }
        }
    }
}

/* devolverCartas - devolve as cartas dos jogadores ao fundo da fila */
void devolverCartas(Fila* baralho, Jogador* jogadores, int n) {
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 3; k++)
            if (jogadores[i].mao[k]) {
                jogadores[i].mao[k]->descartada = 0;
                enfileirar(baralho, jogadores[i].mao[k]);
                jogadores[i].mao[k] = NULL;
            }
}

/* ================================================================
 *  SECAO 3 - INTERFACE VISUAL (melhorada)
 * ================================================================ */

/* simNaipe - retorna o simbolo UTF-8 do naipe */
static const char* simNaipe(const char* naipe) {
    if (!strcmp(naipe,"Copas"))   return SIM_COPAS;
    if (!strcmp(naipe,"Ouros"))   return SIM_OUROS;
    if (!strcmp(naipe,"Espadas")) return SIM_ESPADAS;
    return SIM_PAUS;
}

/* corNaipe - retorna a cor ANSI do naipe */
static const char* corNaipe(const char* naipe) {
    if (!strcmp(naipe,"Copas") || !strcmp(naipe,"Ouros")) return VRM;
    return AZL;
}

/* pausar - aguarda o usuario pressionar ENTER */
void pausar(void) {
    printf("\n  " DIM "[ pressione ENTER para continuar ]" RST);
    int c; while ((c = getchar()) != '\n' && c != EOF);
}

/* lerInteiro - le' um inteiro validado no intervalo [min, max] */
int lerInteiro(int min, int max) {
    int val;
    while (1) {
        if (scanf("%d", &val) == 1 && val >= min && val <= max) {
            int c; while ((c = getchar()) != '\n' && c != EOF);
            return val;
        }
        int c; while ((c = getchar()) != '\n' && c != EOF);
        printf("  " VRM "Opcao invalida. Digite entre %d e %d: " RST, min, max);
    }
}

/* lerNome - le' string do terminal com tamanho limitado */
void lerNome(char* buf, int tam) {
    fgets(buf, tam, stdin);
    buf[strcspn(buf, "\n")] = '\0';
    if (buf[0] == '\0') strcpy(buf, "Jogador");
}

/* linhaSep - imprime uma linha separadora do tipo "+-----+" */
static void linhaSep(int larg, char canto, char meio) {
    printf("  %c", canto);
    for (int i = 0; i < larg; i++) printf("%c", meio);
    printf("%c\n", canto);
}

/* ================================================================
 *  RENDERIZACAO DE CARTAS GRANDES (ASCII art)
 *
 *  Cada carta ocupa 7 linhas visuais + 1 linha de badge (manilha).
 *  O buffer CARD_BUF = 64 bytes e' suficiente para todas as linhas,
 *  mesmo as que contem caracteres UTF-8 multi-byte.
 *
 *  Formato:
 *    +---------+
 *    | A       |
 *    |         |
 *    |   (nipe)  |
 *    |         |
 *    |       A |
 *    +---------+
 *     [MANILHA]   <- so aparece se for o 7
 * ================================================================ */
#define CARD_H   8     /* linhas por carta (7 visuais + 1 badge) */
#define CARD_BUF 64    /* bytes por linha do buffer              */

typedef struct {
    char        ln[CARD_H][CARD_BUF];
    const char* cor;
    int         manilha;
} CartaRender;

/*
 * renderCarta - preenche o CartaRender com as linhas da carta.
 * Suporta tres casos: carta NULL (slot vazio), carta oculta e
 * carta normal (com ou sem manilha).
 */
static void renderCarta(Carta* c, int oculta, CartaRender* r) {

    /* --- Slot vazio: jogador ainda nao jogou --- */
    if (!c) {
        r->cor     = DIM;
        r->manilha = 0;
        strcpy(r->ln[0], C_TL C_H C_H C_H C_H C_H C_H C_H C_H C_H C_TR);
        strcpy(r->ln[1], C_V "         " C_V);
        strcpy(r->ln[2], C_V "         " C_V);
        strcpy(r->ln[3], C_V "  [ -- ] " C_V);
        strcpy(r->ln[4], C_V "         " C_V);
        strcpy(r->ln[5], C_V "         " C_V);
        strcpy(r->ln[6], C_BL C_H C_H C_H C_H C_H C_H C_H C_H C_H C_BR);
        strcpy(r->ln[7], "           ");
        return;
    }

    /* --- Verso da carta (face down) --- */
    if (oculta) {
        r->cor     = AZL;
        r->manilha = 0;
        strcpy(r->ln[0], C_TL C_H C_H C_H C_H C_H C_H C_H C_H C_H C_TR);
        strcpy(r->ln[1], C_V BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC C_V);
        strcpy(r->ln[2], C_V BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC C_V);
        strcpy(r->ln[3], C_V BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC C_V);
        strcpy(r->ln[4], C_V BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC C_V);
        strcpy(r->ln[5], C_V BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC BLOC C_V);
        strcpy(r->ln[6], C_BL C_H C_H C_H C_H C_H C_H C_H C_H C_H C_BR);
        strcpy(r->ln[7], "           ");
        return;
    }

    /* --- Carta normal --- */
    r->manilha = c->manilha;
    r->cor = c->manilha ? AMR : corNaipe(c->naipe);

    const char* sim = simNaipe(c->naipe);

    /* Linha 0: topo  +---------+ */
    strcpy(r->ln[0], C_TL C_H C_H C_H C_H C_H C_H C_H C_H C_H C_TR);

    /* Linha 1: valor no canto superior esquerdo | A       | */
    snprintf(r->ln[1], CARD_BUF, C_V " %s       " C_V, c->nome);

    /* Linhas 2 e 4: vazias */
    strcpy(r->ln[2], C_V "         " C_V);
    strcpy(r->ln[4], C_V "         " C_V);

    /* Linha 3: naipe centralizado |  (naipe)  | */
    snprintf(r->ln[3], CARD_BUF, C_V "    %s    " C_V, sim);

    /* Linha 5: valor no canto inferior direito |       A | */
    snprintf(r->ln[5], CARD_BUF, C_V "       %s " C_V, c->nome);

    /* Linha 6: base  +---------+ */
    strcpy(r->ln[6], C_BL C_H C_H C_H C_H C_H C_H C_H C_H C_H C_BR);

    /* Linha 7: badge de manilha (ou espacos para alinhar) */
    if (c->manilha)
        strcpy(r->ln[7], " [MANILHA] ");
    else
        strcpy(r->ln[7], "           ");
}

/*
 * imprimirRenders - imprime N cartas renderizadas lado a lado,
 * linha por linha. Esta e' a funcao base usada pelas demais.
 */
static void imprimirRenders(CartaRender* r, int n) {
    for (int l = 0; l < CARD_H; l++) {
        printf("   ");
        for (int i = 0; i < n; i++) {
            if (r[i].manilha)
                printf(BOLD AMR "%s" RST, r[i].ln[l]);
            else
                printf("%s%s" RST, r[i].cor, r[i].ln[l]);
            printf("  "); /* espaco entre cartas */
        }
        printf("\n");
    }
}

/*
 * desenharCarta - imprime uma unica carta grande no terminal.
 * Substitui o antigo formato "[ K(Copas) ]" por ASCII art de 8 linhas.
 */
void desenharCarta(Carta* c, int oculta) {
    CartaRender r;
    renderCarta(c, oculta, &r);
    imprimirRenders(&r, 1);
}

/*
 * desenharLinhaCartas - exibe as cartas disponiveis do jogador
 * lado a lado, com os indices [1] [2] [3] acima de cada uma.
 */
void desenharLinhaCartas(Jogador* j, int mostrar_idx) {
    int disp[3], n = 0;
    for (int i = 0; i < 3; i++)
        if (j->mao[i] && !j->mao[i]->descartada)
            disp[n++] = i;

    if (n == 0) {
        printf("   " DIM "(sem cartas)\n" RST);
        return;
    }

    /* Indices numerados acima de cada carta */
    if (mostrar_idx) {
        printf("   ");
        for (int d = 0; d < n; d++)
            printf(BOLD CYN "    [%d]    " RST "  ", d+1);
        printf("\n");
    }

    /* Renderiza e imprime as cartas lado a lado */
    CartaRender r[3];
    for (int d = 0; d < n; d++)
        renderCarta(j->mao[disp[d]], 0, &r[d]);
    imprimirRenders(r, n);
}

/*
 * desenharPlacar - exibe o placar com indicadores visuais.
 * Bola cheia (o) = rodada vencida. Vazia (o) = ainda nao.
 */
void desenharPlacar(Jogador* jogadores, int n, int rodada) {
    printf("\n");
    linhaSep(46, '+', '-');
    printf("  | " BOLD "PLACAR" RST " " EM_DASH " Rodada %d de 3\n", rodada);
    linhaSep(46, '+', '-');
    for (int i = 0; i < n; i++) {
        printf("  | " BOLD "%-16s" RST " ", jogadores[i].nome);
        for (int v = 0; v < 3; v++) {
            if (v < jogadores[i].vitorias)
                printf(VRD BOLD BOLA_CH RST " ");
            else
                printf(DIM BOLA_VA RST " ");
        }
        printf("  (%d vitoria(s))\n", jogadores[i].vitorias);
    }
    linhaSep(46, '+', '-');
}

/*
 * desenharMesa - exibe a area da mesa com as cartas ja jogadas.
 * Mostra o nome de cada jogador acima da respectiva carta.
 */
void desenharMesa(Jogador* jogadores, Carta** jogadas, int n) {
    printf("\n  " BOLD AMR "  " SETA " M E S A " SETA "\n" RST);
    linhaSep(46, '+', '-');

    /* Nome de cada jogador acima de sua carta */
    printf("   ");
    for (int i = 0; i < n; i++)
        printf(CYN "%-11.11s" RST "  ", jogadores[i].nome);
    printf("\n");

    /* Cartas lado a lado */
    CartaRender r[MAX_JOGADORES];
    for (int i = 0; i < n; i++)
        renderCarta(jogadas[i], 0, &r[i]);
    imprimirRenders(r, n);

    linhaSep(46, '+', '-');
}

/* ================================================================
 *  SECAO 4 - CABECALHO E TELAS
 * ================================================================ */

/* cabecalho - titulo principal do jogo */
void cabecalho(void) {
    printf("\n");
    printf(BOLD MAG
        "  +==========================================+\n"
        "  |                                          |\n"
        "  |        T R U C O  Simplificado           |\n"
        "  |       USF 2026  |  Estrut. de Dados      |\n"
        "  |                                          |\n"
        "  +==========================================+\n"
        RST "\n");
}

/* telaRegras - exibe as regras do jogo */
void telaRegras(void) {
    LIMPAR();
    cabecalho();
    linhaSep(46, '+', '-');
    printf("  | " BOLD CYN "REGRAS DO JOGO\n" RST);
    linhaSep(46, '+', '-');
    printf("  |  2 a 4 jogadores humanos\n");
    printf("  |  Cada jogador recebe 3 cartas\n");
    printf("  |  3 rodadas por partida\n");
    printf("  |  Vence quem ganhar 2 das 3 rodadas\n");
    printf("  |  Empate na rodada: ninguem pontua\n");
    linhaSep(46, '+', '-');

    printf("\n  " BOLD AMR "Hierarquia (maior " EM_DASH "> menor):\n\n" RST);
    printf("   " BOLD AMR " 7 " RST " > "
           VRD "3 > 2 > A > K > J > Q" RST " > "
           DIM "6 > 5 > 4\n\n" RST);
    printf("   " AMR BOLD SETA " O 7 e a MANILHA " EM_DASH
           " carta mais forte!\n\n" RST);
    printf("   " DIM "Baralho: 40 cartas (sem 8, 9 e 10)\n");
    printf("   Naipes: "
           VRM SIM_COPAS " Copas  "
           VRM SIM_OUROS " Ouros  "
           AZL SIM_ESPADAS " Espadas  "
           AZL SIM_PAUS " Paus\n\n" RST);
    pausar();
}

/* ================================================================
 *  SECAO 5 - LOGICA DO JOGO (estrutura intacta, display melhorado)
 * ================================================================ */

/*
 * jogarRodada - cada jogador escolhe uma carta, as cartas sao
 * comparadas e o vencedor e' determinado.
 * Retorna o indice do vencedor, ou -1 em caso de empate.
 */
int jogarRodada(Jogador* jogadores, int n, int rodada, int quem_comeca) {
    Carta* jogada[MAX_JOGADORES] = {NULL};
    int maiorValor = -1, vencedor = -1, empate = 0;

    for (int turno = 0; turno < n; turno++) {
        int idx = (quem_comeca + turno) % n;
        Jogador* j = &jogadores[idx];

        /* Tela de passagem de vez */
        if (turno > 0) {
            LIMPAR();
            cabecalho();
            printf("\n\n  " BOLD MAG "Hora de %s jogar.\n" RST, j->nome);
            printf("  " DIM "(Os outros olhem para o lado!)\n\n" RST);
            pausar();
        }

        /* Monta lista de cartas disponiveis */
        int disp = 0, mapa[3] = {-1,-1,-1};
        for (int i = 0; i < 3; i++)
            if (j->mao[i] && !j->mao[i]->descartada)
                mapa[disp++] = i;

        LIMPAR();
        cabecalho();
        desenharPlacar(jogadores, n, rodada);
        desenharMesa(jogadores, jogada, n);

        printf("\n  " BOLD CYN "Vez de %s:\n\n" RST, j->nome);
        desenharLinhaCartas(j, 1);
        printf("\n");

        /* Dica se tiver a manilha */
        for (int i = 0; i < disp; i++)
            if (j->mao[mapa[i]]->manilha)
                printf("  " AMR BOLD "  " SETA " Voce tem a MANILHA [%d]!\n\n" RST, i+1);

        printf("  " BCO "Qual carta jogar? [1-%d]: " RST, disp);
        int esc = lerInteiro(1, disp);
        int ci  = mapa[esc-1];

        /* Pequena animacao antes de revelar */
        printf("\n  jogando");
        for (int i = 0; i < 3; i++) { DORMIR(300); printf("."); fflush(stdout); }
        printf("\n");
        desenharCarta(j->mao[ci], 0);
        DORMIR(600);

        jogada[idx]            = j->mao[ci];
        j->mao[ci]->descartada = 1;
        j->n_cartas--;

        if (j->mao[ci]->valor > maiorValor) {
            maiorValor = j->mao[ci]->valor;
            vencedor   = idx;
            empate     = 0;
        } else if (j->mao[ci]->valor == maiorValor) {
            empate = 1;
        }
    }

    /* Resultado da rodada */
    LIMPAR();
    cabecalho();
    desenharMesa(jogadores, jogada, n);
    printf("\n");

    if (empate) {
        printf("  " AZL BOLD "  Poxa, empatou! Ninguem pontua nessa rodada.\n" RST);
        return -1;
    }

    jogadores[vencedor].vitorias++;
    printf("  " VRD BOLD "  " SETA " %s venceu a rodada %d!\n" RST,
           jogadores[vencedor].nome, rodada);
    return vencedor;
}

/* determinarVencedor - retorna o indice do vencedor da partida ou -1 */
int determinarVencedor(Jogador* jogadores, int n) {
    int max = 0, venc = -1, emp = 0;
    for (int i = 0; i < n; i++) {
        if (jogadores[i].vitorias > max) {
            max = jogadores[i].vitorias; venc = i; emp = 0;
        } else if (jogadores[i].vitorias == max && max > 0) {
            emp = 1;
        }
    }
    return emp ? -1 : venc;
}

/* ================================================================
 *  SECAO 6 - CONFIGURACAO, MENU E FLUXO PRINCIPAL
 * ================================================================ */

/* configurarJogadores - solicita quantidade e nomes dos jogadores */
int configurarJogadores(Jogador* jogadores) {
    LIMPAR();
    cabecalho();
    linhaSep(46, '+', '-');
    printf("  | " BOLD CYN " NOVA PARTIDA\n" RST);
    linhaSep(46, '+', '-');
    printf("\n  Quantos vao jogar? " CYN "[2-4]" RST ": ");
    int n = lerInteiro(2, 4);

    for (int i = 0; i < n; i++) {
        printf("\n  " CYN "Jogador %d" RST " " EM_DASH " Digite seu nome: ", i+1);
        lerNome(jogadores[i].nome, MAX_NOME);
        jogadores[i].vitorias = 0;
        jogadores[i].n_cartas = 0;
        for (int k = 0; k < 3; k++) jogadores[i].mao[k] = NULL;
        printf("  " VRD BOLD "  " SETA " %s entrou!\n" RST, jogadores[i].nome);
    }
    return n;
}

/* telaFimPartida - exibe o resultado final da partida */
void telaFimPartida(Jogador* jogadores, int n) {
    LIMPAR();
    cabecalho();
    desenharPlacar(jogadores, n, 3);

    int venc = determinarVencedor(jogadores, n);
    printf("\n");
    linhaSep(46, '+', '-');
    if (venc >= 0) {
        printf("  | " VRD BOLD " Parabens, %s!\n" RST, jogadores[venc].nome);
        printf("  | " VRD      " Voce venceu a partida!\n" RST);
    } else {
        printf("  | " AZL BOLD " Empate geral " EM_DASH " foi quase!\n" RST);
    }
    linhaSep(46, '+', '-');
}

/* iniciarPartida - controla o fluxo completo de uma partida */
void iniciarPartida(void) {
    Jogador jogadores[MAX_JOGADORES];
    int n = configurarJogadores(jogadores);

    Fila* baralho = criarBaralho();
    srand((unsigned)time(NULL));
    embaralhar(baralho);
    distribuirCartas(baralho, jogadores, n);

    LIMPAR();
    cabecalho();
    printf("\n  " VRD "Cartas distribuidas! Boa sorte a todos.\n" RST);
    DORMIR(800);

    int quemComeca = 0;
    for (int rod = 1; rod <= 3; rod++) {
        int venc = jogarRodada(jogadores, n, rod, quemComeca);
        if (venc >= 0) quemComeca = venc;

        int enc = 0;
        for (int i = 0; i < n; i++)
            if (jogadores[i].vitorias >= 2) { enc = 1; break; }

        pausar();
        if (enc) break;
    }

    telaFimPartida(jogadores, n);
    devolverCartas(baralho, jogadores, n);
    liberarFila(baralho);
    pausar();
}

/* menuPrincipal - loop do menu inicial */
void menuPrincipal(void) {
    int opcao;
    do {
        LIMPAR();
        cabecalho();
        printf("   " DIM "Jogo de Cartas  |  Fila Encadeada\n\n" RST);
        linhaSep(36, '+', '-');
        printf("  |  " BOLD "[1]" RST "  " VRD "%-29s" RST "|\n", "Jogar nova partida");
        printf("  |  " BOLD "[2]" RST "  " CYN "%-29s" RST "|\n", "Ver as regras");
        printf("  |  " BOLD "[3]" RST "  " VRM "%-29s" RST "|\n", "Sair do jogo");
        linhaSep(36, '+', '-');
        printf("\n  Escolha: ");
        opcao = lerInteiro(1, 3);

        if (opcao == 1) iniciarPartida();
        if (opcao == 2) telaRegras();
    } while (opcao != 3);

    printf("\n  " MAG "Ate' a proxima! Bom truco!\n\n" RST);
}

int main(void) {
    habilitarCores();
    menuPrincipal();
    return 0;
}
