/*
 * main.c - Avaliacao empirica de algoritmos de ordenacao
 *
 * Modos de uso:
 *   ./ordenacao            -> modo interativo (usuario escolhe tipo e tamanho)
 *   ./ordenacao --bench [n_max] [repeticoes] [tipo] [n_min]
 *                          -> modo benchmark: roda os tipos e tamanhos e imprime
 *                             uma tabela CSV (tipo,n,algoritmo,ms).
 *                             tipo: 0=todos (padrao), 1=aleatorio, 2=crescente, 3=decrescente
 *                             Ex.: ./ordenacao --bench 1000000 1 1 1000000
 *                                  roda so o vetor aleatorio de 1.000.000
 *
 * Compilar:  gcc -O0 -o ordenacao main.c -pthread
 *   (Windows/Dev-C++: o -pthread nao e necessario)
 * (usa -O0 para evitar que o compilador otimize/elimine os lacos medidos)
 *
 * No modo interativo o programa mostra um CRONOMETRO EM TEMPO REAL: uma
 * segunda thread imprime o tempo decorrido enquanto o algoritmo ordena.
 * O tempo oficial continua sendo medido so na thread principal, da chamada
 * da funcao de ordenacao ate o seu termino.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sort.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif

/* ---------- Medicao de tempo em milissegundos ---------- */
#ifdef _WIN32
static double agora_ms(void) {               /* Windows: contador de alta resolucao */
    LARGE_INTEGER freq, cont;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&cont);
    return (double)cont.QuadPart * 1000.0 / (double)freq.QuadPart;
}
#else
static double agora_ms(void) {               /* Linux/macOS: relogio monotonico */
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}
#endif

/* Tipos de vetor */
enum { ALEATORIO = 1, CRESCENTE = 2, DECRESCENTE = 3 };

static const char *nome_tipo(int t) {
    return t == ALEATORIO ? "aleatorio" : t == CRESCENTE ? "crescente" : "decrescente";
}

/* Preenche o vetor conforme o tipo escolhido */
static void gerar_vetor(int v[], int n, int tipo) {
    for (int i = 0; i < n; i++) {
        if (tipo == ALEATORIO)
            /* rand() pode ter RAND_MAX pequeno (32767 no Windows) ou grande
               (2147483647 no Linux). Combinamos duas chamadas usando long long
               (64 bits), o que evita overflow de inteiro com sinal, e limitamos
               o resultado ao intervalo 0..999999. */
            v[i] = (int)(((long long)rand() * 32768LL + rand()) % 1000000);
        else if (tipo == CRESCENTE)
            v[i] = i;
        else
            v[i] = n - i;
    }
}

/* Verifica se o vetor esta em ordem crescente (validacao do resultado) */
static int esta_ordenado(const int v[], int n) {
    for (int i = 1; i < n; i++)
        if (v[i - 1] > v[i]) return 0;
    return 1;
}

/* Tipo "ponteiro para funcao de ordenacao" */
typedef void (*FuncOrd)(int[], int);

/*
 * Ordena uma COPIA do vetor original com a funcao dada e devolve o tempo
 * gasto (ms), medido da chamada a funcao ate o seu termino.
 * A copia (backup restaurado) garante as mesmas condicoes para os 3 algoritmos.
 */
static double medir(FuncOrd f, const int original[], int trabalho[], int n) {
    memcpy(trabalho, original, (size_t)n * sizeof(int));   /* restaura o vetor */
    double ini = agora_ms();
    f(trabalho, n);
    double fim = agora_ms();
    if (!esta_ordenado(trabalho, n))
        fprintf(stderr, "ERRO: vetor nao ficou ordenado!\n");
    return fim - ini;
}


/* ---------- Cronometro em tempo real (modo interativo) ----------
 * Uma thread auxiliar imprime o tempo decorrido a cada 100 ms, na mesma
 * linha (\r), enquanto a thread principal executa a ordenacao. */
static volatile int rodando = 0;        /* 1 enquanto a ordenacao esta em execucao */
static double t_inicio = 0;             /* instante em que o cronometro comecou   */
static const char *nome_alg = "";       /* nome do algoritmo em execucao          */

static void mostrar_tempo(void) {
    printf("\r%s %.1f ms (ordenando...)   ", nome_alg, agora_ms() - t_inicio);
    fflush(stdout);
}

#ifdef _WIN32
static DWORD WINAPI cronometro(LPVOID arg) {
    (void)arg;
    while (rodando) { mostrar_tempo(); Sleep(100); }
    return 0;
}
#else
static void *cronometro(void *arg) {
    (void)arg;
    while (rodando) { mostrar_tempo(); usleep(100000); }
    return NULL;
}
#endif

