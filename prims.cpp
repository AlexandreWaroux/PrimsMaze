/*
Implémentation de l'algorithme de Prim's aléatoire pour de la génération de labyrinthe, et représenté dans la console en temps réel :
L'algorithme marche comme ça :
1. Commencer avec une grille faite uniquement de murs
2. Prendre une cellule, la marquer comme faisant partie du labyrinthe et ajoutez les voisines de la cellule à la liste des murs
3. Tant qu'il y a des murs dans la liste:
    1. Prendre un mur aléatoire dans la liste, et si la cellule du côté opposé n'est pas dans le labyrinthe:
        a. Creuser le mur et marquer la cellule du côté opposé comme faisant partie du labyrinthe
        b. Ajoutez les voisines de la cellule à la liste des murs
    2. Enlever les murs de la liste pour réduire le nombre

Pour lancer le programme il faut écrire dans le terminal :
    g++ prims.cpp -o prims
    ./prims
*/

#include <iostream>
#include <utility>
#include <vector>
#include <map>
#include <chrono>
#include <thread>
#include <cstdlib> // rand()

using namespace std;

/*
Ci-dessous on utilise des nombres représentés en hexadécimal car ils sont plus compacts que du binaire et car leur représentation
en bits permet de voir quel bit est activé (ex: 0001, 0010, on voit directement où le bit est activé).
C'est très utile pour les flags (valeur binaire qu'on utilise pour indiquer si quelque chose est vrai ou faux : 0 ou 1).
Cela permet aussi de créer des variables qui combinent plusieurs états de flags, car 0x10 et 0x20 ne se chevaucheront jamais.
Cette variable (ex : var = IN | FRONTIER -> 00'11'0000) pourra vérifier à la fois si IN (000'1'0000) et FRONTIER (00'1'00000) sont vraies, 
*/
const int IN = 0x10;        // 0001 0000 en binaire
const int FRONTIER = 0x20;  // 0010 0000 en binaire


//Déclaration des prototypes des fonctions ('sais pas trop si c'est utile)
void addFrontier(int x, int y, vector<vector<int>>& grid, vector<pair<int, int>>& frontier);
void mark(int x, int y, vector<vector<int>>& grid, vector<pair<int, int>>& frontier);
vector<pair<int, int>> neighbors(int x, int y, vector<vector<int>>& grid);




//Directions représentés avec des valuers uniques en binaire pour déterminer vers quelle direction une cellule va ouvrir son mur
enum Direction {    // enum représente un groupe de constantes auxquelles on assigne une valeur int
    NORTH = 1,      // 0001 en valeur binaire, bit 0 activé
    SOUTH = 2,      // 0010 en valeur binaire, bit 1 activé
    EAST = 4,       // 0100 en valeur binaire, bit 2 activé
    WEST = 8        // 1000 en valeur binaire, bit 3 activé
};

//Indique la direction opposée à une autre
//Cela peut servir, quand on ouvre un mur de notre cellule actuelle, à ouvrir le mur opposé dans la cellule voisine
map<int, int> OPPOSITES = { // map est une table d'association (aussi dictionnaire) qui prend deux valeurs
    {NORTH, SOUTH},
    {SOUTH, NORTH},
    {EAST, WEST},
    {WEST, EAST}
};

//Détermine la direction entre deux cellules dans la grille
int direction(int x, int y, int nx, int ny)
{   
    //(x, y) sont les coordonnées de la cellule actuelle; (nx, ny) sont les coordonnées de la voisine (n pour neighbor)
    //On vérifie les 
    if (nx == x+1) return EAST;     // si voisine à une coordonnée x plus grande que l'actuelle, alors elle est à droite (EAST)
    if (nx == x-1) return WEST;     // si voisine à une coordonnée x plus petite que l'actuelle, alors elle est à gauche (WEST)

    if (ny == y+1) return SOUTH;    // si voisine à une coordonnée y plus grande que l'actuelle, alors elle est en bas (SOUTH)
    if (ny == y-1) return NORTH;    // si voisine à une coordonnée y plus petite que l'actuelle, alors elle est en haut (NORTH)
    /*Pourquoi quand "y" augmente on descend ? : en programmation graphique le repère de la grille a souvent l’origine (0,0)
    donc en haut à gauche, et plus "y" augmente, plus on descend*/

    return 0; //Sinon return 0 car aucune direction
}


