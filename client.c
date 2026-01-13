// client.c
// Client simple pour "6 qui prend"
// Il reçoit l'état du jeu (plateau + main) puis joue quand c'est son tour.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdbool.h>

#define MAX_HAND 10

// tableau pour stocker la main du joueur
int hand[MAX_HAND];
int piles[4][6]; //SERVENT A L'AFFICHAGE DETAILLÉ
int taillePiles[4];
int tailleMain = MAX_HAND;
int hand_count = 0;

// fonction pour parser la main reçue
void parse_hand(const char* str) {
    hand_count = 0;
    // str ressemble à "HAND: 3 25 67 ..."
    const char* p = strchr(str, ':');
    if (!p) return;
    p++; // avancer après ':'
    char tmp[256];
    strncpy(tmp, p, sizeof(tmp)-1);
    tmp[sizeof(tmp)-1] = '\0';

    char* token = strtok(tmp, " ");
    while (token && hand_count < MAX_HAND) {
        hand[hand_count++] = atoi(token);
        token = strtok(NULL, " ");
    }
}


void parse_pile(const char* str) {
    char pile[4][32];
    memset(pile[0], 0, sizeof(pile[0]));
    memset(pile[1], 0, sizeof(pile[1]));
    memset(pile[2], 0, sizeof(pile[2]));
    memset(pile[3], 0, sizeof(pile[3]));

    sscanf(str, "%31[^\n]\n%31[^\n]\n%31[^\n]\n%31[^;]", pile[0], pile[1], pile[2], pile[3]);

    for(int i=0; i<4; i++){
        // pile[i] ressemble à "Pile n°N: 3 25 67 ..."
        const char* p = strchr(pile[i], ':');
        if (!p) return;
        p++; // avancer après ':'
        char tmp[256];
        strncpy(tmp, p, sizeof(tmp)-1);
        tmp[sizeof(tmp)-1] = '\0';
        char* pile = strtok(tmp, "\n");
        char* token = strtok(tmp, " ");
        while(token && atoi(token) != piles[i][taillePiles[i]-1]){
            piles[i][taillePiles[i]] = atoi(token);
            taillePiles[i]++;
            token = strtok(NULL, " ");
        }
        pile = strtok(NULL, "\n");
    }
}


// vérifier si une carte est dans la main
int card_in_hand(int card) {
    for (int i = 0; i < hand_count; i++) {
        if (hand[i] == card) return 1;
    }
    return 0;
}


int nbTetesVache(int carte){
    int tetes = 0;
    if(carte!=0){
        if((carte%10) == 0) tetes += 3;
        if((carte%10) == 5) tetes += 2;
        if((carte%11) == 0) tetes += 5;
        if(tetes == 0) tetes = 1;
    }
    return tetes;
}


  // AFICHAGE DETAILLÉ DES PILES ET MAINS
void afficheDeckJoueur(int deck[]){
    char result[2048];
    sprintf(result, 
        "Votre deck:\n"
        "____________________________\n"
        "| Valeur | Tête de vache(s)|\n"
        "|--------------------------|\n"
    );
    for (int i = 0; i < tailleMain; i++) {
        char temp1[1024];
        char temp2[1024];
        sprintf(temp1, 
            "|  %3d   |       %d         |\n", deck[i], nbTetesVache(deck[i])
        );
        sprintf(temp2, 
            "|--------------------------|\n"
        );
        strcat(result, temp1);
        strcat(result, temp2);
    }
    printf("%s\n", result);
    // char test[2048];
    // strcpy(test, afficheDeckJoueur(joueu[0].deck));
    // printf("%s\n", test);
}


void affichePile(int n){
    int cpt = 0;
    for(int i=0; i<taillePiles[n]; i++){
        cpt += nbTetesVache(piles[n][i]);
    }
    char result[1024];
    sprintf(result, 
        "____________________________________________\n"
        "|Dernière carte jouée         |    %3d     |\n"
        "|Nombre total de tête de vache|    %3d     |\n"
        "|Nombre de cartes             |    %3d     |\n"
        "--------------------------------------------\n", 
        piles[n][taillePiles[n]-1], cpt, taillePiles[n]
    );
    printf("%s\n", result);
    // char test[2048];
    // strcpy(test, affichePile(pile, sizeof(pile)/sizeof(pile[0])));
    // printf("%s\n", test);
}