/* Igual a medir(), mas exibindo o cronometro ao vivo. Imprime o resultado final. */
static double medir_ao_vivo(const char *nome, FuncOrd f, const int original[], int trabalho[], int n) {
    memcpy(trabalho, original, (size_t)n * sizeof(int));   /* restaura o vetor */
    nome_alg = nome;
    t_inicio = agora_ms();
    rodando = 1;
#ifdef _WIN32
    HANDLE th = CreateThread(NULL, 0, cronometro, NULL, 0, NULL);
#else
    pthread_t th;
    pthread_create(&th, NULL, cronometro, NULL);
#endif
    double ini = agora_ms();              /* tempo oficial: so a chamada da funcao */
    f(trabalho, n);
    double fim = agora_ms();
    rodando = 0;                          /* avisa a thread do cronometro para parar */
#ifdef _WIN32
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
#else
    pthread_join(th, NULL);
#endif
    if (!esta_ordenado(trabalho, n))
        fprintf(stderr, "ERRO: vetor nao ficou ordenado!\n");
    printf("\r%s %.3f ms                    \n", nome, fim - ini);
    return fim - ini;
}

/* ---------- Modo interativo ---------- */
static void modo_interativo(void) {
    int tipo, n;
    printf("=== Avaliacao de algoritmos de ordenacao ===\n");
    printf("Tipo do vetor:\n 1 - Aleatorio\n 2 - Crescente\n 3 - Decrescente\nEscolha: ");
    if (scanf("%d", &tipo) != 1 || tipo < 1 || tipo > 3) {
        printf("Opcao invalida.\n");
        return;
    }
    printf("Tamanho do vetor (ex.: 100, 1000, 10000, 100000, 1000000): ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        printf("Tamanho invalido.\n");
        return;
    }

    int *original = malloc((size_t)n * sizeof(int));   /* vetor gerado (backup) */
    int *trabalho = malloc((size_t)n * sizeof(int));   /* vetor que sera ordenado */
    if (!original || !trabalho) {
        printf("Memoria insuficiente.\n");
        free(original); free(trabalho);
        return;
    }

    srand((unsigned)time(NULL));          /* novo vetor aleatorio a cada execucao */
    gerar_vetor(original, n, tipo);

    printf("\nVetor %s com %d elementos. Ordenando...\n\n", nome_tipo(tipo), n);
    medir_ao_vivo("selection sort", selection_sort, original, trabalho, n);
    medir_ao_vivo("insertion sort", insertion_sort, original, trabalho, n);
    medir_ao_vivo("bubble sort",    bubble_sort,    original, trabalho, n);

    free(original);
    free(trabalho);
}

/* ---------- Modo benchmark (gera dados para tabelas/graficos) ---------- */
static void modo_benchmark(int n_max, int reps, int so_tipo, int n_min) {
    int tamanhos[] = {100, 1000, 10000, 100000, 1000000};
    const char *nomes[] = {"selection", "insertion", "bubble"};
    FuncOrd funcs[] = {selection_sort, insertion_sort, bubble_sort};

    srand(12345);                          /* semente fixa: resultados reproduziveis */
    printf("tipo,n,algoritmo,ms\n");
    for (int tipo = ALEATORIO; tipo <= DECRESCENTE; tipo++) {
        if (so_tipo && tipo != so_tipo) continue;
        for (int k = 0; k < 5; k++) {
            int n = tamanhos[k];
            if (n > n_max || n < n_min) continue;
            int *orig = malloc((size_t)n * sizeof(int));
            int *work = malloc((size_t)n * sizeof(int));
            if (orig == NULL || work == NULL) {
                fprintf(stderr, "Erro: memoria insuficiente.\n");
                free(orig);
                free(work);
                return;
            }
            double soma[3] = {0, 0, 0};
            /* para tamanhos grandes uma unica repeticao e suficiente */
            int r_eff = (n >= 100000) ? 1 : reps;
            for (int r = 0; r < r_eff; r++) {
                gerar_vetor(orig, n, tipo);          /* novo vetor a cada repeticao */
                for (int a = 0; a < 3; a++) {
                    /* aviso de progresso (stderr) para execucoes longas */
                    fprintf(stderr, "[%s n=%d] rodando %s sort...\n", nome_tipo(tipo), n, nomes[a]);
                    soma[a] += medir(funcs[a], orig, work, n);
                }
            }
            for (int a = 0; a < 3; a++)
                printf("%s,%d,%s,%.3f\n", nome_tipo(tipo), n, nomes[a], soma[a] / r_eff);
            fflush(stdout);
            free(orig);
            free(work);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "--bench") == 0) {
        int n_max = (argc > 2) ? atoi(argv[2]) : 100000;
        int reps  = (argc > 3) ? atoi(argv[3]) : 5;
        int tipo  = (argc > 4) ? atoi(argv[4]) : 0;
        int n_min = (argc > 5) ? atoi(argv[5]) : 0;
        modo_benchmark(n_max, reps, tipo, n_min);
    } else {
        modo_interativo();
    }
    return 0;
}
