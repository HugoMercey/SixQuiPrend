#include "Carte.c"

struct Joueur{
    int id_joueur;
    char* pseudo;
    int estHumain;
    struct Carte deck[];
};