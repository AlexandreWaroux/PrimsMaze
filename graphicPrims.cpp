//Code fait par Alexandre Waroux comme projet personnel en première année d'informatique
//Les sources utilisées sont :
// - un devlog du Prim's Algorithm for Maze en Ruby : https://weblog.jamisbuck.org/2011/1/10/maze-generation-prim-s-algorithm
// - de la documentation et des questions sur les forums pour comprendre comment marche la génération de labyrinthe, les bits masks et les flags

#include <SFML/Graphics.hpp>
#include <iostream>
#include <utility>
#include <vector>
#include <map>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <ctime>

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
et les cellules en contact avec celles-ci sont marquées comme frontières. L’algorithme pioche et explore ces frontières pour étendre le labyrinthe.
*/
void addFrontier(int x, int y, vector<vector<int>>& grid, vector<pair<int, int>>& frontier) {
    // grid est la grille du labyrinthe (matrice 2D)
    // frontier est une liste (vector) qui contient toutes les cellules marquées comme “frontière”
    // "&" veut dire qu’on passe les variables par référence, donc quand on change les valuers dans la fonctions on les modifie en général 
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
                                // a sa place sans changer les autres (ex : 0010 deviendrais 0011)
        frontier.push_back({x, y}); // ajoute la cellule à la liste frontier pour qu'on puisse l'explorer plus tard
    }
}

