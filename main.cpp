#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <random>
#include <string>

constexpr int WINDOW_WIDTH = 600;
constexpr  int WINDOW_HEIGHT = 600;

std::random_device rd;
static std::mt19937 gen(rd());

static int randint(const int min, const int max) {
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(gen);
}

class Board {
private:
    static constexpr int squareSize = 30;
    static constexpr int columns =WINDOW_WIDTH / squareSize;
    static constexpr int rows = WINDOW_HEIGHT / squareSize;

    int board[rows][columns] = {0};
    int frontBoard[rows][columns] = {0};


    const int bombCount = 200;
    SDL_Texture *squareTexture = nullptr;
    SDL_Texture *selectedSquareTexture = nullptr;
    SDL_Texture *bombTexture = nullptr;
    SDL_Texture *flagTexture = nullptr;
    SDL_Texture *numbersTexture[9]={nullptr};
    SDL_Texture *victoryScreenTexture = nullptr;
    SDL_Texture *lossScreenTexture = nullptr;

public:
    SDL_Renderer *renderer;

    explicit Board(SDL_Renderer* renderer) : renderer(renderer) {
        SDL_Surface* squareImage = IMG_Load("resources/square.png");
        SDL_Surface* selectedSquareImage = IMG_Load("resources/squareSelected.png");
        SDL_Surface* bombImage = IMG_Load("resources/bomb.png");
        SDL_Surface* flagImage = IMG_Load("resources/flag.png");
        SDL_Surface* victoryScreenImage = IMG_Load("resources/winScreen.png");
        SDL_Surface* lossScreenImage = IMG_Load("resources/lossScreen.png");

        for (int i = 0; i <9; i++) {
            std::string path = "resources/" + std::to_string(i) + ".png";
            SDL_Surface *image = IMG_Load(path.c_str());
            numbersTexture[i]= SDL_CreateTextureFromSurface(renderer, image);
            SDL_DestroySurface(image);
        }

        if (squareImage == nullptr || selectedSquareImage == nullptr) {
            std::cerr<<"Image Error: "<<SDL_GetError()<<'\n';
            return;
        }
        // normal square
        squareTexture = SDL_CreateTextureFromSurface(renderer, squareImage);
        SDL_DestroySurface(squareImage);

        // selected square
        selectedSquareTexture = SDL_CreateTextureFromSurface(renderer, selectedSquareImage);
        SDL_DestroySurface(selectedSquareImage);

        // bomb image
        bombTexture = SDL_CreateTextureFromSurface(renderer, bombImage);
        SDL_DestroySurface(bombImage);

        // flag image
        flagTexture = SDL_CreateTextureFromSurface(renderer, flagImage);
        SDL_DestroySurface(flagImage);

        // victory screen image
        victoryScreenTexture = SDL_CreateTextureFromSurface(renderer, victoryScreenImage);
        SDL_DestroySurface(victoryScreenImage);

        // loss screen image
        lossScreenTexture = SDL_CreateTextureFromSurface(renderer, lossScreenImage);
        SDL_DestroySurface(lossScreenImage);
    }
    ~Board() {
        if (squareTexture != nullptr) SDL_DestroyTexture(squareTexture);
    }

    int win =0;
    int firstMove[2];
    bool isFirstMove = true;

    void render() const {
        if (win==0) {
            for (int row = 0; row<rows; row++) {
                for (int column = 0; column<columns; column++) {
                    SDL_FRect dest = {
                        static_cast<float>(column * squareSize),
                        static_cast<float>(row * squareSize),
                        static_cast<float>(squareSize),
                        static_cast<float>(squareSize)
                    };
                    // Back board
                    if (board[row][column] == -1) SDL_RenderTexture(renderer, bombTexture, nullptr, &dest);

                    for (int image = 0; image<9; image++) {
                        if (board[row][column] == image) SDL_RenderTexture(renderer, numbersTexture[image], nullptr, &dest);
                    }

                    // front board
                    if (frontBoard[row][column]==0) SDL_RenderTexture(renderer, squareTexture, nullptr, &dest);
                    if (frontBoard[row][column]==1) SDL_RenderTexture(renderer, selectedSquareTexture, nullptr, &dest);
                    if (frontBoard[row][column]==2) SDL_RenderTexture(renderer, flagTexture, nullptr, &dest);
                    if (frontBoard[row][column]==-1) continue;
                }
            }
        }
    }

    void deleteZeros(const int row, const int column) {
        if (frontBoard[row][column] == -1) return;
        frontBoard[row][column] = -1;
        if (board[row][column] != -0) return;

        for (int dy = -1; dy<=1; dy++) {
            for (int dx = -1; dx<=1; dx++) {
                const int nx = row + dx;
                const int ny = column + dy;

                if (0<=nx && nx<rows &&
                    0<=ny && ny<columns) {
                    deleteZeros(nx, ny);
                    }
            }
        }
    }

    void drawFrontBoard() {
        for (int row = 0; row<rows; row++) {
            for (int column = 0; column<columns; column++) {
                float mouseX, mouseY;
                SDL_GetMouseState(&mouseX, &mouseY);
                if (static_cast<float>(squareSize*row) < mouseY && mouseY<static_cast<float>(squareSize*(row+1)) &&
                    static_cast<float>(squareSize*column)< mouseX && mouseX < static_cast<float>(squareSize*(column+1)) &&
                    frontBoard[row][column] != -1 &&
                    frontBoard[row][column] != 2) {

                    frontBoard[row][column] = 1;
                    }
                else if (frontBoard[row][column] != 2 && frontBoard[row][column] != -1) {
                    frontBoard[row][column] = 0;
                }
            }
        }
    }

