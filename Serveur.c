/* ===================== SERVEUR MULTI-CLIENT ===================== */
/* ====== FICHIER : serveur.c ====== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "Joueur.c"

#define BUF_SIZE 1024

int client_count = 0;
int maxClient = 2;
struct Carte cartes[104];
int debutManche = 0;

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct args{
    int* pclient;
    char* pseudo;
}args_t;

void *handle_client(void *arg);
void initCartes();
void distributionCartes(struct Joueur* joueurs);
void boucleManche();

int main(int argc, char* argv[]) {

    initCartes();

    if(argc!=3){
        printf("Utilisation: ./Serveur PORT NBCLIENTS\n");
        exit(1);
    }

    int port = atoi(argv[1]);
    maxClient = atoi(argv[2]);
    struct Joueur joueurs[maxClient];

    int server_fd, new_socket;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket failed"); exit(EXIT_FAILURE); }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) { perror("bind failed"); exit(EXIT_FAILURE); }
    if (listen(server_fd, 5) < 0) { perror("listen failed"); exit(EXIT_FAILURE); }

    printf("Serveur démarré sur le port %d...\n", port);
    printf("En attente de joueur ...\n");

    while (client_count < maxClient) {
        new_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen);
        if (new_socket < 0) { perror("accept"); continue; }

        char pseudo[BUF_SIZE];
        if (client_count >= maxClient) {
            const char *msg = "REFUSED";
            send(new_socket, msg, strlen(msg), 0); // message immédiat de refus
            close(new_socket);  // fermeture directe
            printf("Connexion refusée : limite atteinte (%d clients)\n", maxClient);
            continue;
        }
        struct Joueur j;
        j.id_joueur = client_count;
        j.pseudo = pseudo;
        j.estHumain = 1;
        joueurs[client_count] = j;
        client_count++;
        printf("%d joueur sur %d\n",client_count, maxClient);

        recv(new_socket, pseudo, BUF_SIZE, 0);

        args_t arg;
        arg.pclient = &new_socket;
        arg.pseudo = pseudo;

        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, &arg);
        pthread_detach(tid);
    }
    sleep(1);

    debutManche = 1;
    printf("Debut de la Partie\n\n");
    distributionCartes(joueurs);

    boucleManche();
    close(server_fd);
    pthread_mutex_destroy(&lock);
    return 0;
}

void *handle_client(void *arg) {
    args_t *args = (args_t * )arg;
    char *pseudo = args->pseudo;
    int *socket = malloc(sizeof(int));
    *socket = *(int *)(args->pclient);
    printf("Le client %s vient de se connecter.\n", pseudo);
    int client_socket = *socket;
    char buffer[BUF_SIZE];
    int valread;

    while(debutManche == 0);
    send(client_socket, "BEGIN", 5, 0);

    while ((valread = recv(client_socket, buffer, BUF_SIZE, 0)) > 0) {
        buffer[valread] = '\0';
        printf("Message reçu du client %s: %s\n", pseudo, buffer);
        send(client_socket, buffer, BUF_SIZE, 0);
    }

    close(client_socket);
    pthread_mutex_lock(&lock);
    client_count--;
    pthread_mutex_unlock(&lock);
    printf("Client déconnecté: %s\n", pseudo);
    free(socket);
    return NULL;
}

void initCartes(){
    for(int i = 1 ; i <= 104 ; i++){
        int tetes = 0;
        if((i%10) == 0) tetes += 3;
        if((i%10) == 5) tetes += 2;
        if((i%11) == 0) tetes += 5;
        if(tetes == 0) tetes = 1;
        
        struct Carte c;
        c.numeroCarte = i;
        c.tetesVache = tetes;
        cartes[i-1] = c;
    }
}

void distributionCartes(struct Joueur* joueurs){

    srand(time(NULL));

    int pioche[104];
    int r = -1;

    for(int i = 0 ; i < maxClient ; i++){
        for(int j = 0 ; j < 10 ; j++){
            do{
                r = rand() % 104;
            }while(pioche[r] == -1);
            pioche[r] = -1;
            joueurs[i].deck[j] = cartes[r];
            printf("%d ", joueurs[i].deck[j].numeroCarte);
        }
        printf("\n");
    }
    printf("\n");
}

void boucleManche(){
    while(1);
}