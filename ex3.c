#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <math.h>

typedef struct{
    int *buffer;
    int tam;
    int contador;
    int in;
    int out;
    int finaliza_prod;
}t_canal;

typedef struct{
    int id;
    int primos;
    pthread_t thread;
} t_consumidores;

t_canal canal;
t_consumidores *consumidores;
int num_consumidores = 4;
int total = 0;

sem_t bufferVazio;
sem_t bufferCheio;
sem_t mutex;
sem_t mutex_prod;

int ehPrimo(long long int n)
{
    int i;
    if (n <= 1)
        return 0;
    if (n == 2)
        return 1;
    if (n % 2 == 0)
        return 0;
    for (i = 3; i < sqrt(n) + 1; i += 2)
        if (n % i == 0)
            return 0;
    return 1;
}

void *Produtor(void * arg){

    int N = *((int *) arg);

    for (int ini = 1; ini <= N; ini += canal.tam){
        sem_wait(&mutex_prod); // espera buffer vazio

        int fim = (ini + canal.tam - 1 > N) ? N : ini + canal.tam - 1;
        int numeros = fim - ini + 1;

        for (int i = 0; i < numeros; i++)
        {
            canal.buffer[canal.in] = ini + i;
            canal.in = (canal.in + 1) % canal.tam;
            canal.contador++;
        }

        for (int i = 0; i < numeros; i++)
        {
            sem_post(&bufferCheio);
        }
    }

    canal.finaliza_prod = 1;

    for (int i = 0; i < num_consumidores; i++)
    {
        sem_post(&bufferCheio);
    }
    pthread_exit(NULL);
}

void *Consumidor(void *arg){
    t_consumidores *cons = (t_consumidores*) arg;
    cons->primos = 0;

    while (1)
    {
        sem_wait(&bufferCheio);
        sem_wait(&mutex);
        if(canal.finaliza_prod && canal.contador == 0){
            sem_post(&mutex);
            sem_post(&bufferCheio);
            break;
        }

        int numero = canal.buffer[canal.out];
        canal.out = (canal.out + 1) % canal.tam;
        canal.contador--;

        sem_post(&mutex);

        if(ehPrimo(numero)){
            cons->primos++;
            printf("Thread %d encontrou %d (primo)\n", cons->id, numero);
        }

        sem_post(&bufferVazio);

        if(canal.contador == 0){
            sem_post(&mutex_prod);
        }
    }

    pthread_exit(NULL);
}

int main(int argc, char *argv[]){
    if(argc<3) {
      printf("Digite: %s <N> <M>\n", argv[0]);
      return 1;
   }
    int N = atoi(argv[1]), M = atoi(argv[2]);

    canal.buffer = (int*)malloc(M * sizeof(int));
    canal.tam = M;
    canal.contador = 0;
    canal.in = 0;
    canal.out = 0;
    canal.finaliza_prod = 0;

    sem_init(&bufferVazio, 0, M);
    sem_init(&bufferCheio, 0, 0);
    sem_init(&mutex, 0, 1);
    sem_init(&mutex_prod, 0, 1);

    consumidores = (t_consumidores*)malloc(num_consumidores*sizeof(t_consumidores));

    for(int i = 0; i<num_consumidores; i++){
        consumidores[i].id = i;
        pthread_create(&consumidores[i].thread, NULL, Consumidor, &consumidores[i]);

    }

    pthread_t prod_thread;
    pthread_create(&prod_thread, NULL, Produtor, &N);

    pthread_join(prod_thread, NULL);

    for(int i = 0; i < num_consumidores; i++){
        pthread_join(consumidores[i].thread, NULL);
    }

    int t_vencedora = 0;
    int maximo_primos = 0;

    for(int i = 0; i < num_consumidores; i++){
        total+= consumidores[i].primos;
        printf("Thread %d encontrou %d primos\n", consumidores[i].id, consumidores[i].primos);
        if(consumidores[i].primos > maximo_primos){
            maximo_primos = consumidores[i].primos;
            t_vencedora = consumidores[i].id;
        }
    }

    printf("\nTotal de primos: %d\n", total);
    printf("Thread vencedora: %d com %d primos\n", t_vencedora, maximo_primos);

    free(canal.buffer);
    free(consumidores);
    sem_destroy(&bufferCheio);
    sem_destroy(&bufferVazio);
    sem_destroy(&mutex);
    sem_destroy(&mutex_prod);

    return 0;
}