//Fonction qui initialise une cellule comme faisant partie du labyrinthe et ses voisines directes comme frontières
void mark(int x, int y, vector<vector<int>>& grid, vector<pair<int, int>>& frontier) {
    grid[y][x] |= IN;   // transforme la cellule actuelle en lui donnant le flag 'IN', qui montre qu'elle fait partie du labyrinthe
    addFrontier(x - 1, y, grid, frontier); // prend la cellule à gauche de l'actuelle, rajoute flag FRONTIER et la rajoute dans liste frontier
    addFrontier(x + 1, y, grid, frontier); // prend la cellule à droite de l'actuelle, rajoute flag FRONTIER et la rajoute dans liste frontier
    addFrontier(x, y - 1, grid, frontier); // prend la cellule en haut de l'actuelle, rajoute le flag FRONTIER et la rajoute dans liste frontier
    addFrontier(x, y + 1, grid, frontier); // prend la cellule en bas de l'actuelle, rajoute le flag FRONTIER et la rajoute dans liste frontier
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



//Fonction qui affiche un rendu du labyrinthe en prennant en paramètre notre grille et la fenêtre qui se trouve dans le main
//Chaque cellule (grid[y][x]) contient des bits qui disent où les murs sont ouvert par rapport au Nord, Sud, Est et Ouest
void displayMaze(const vector<vector<int>>& grid, sf::RenderWindow& window) {
    int height = grid.size();   // hauteur de la grille
    int width = grid[0].size(); // largeur de la grille

    //Variable pour la taille des cellules qui divise les dimensions de l'écran par le nombre de cellules en hauteur et en largeur
    //std::min retourne la plus petite des valeurs entre la première et la deuxième ligne pour que 'cellSize' n'ait qu'une valeur (sinon erreur)
    float cellSize = std::min(
        window.getSize().x / (float)width,
        window.getSize().y / (float)height
    );

    //Variables pour calculer la distance par rapport à x et à y pour arriver au centre de l'écran
    float offsetX = (window.getSize().x - width * cellSize) / 2.f;
    float offsetY = (window.getSize().y - height * cellSize) / 2.f;

    float wallThickness = 5.0f; // épaisseur des murs du labyrinthe

    sf::RectangleShape wall;    // déclaration d'un rectangle (sans dimensions pour l'instant) qui s'appelle 'wall'
    wall.setFillColor(sf::Color(2, 2, 2));  // couleur des murs

    sf::RectangleShape cell(sf::Vector2f(cellSize, cellSize));  // déclaration d'un rectangle 'cell' qui a pour taille 'cellSize' * 'cellSize'

    window.clear(sf::Color(2, 2, 2));   // couleur du fond de l'écran

    //Parcourt chaque ligne du labyrinthe pour afficher les cellules à l’écran
    for (int y = 0; y < height; ++y) {

        //Pour chaque cellule dans la ligne on regarde son contenu pour voir comment l'afficher
        for (int x = 0; x < width; ++x) {

            int cellValue = grid[y][x];  // la cellule actuelle est stocké dans 'cellValue'

            //Si la cellule à le flag IN elle est visité
            if (cellValue & IN)
                cell.setFillColor(sf::Color(240, 116, 92)); // on lui attribut donc une couleur de cellule visitée

            //Sinon si elle a le flag FRONTIER c’est une cellule frontière
            else if (cellValue & FRONTIER)
                cell.setFillColor(sf::Color(204, 18, 66));  // on lui attribut donc une couleur de cellule frontière

            //Sinon elle est forcément vide ou non-visitée 
            else
                cell.setFillColor(sf::Color(9, 30, 68));    // on lui attribut donc une couleur de cellule pas encore visitée

            //Une fois la couleur décidée, on place la cellule aux coordonnées correspondantes en tenant compte du centrage
            cell.setPosition(offsetX + x * cellSize, offsetY + y * cellSize);
            window.draw(cell);  // afficher la cellule dans la fenêtre


            //Pour l'affichage des murs on affiche en priorité ceux en haut et à gauche des cellules car ça permet de ne pas cheuvaucher 
            //plusieurs murs en mettant par exemple un mur au nord d'une cellule, puis un autre mur au sud de la cellule juste au dessus
            //Si la cellule n'a pas de flag NORTH (donc pas d'ouverture possible en haut) on dessine un mur à cet endroit
            if (!(cellValue & NORTH)) {
                //Pour la taille, en longueur on a la taille d'une cellule + wallThickness, et wallThickness en largeur
                wall.setSize(sf::Vector2f(cellSize + wallThickness, wallThickness));
                //Ici on place le mur au-dessus de la cellule, donc : 
                //En x : le bord gauche de la cellule, moins la moitié de l’épaisseur du mur (pour centrer).
                //En y : pareil, mais en haut.
                wall.setPosition(offsetX + x * cellSize - wallThickness / 2.f, offsetY + y * cellSize - wallThickness / 2.f);
                window.draw(wall);  // on affiche le mur
            }

            //Si la cellule n'a pas de flag WEST (donc pas d'ouverture possible à gauche) on dessine un mur à cet endroit
            if (!(cellValue & WEST)) {
                //Pour la taille, en longueur on a wallThickness, et la taille d'une cellule + wallThickness en largeur
                wall.setSize(sf::Vector2f(wallThickness, cellSize + wallThickness));
                //Ici on place le mur à gauche de la cellule, donc : 
                //En x : le bord gauche de la cellule, moins la moitié de l’épaisseur du mur (pour centrer).
                //En y : pareil, mais en haut.
                wall.setPosition(offsetX + x * cellSize - wallThickness / 2.f, offsetY + y * cellSize - wallThickness / 2.f);
                window.draw(wall);  // on affiche le mur
            }

            //Ici le code affiche un mur seulement si on est à la dernière ligne pour ne pas mettre des murs sur des cellules qui en ont déjà
            //Si la cellule n'a pas de flag SOUTH (donc pas d'ouverture possible en bas) on dessine un mur à cet endroit
            if (y == height - 1 && !(cellValue & SOUTH)) {
                //Pour la taille, en longueur on a la taille d'une cellule + wallThickness, et wallThickness en largeur
                wall.setSize(sf::Vector2f(cellSize + wallThickness, wallThickness));
                //Identique aux autres calculs sauf qu'on place le mur juste sous la cellule, d’où le (y + 1) dans le calcul
                wall.setPosition(offsetX + x * cellSize - wallThickness / 2.f, offsetY + (y + 1) * cellSize - wallThickness / 2.f);
                window.draw(wall);  // on affiche le mur
            }

            //Ici le code affiche un mur seulement si on est à la dernière colonne pour ne pas mettre des murs sur des cellules qui en ont déjà
            //Si la cellule n'a pas de flag EAST (donc pas d'ouverture possible à l'est) on dessine un mur à cet endroit
            if (x == width - 1 && !(cellValue & EAST)) {
                //Pour la taille, en longueur on a wallThickness, et la taille d'une cellule + wallThickness en largeur
                wall.setSize(sf::Vector2f(wallThickness, cellSize + wallThickness));
                //Identique aux autres calculs sauf qu'on place le mur juste à droite de la cellule, d’où le (x + 1) dans le calcul
                wall.setPosition(offsetX + (x + 1) * cellSize - wallThickness / 2.f, offsetY + y * cellSize - wallThickness / 2.f);
                window.draw(wall);  // on affiche le mur
            }
        }
    }
}


//Fonction principale qui exécute le programme
int main(int argc, char* argv[]) {
    sf::RenderWindow window(sf::VideoMode(2560, 1800), "Labyrinthe Prim");  // créer une fenêtre de la résolution souhaitée avec un nom
    window.setVerticalSyncEnabled(true);    // activer la syncro verticale

    //Choix du nombre de cellules dans le labyrinthe avec les arguments données dans la console après le nom de l'éxécutable
    //Quand on lance le programme dans la console, les deux arguments qui suivent sont récupérés dans les variables longueur et largeur, 
    //et par défaut si on ne met rien c'est 20 de longueur, et la longueur pour la largeur (20, un carré)
    int width = (argc > 1) ? atoi(argv[1]) : 20;        // argc[1] sera le premier argument, la longueur, et atoi convertit la chaine en int
    int height = (argc > 2) ? atoi(argv[2]) : width;    // argc[2] sera le deuxième, la largeur
    unsigned int seed = (argc > 3) ? atoi(argv[3]) : time(nullptr); // argc[3] sera le troisième, la "seed", clé de génération aléatoire
    srand(seed);    // si aucune seed est donnée une génère une seed aléatoire avec srand


    //Initialiser la (fameuse) grille
    vector<vector<int>> grid(height, vector<int>(width, 0));    // matrice du labyrinthe, pleine de 0 (murs) de base
    vector<pair<int,int>> frontier;                             // liste des coordonnées des frontières en pair (x, y)

    //Point de départ
    //Commencer avec une cellule au milieu grâce a 'mark', qui marque la cellule comme creusée et ajoute ses voisines vides dans 'frontier'
    mark(width / 2, height / 2, grid, frontier); // apparaître au milieu de l'écran

    //mark(rand() % width, rand() % height, grid, frontier); // pour apparaître au hasard


    bool generationDone = false;    // variable qui nous dira si la génération du labyrinthe est en cours ou terminée
    sf::Clock clock;    // initialisation d'une horloge pour la génération en temps réel
    const int delayMs = 1; // vitesse de génération (plus c'est haut plus c'est long entre deux étapes)

    //Tant que la fenêtre est ouverte (arrête quand on la ferme donc)
    while (window.isOpen()) {
        //Vérifier si on ferme la fenêtre
        sf::Event event;
        while (window.pollEvent(event))
            if (event.type == sf::Event::Closed)
                window.close(); // fonction pour fermer

        //Si la génération n'est pas finie et que le temps écoulé après la création d'une cellule est plus depasse le 'delayMS'
        if (!generationDone && clock.getElapsedTime().asMilliseconds() > delayMs) {
            clock.restart();    // on commence par redémarrer l'horloge

            //Ensuite, si la liste des frontières n'est pas vide (qu'il reste alors des frontières à visiter)
            if (!frontier.empty()) {

                int idx = rand() % frontier.size(); // on prend l'indice d’une cellule choisie au hasard dans la liste des frontières
                //Le type 'auto' fait deviné le type au compilateur, et comme 'frontier' est une pair<int, int>, il déduit que x y sont des int
                auto [x, y] = frontier[idx];    // destructuring qui crée les variables x et y qui contiennent les valeurs de cette cellule
                frontier.erase(frontier.begin() + idx); // on enlève la cellule de la liste des frontières pour ne plus la re-traité
                        
                auto n = neighbors(x, y, grid); // n est automatiquement un vecteur qui a les coordonnées des voisines déjà visitées de la cellule
                if (n.empty()) continue;    // si ce 'n' est vide on passe directement à la prochaine itération de while avec 'continue' (sécurité)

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

            //S'il n'y a plus de frontières dans le labyrinthe
            } else {
                generationDone = true;  // ça signifie que la géneration est finie et cela arrête la boucle
            }
        }

        displayMaze(grid, window);  // affichage final du labyrinthe une fois complètement rempli
        window.display();           // puis affichage sur l'écran
    }

    return 0;
}