/*
La fonction addFrontier sert à déterminer les "frontières" du labyrinthe, les cases collées aux cases déjà dans le labyrinthe
Pour faire simple :
Ici le labyrinthe est représenté par une grille de cellules (grid), certaines cellules sont déjà “dans” le labyrinthe (elles sont creusées)
et les cellules autour de celles-ci sont marquées comme frontières. L’algorithme explore ces frontières pour étendre le labyrinthe.
*/
void addFrontier(int x, int y, vector<vector<int>>& grid, vector<pair<int, int>>& frontier)
{
    // grid est la grille du labyrinthe (matrice 2D)
    // frontier est une liste (vector) qui contient toutes les cellules marquées comme “frontière”
    // "&" veut dire qu’on passe les variables par référence, donc on les modifie directement sans les copiées dans une autre variable
    int height = grid.size();   //Nombre de lignes dans la grille
    int width = grid[0].size(); //Nombre de colonnes


    //Vérifie les erreurs, quand x ou y sont plus petits que 0 ou qu'ils sont plus grands ou égaux aux limites du labyrinthe
    if (x < 0 ||  y < 0 || y >= height || x >= width) return;   // si c'est vrai, la fonction se termine
    //Vérifie si la case actuelle est vide ici (ni dans les cases creusées, ni dans les frontières)
    if (grid[y][x] == 0)
    {   
        //Active le flag FRONTIERE
        grid[y][x] |= FRONTIER; // la cellule est marquée comme frontière, "|=" veut dire : ajoute ce flag sans effacer les autres
                                // donc même si la cellule avait déjà d'autres bits, on garde les 1 et on ajoute celui qui veut dire FRONTIER
        frontier.push_back({x, y}); // ajoute la cellule à la liste frontier pour qu'on puisse l'explorer plus tard
    }
}

//Fonction pour initialiser une cellule et mettre ses voisins en frontières
void mark(int x, int y, vector<vector<int>>& grid, vector<pair<int, int>>& frontier)
{
    grid[y][x] |= IN;   // transforme la cellule grâce au flag IN, on ajoute le bit '4' qui fait d'elle un membre du labyrinthe (000'1' 0000)
    addFrontier(x-1, y, grid, frontier);    // appel de addFrontiere pour créer une case frontière au voisin de gauche
    addFrontier(x+1, y, grid, frontier);    // appel de addFrontiere pour créer une case frontière au voisin de droite
    addFrontier(x, y-1, grid, frontier);    // appel de addFrontiere pour créer une case frontière au voisin du haut
    addFrontier(x, y+1, grid, frontier);    // appel de addFrontiere pour créer une case frontière au voisin du bas
}

//Fonction qui retourne les cellules voisines de l'actuelle qui sont déjà dans le labyrinthe : marquées avec le flag IN
vector<pair<int, int>> neighbors(int x, int y, vector<vector<int>>& grid)
{
    vector<pair<int, int>> n;  // créer un vecteur vide qui prend des paires (coordonnées des voisines) sous forme : [(x, y)] 
    int height = grid.size();   // on récupère le nombre de lignes
    int width = grid[0].size(); // on récupère le nombre de colonnes

    if (x > 0 && (grid[y][x-1] & IN))   // si x ne sort pas des limites et si la voisine gauche de la cellule a le flag IN
        n.push_back({x-1, y});          // on l'ajoute au vector de paires 'n'

    if (x+1 < width && (grid[y][x+1] & IN))  // si x+1 ne sort pas des limites des colonnes et si la voisine droite de la cellule a le flag IN
        n.push_back({x+1, y});               // on l'ajoute au vector de paires 'n'

    if (y > 0 && (grid[y-1][x] & IN))   // si y ne sort pas des limites et si la voisine haute de la cellule a le flag IN
        n.push_back({x, y-1});          // on l'ajoute au vector de paires 'n'

    if (y+1 < height && (grid[y+1][x] & IN)) // si y+1 ne sort pas des limites des lignes et si la voisine basse de la cellule a le flag IN
        n.push_back({x, y+1});               // on l'ajoute au vector de paires 'n'

    return n;   // on retourne la liste quand tout a été check
}