    void checkEvent(const SDL_Event &event) {
        if (event.type != SDL_EVENT_MOUSE_BUTTON_DOWN) return;

        const int column = static_cast<int>(event.button.x) / squareSize;
        const int row = static_cast<int>(event.button.y) / squareSize;

        if (row<0 || row>=rows || column <0 || column>=columns) return;

        if (event.button.button == SDL_BUTTON_LEFT) {
            firstMove[0] = row;
            firstMove[1] = column;
            if (isFirstMove) {
                isFirstMove = false;
                std::cout << "First move " << firstMove[0] << " " << firstMove[1] << std::endl;
                spawnBombs();
                drawBoard();
            }
            if (frontBoard[row][column] == 2 || frontBoard[row][column] == -1) return;
            if (frontBoard[row][column] == -1) {
                win = -1;
                frontBoard[row][column] = -1;

            }
            else deleteZeros(row, column);
        };

        if (event.button.button == SDL_BUTTON_RIGHT) {
            if (frontBoard[row][column] == -1) return;
            if (frontBoard[row][column] == 2) frontBoard[row][column] = 0;
            else frontBoard[row][column] = 2;;
        }

    }

    void spawnBombs() {
        int counter = bombCount;
        while (counter>0) {
            const int bombPosX = randint(0, columns-1);
            const int bombPosY = randint(0, rows-1);
            if (bombPosX == firstMove[1] && bombPosY == firstMove[0] && isFirstMove) {std::cout<<"min";continue;}
            if (board[bombPosX][bombPosY] != - 1) {
                board[bombPosX][bombPosY] = -1;
                counter--;
            } else continue;
        }
    }


    void drawBoard() {
        for (int row = 0; row<rows; row++) {
            for (int column = 0; column<columns; column++) {
                int bombs = 0;

                for (int dy = -1; dy<=1; dy++) {
                    for (int dx = -1; dx<=1; dx++) {
                        if (dx == 0 and dy == 0) continue;
                        int newRow = row+dy;
                        int newColumn = column+dx;

                        if (0<= newRow && newRow <rows &&
                            0<=newColumn && newColumn<columns) {
                            if (board[newRow][newColumn] == -1) {
                                bombs+=1;
                            }
                        }
                    }
                }

                if (board[row][column] != -1) {
                    board[row][column] = bombs;
                }
            }
        }
    }

    void victory() {
        int checkWin = 0;
        constexpr SDL_FRect dest = {.x = 0,.y = 0, .w = static_cast<float>(WINDOW_WIDTH), .h = static_cast<float>(WINDOW_HEIGHT)};
        for (int row = 0; row<rows; row++) {
            for (int column = 0; column<columns; column++) {
                if (frontBoard[row][column] == -1 && board[row][column] == -1) win = -1;
                else if (frontBoard[row][column] == 2) checkWin++;
                else if (frontBoard[row][column] == -1) checkWin++;
                if (checkWin == rows*columns) win = 1;
            }
        }

        if (win == 1) SDL_RenderTexture(renderer, victoryScreenTexture, nullptr, &dest);
        else if (win == -1) SDL_RenderTexture(renderer, lossScreenTexture, nullptr, &dest);
    }
};

class Game {
public:
    const int FPS = 60;
    const int frameDelay = 1000 / FPS;
    bool running = true;
    SDL_Window *window=nullptr;
    SDL_Renderer *renderer=nullptr;
    Board *board =nullptr;
    Game() {
        window = SDL_CreateWindow(
            "Minesweeper",
            WINDOW_WIDTH,
            WINDOW_HEIGHT,
            0
        );

        if (window == nullptr) {
            std::cerr << "Nie udalo sie utworzyc okna SDL: " << SDL_GetError() << '\n';
            renderer = nullptr;
            running = false;
            return;
        }

        renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            std::cerr << "Nie udalo sie utworzyc renderera SDL: " << SDL_GetError() << '\n';
            SDL_DestroyWindow(window);
            window = nullptr;
            running = false;
        }

        board = new Board(renderer);
    }

    ~Game() {
        delete board;
        if (renderer != nullptr) SDL_DestroyRenderer(renderer);
        if (window != nullptr) SDL_DestroyWindow(window);
    }

    bool isValid() const { return window != nullptr && renderer != nullptr; }

    void draw() const {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // std::cout<<board->isFirstMove<< std::endl;
        board->render();
        board->drawFrontBoard();
        board->victory();
    }

    void run() {
        SDL_Event event;
        while (running) {
            const bool *keys = SDL_GetKeyboardState(nullptr);
            Uint64 frameStart = SDL_GetTicks();
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_EVENT_QUIT) {
                    running = false;
                }
                board->checkEvent(event);
            }
            // && board->win !=0
            if (keys[SDL_SCANCODE_R]) board = new Board(renderer);
            draw();
            Uint64 frameTime = SDL_GetTicks() - frameStart;
            if (frameDelay > frameTime) SDL_Delay(frameDelay - frameTime);

            SDL_RenderPresent(renderer);
        }
    }
};

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "Nie udalo sie uruchomic SDL: " << SDL_GetError() << '\n';
        return 1;
    }

    int result = 0;
    {
        Game game;
        if (game.isValid()) game.run();
        else result = 1;
    }

    SDL_Quit();
    return result;
}