void affichePileDetail(int n){
    char result[2048];
    sprintf(result, 
        "Pile n° %d:\n"
        "____________________________\n"
        "| Valeur | Tête de vache(s)|\n"
        "|--------------------------|\n",
        n+1
    );
    for(int i=0; i<taillePiles[n]; i++){
        char temp1[1024];
        char temp2[1024];
        sprintf(temp1, 
            "|  %3d   |      %3d        |\n", piles[n][i], nbTetesVache(piles[n][i])
        );
        sprintf(temp2, 
            "|--------------------------|\n"
        );
        strcat(result, temp1);
        strcat(result, temp2);
    }
    printf("%s", result);
    affichePile(n);
    // char test[4096];
    // strcpy(test, affichePileDetail(pile, 1, size(pile)));
    // printf("%s\n", test);
}



int main(int argc, char* argv[]) {
     if(argc!=4){
        printf("Utilisation: ./Serveur ADRESSE_IP PORT PSEUDO\n");
        exit(1);
    }

    char* adresseIP = argv[1];
    int port = atoi(argv[2]);
    char* pseudo = argv[3];

    int sock;
    struct sockaddr_in addr;
    sock = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(adresseIP);
    connect(sock, (struct sockaddr*)&addr, sizeof(addr));

    send(sock, pseudo, strlen(pseudo), 0);

    char buffer[512];
    char rows[256], playerHand[50];

    bool continuer = true;

    while (continuer) 
    {
        for(int i=0; i<4; i++){
            taillePiles[i] = 0;
        }
        memset(rows, 0, sizeof(rows));
        memset(playerHand, 0, sizeof(playerHand));

        int n = recv(sock, buffer, sizeof(buffer)-1, 0);
        if (n <= 0) break;
        buffer[n] = '\0';

        // Le serveur nous donne nos informations
        if (strncmp(buffer, "Pile n°", 7) == 0)
        {
            sscanf(buffer, "%255[^;];%49[^;]", rows, playerHand);

            // Plateau
            parse_pile(rows);
            printf("%s\n", rows);
            for(int i=0; i<4; i++){
                affichePileDetail(i);
            }

            // Main
            parse_hand(playerHand);
            afficheDeckJoueur(hand);

            // Choix de la carte à jouer
            printf("A vous de jouer\n");
            int card;
            do {
                printf("Entrez une carte valide: ");
                char line[64];
                fgets(line, sizeof(line), stdin);
                card = atoi(line);
                if (!card_in_hand(card)) {
                    printf("Carte invalide, réessayez.\n");
                    card = -1;
                }
            } while (card == -1);

            // envoyer la carte choisie
            //TODO: diminuer la carte du deck et supprimer la carte
            char msg[64];
            snprintf(msg, sizeof(msg), "%d\n", card);
            send(sock, msg, strlen(msg), 0);
            tailleMain--;
        }
        else if (strncmp(buffer, "CHOIX", 5) == 0) 
        {
            sscanf(buffer, "%*[^;];%49[^;]", rows);
            // Plateau
            // printf("Plateau: %s\n", rows+5);

            int row;
            do {
                printf("Votre carte ne peut pas être placée.\n");
                printf("Choisissez une pile à prendre (1-4): ");
                char line[64];
                fgets(line, sizeof(line), stdin);
                row = atoi(line);
            } while (row < 1 || row > 4);
        
            char msg[64];
            snprintf(msg, sizeof(msg), "%d\n", row);
            send(sock, msg, strlen(msg), 0);
        }
        //Affichage des gagnants
        else if(strncmp(buffer, "WIN", 3) == 0){
            const char* p = strchr(buffer, ':');
            if (!p) break;
            p++; // avancer après ':'
            char tmp[256];
            strncpy(tmp, p, sizeof(tmp)-1);
            tmp[sizeof(tmp)-1] = '\0';
            
            printf("Le(s) gagnants est/sont : %s\n", tmp);
        }
        // Le serveur nous indique la fin du jeu
        else if (strncmp(buffer, "END", 3) == 0) 
        {
            printf("Partie terminée.\n");
            continuer = false;
        }
        else
        {
            printf("Erreur inconnue\n");
            continuer = false;
        }
    }

    close(sock);
    return 0;
}