//Fonction qui prend un entier cell et qui vérifie si une cellule est "vide", donc soit avec seulement des bits 0, 
//soit avec le flag FRONTIER qui signifie que la case doit être traitée et explorée
bool emptyCell(int cell)
{
    return cell == 0 || cell == FRONTIER;   // retourne un bool qui nous dit si la cellule est vide ou (avec "||") avec le flag FRONTIER
}





//Fonction qui affiche un rendu ASCII du labyrinthe en prennant en paramètre notre grille 
//Chaque cellule (grid[y][x]) contient des bits qui disent où les murs sont ouvert par rapport au Nord, Sud, Est et Ouest
void displayMaze(const vector<vector<int>>& grid)
{
    int height = grid.size();   // hauteur de la grille
    int width = grid[0].size(); // largeur de la grille

    cout << "\033[H"; // séquence ANSI qui permet de mettre le curseur de la console en haut à gauche, utilisé dans les animations console
    cout << " " << string(width * 2 - 1, '_') << "\n";  // créer un espace puis une ligne de "_" en haut de la largeur du labyrinthe

    // Boucle qui parcours les lignes une par une
    for (int y = 0; y < height; ++y) {
        cout << "|";    // on commence chaque ligne par un "|" (mur de gauche)

        //Pour chaque cellule dans la ligne on regarde son contenu pour voir comment l'afficher
        for (int x = 0; x < width; ++x) {

            int cell = grid[y][x];  // la cellule actuelle est stocké dans 'cell'

            //Si la cellule est vide et que sa voisine du bas est vide et dans la grille
            if (emptyCell(cell) && y + 1 < height && emptyCell(grid[y + 1][x])) {
                cout << " ";    // pas de mur

            //Sinon si la cellule a le flag qui dit qu'elle doit être ouverte vers le bas
            } else if(cell & SOUTH) {
                cout << " ";    // pas de mur non plus

            //Si ça ne respecte pas les conditions du haut
            } else {
                cout << "_";    // on met un mur
            }

            //Si la cellule est vide et que sa voisine de droite est vide et dans la grille
            if (emptyCell(cell) && x + 1 < width && emptyCell(grid[y][x + 1])) {
                //Ici si la cellule en dessous ou celle en bas à droite est vide on affiche un passage, sinon un mur
                cout << ((y + 1 < height && (emptyCell(grid[y + 1][x]) || emptyCell(grid[y + 1][x + 1]))) ? " " : "_");

            //Si la cellule a le flag qui dit qu'elle doit être ouverte vers la droite
            } else if (cell & EAST) {
                //Ici on combine deux cellules (actuelle et voisine droite) et on regarde si l'une a le flag d'une ouverture vers le bas
                //Si l'une des deux a bien SOUTH, on affiche un passage sinon un mur 
                cout << (((cell | grid[y][x + 1]) & SOUTH) ? " " : "_");

            //Si ça ne respecte pas les conditions du haut
            } else {
                cout << "|";    // on met un mur
            }
        }
        cout << "\n";   // saut de ligne quand on arrive à la fin de ligne 
    }
}


