/*
 * sort.h - Biblioteca de algoritmos de ordenacao (vetores de inteiros)
 * Disciplina: Estrutura de Dados I - Sistemas de Informacao
 *
 * Contem:
 *   - selection_sort : ordenacao por selecao
 *   - insertion_sort : ordenacao por insercao
 *   - bubble_sort    : ordenacao por bolha (com parada antecipada)
 *
 * Todas as funcoes ordenam o vetor "v" de tamanho "n" em ordem CRESCENTE,
 * modificando o proprio vetor (ordenacao in-place).
 */

#ifndef SORT_H
#define SORT_H

/* Troca o conteudo de duas posicoes de memoria */
static void trocar(int *a, int *b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

/*
 * SELECTION SORT
 * Ideia: a cada passo i, procura o menor elemento do trecho nao ordenado
 * [i..n-1] e o coloca na posicao i.
 * Complexidade: O(n^2) em TODOS os casos (sempre faz n(n-1)/2 comparacoes).
 * Numero de trocas: no maximo n-1.
 */
static void selection_sort(int v[], int n) {
    for (int i = 0; i < n - 1; i++) {
        int menor = i;                       /* indice do menor valor encontrado */
        for (int j = i + 1; j < n; j++) {
            if (v[j] < v[menor])
                menor = j;
        }
        if (menor != i)
            trocar(&v[i], &v[menor]);
    }
}

/*
 * INSERTION SORT
 * Ideia: mantem o prefixo [0..i-1] ordenado e insere v[i] na posicao
 * correta, deslocando para a direita os elementos maiores que ele.
 * Complexidade: melhor caso O(n) (vetor ja crescente);
 *               pior caso e caso medio O(n^2) (vetor decrescente / aleatorio).
 */
static void insertion_sort(int v[], int n) {
    for (int i = 1; i < n; i++) {
        int chave = v[i];                    /* elemento a ser inserido */
        int j = i - 1;
        while (j >= 0 && v[j] > chave) {     /* desloca os maiores uma casa */
            v[j + 1] = v[j];
            j--;
        }
        v[j + 1] = chave;
    }
}

/*
 * BUBBLE SORT
 * Ideia: percorre o vetor comparando pares adjacentes e trocando os que
 * estao fora de ordem; a cada passada o maior elemento "borbulha" ate o
 * final do trecho nao ordenado.
 * Otimizacao: se uma passada completa nao realizar nenhuma troca, o vetor
 * ja esta ordenado e o algoritmo termina.
 * Complexidade: melhor caso O(n) (vetor ja crescente);
 *               pior caso e caso medio O(n^2).
 */
static void bubble_sort(int v[], int n) {
    for (int i = 0; i < n - 1; i++) {
        int trocou = 0;
        for (int j = 0; j < n - 1 - i; j++) {
            if (v[j] > v[j + 1]) {
                trocar(&v[j], &v[j + 1]);
                trocou = 1;
            }
        }
        if (!trocou)                         /* nenhuma troca: ja ordenado */
            break;
    }
}

#endif /* SORT_H */