//Fonction main qui implémente la génération du labyrinthe avec l'algo de Prim
int main(int argc, char* argv[])
{
    //Paramètres de longueur, largeur et seed
    //Quand on lance le programme dans la console, les deux arguments qui suivent sont récupérés dans les variables longueur et largeur, 
    //et par défaut si on ne met rien c'est 10 de longueur, et la longueur pour la largeur (10, un carré)
    int width = (argc > 1) ? atoi(argv[1]) : 10;        // argc[1] sera le premier argument, la longueur, et atoi convertit la chaine en int
    int height = (argc > 2) ? atoi(argv[2]) : width;    // argc[2] sera le deuxième, la largeur
    unsigned int seed = (argc > 3) ? atoi(argv[3]) : time(nullptr); // argc[3] sera le troisième, la "seed", clé de génération aléatoire
    srand(seed);

    //Initialiser la (fameuse) grille
    vector<vector<int>> grid(height, vector<int>(width, 0));    // matrice du labyrinthe, pleine de 0 (murs) de base
    vector<pair<int,int>> frontier;                             // liste des coordonnées des frontières en pair (x, y)

    cout << "\033[2J"; // séquence ANSI qui efface l'écran avant de commencer (plus propre)

    //Point de départ
    //Commencer avec une cellule au hasard grâce a 'mark', qui marque la cellule comme creusée et ajoute ses voisines vides dans 'frontier'
    mark(rand() % width, rand() % height, grid, frontier);


    //Algorithme de Prim
    while(!frontier.empty())    // tant qu'il reste des cellules dans 'frontier'
    {
        int idx = rand() % frontier.size(); // on prend l'indice d’une cellule choisie au hasard dans la liste des frontières
        //Le type 'auto' fait deviné le type au compilateur, et comme 'frontier' est une pair<int, int>, il déduit que x y sont des int
        auto [x, y] = frontier[idx];    // destructuring qui crée les variables x et y qui contiennent les valeurs de cette cellule
        frontier.erase(frontier.begin() + idx); // on enlève la cellule de la liste des frontières pour ne plus la re-traité

        
        auto n = neighbors(x, y, grid); // n devient automatiquement un vecteur qui a les coordonnées des voisines déjà visitées de la cellule
        if (n.empty()) continue;    // si ce n est vide on passe directement à la prochaine itération de while avec 'continue' (sécurité)

        //Créer les variables nx et ny à partir de la pair, où 'nx' prend la première coordonnée et 'ny' la deuxième
        //On cherche ici à relier au hazard une voisine déjà visitée à la cellule actuelle pour les comparées ensuite avec 'direction'
        auto [nx, ny] = n[rand() % n.size()]; // 'rand() % n.size()' choisi au hazard un voisin dans la liste n et n[..] renvoie les coordonnées

        //La fonction 'direcion' retourne une des direction (~ligne 64) pour voir où les deux cellules ont un mur en commun
        //Il est d'ailleurs impossible que 'dir' récupère deux directions car les voisins ne sont pas en diagonale
        int dir = direction(x, y, nx, ny);  // 'dir' est donc la direction entre les coordonnées (x, y) et (nx, ny)
        grid[y][x] |= dir;  // on ajoute le flag de dir (N, S, E ou W) à l'entier stocké dans grid (c'est la direction vers la voisine)
        grid[ny][nx] |= OPPOSITES[dir]; // on ajoute le flag opposé à celui de dir (c'est la direction vers la cellule actuelle)
        //Avec ces deux lignes, on a des flags qui se touchent pour créer un chemin entre deux voisines

        mark(x, y, grid, frontier); // marque la cellule actuelle comme visitée et ajoute à frontier ses voisines non visitées
        displayMaze(grid);  // affiche l’état courant de la génération labyrinthe dans la console, à la fin pour prendre en compte les modifs
        this_thread::sleep_for(chrono::milliseconds(40));    //changer la vitesse d'exécution
    }

    displayMaze(grid);  // affichage final du labyrinthe une fois complètement rempli
    return 0;
}