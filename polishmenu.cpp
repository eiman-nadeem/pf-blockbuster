#include <SFML/Graphics.hpp>
#include <optional>
#include <cstdlib>
#include <ctime>
#include <cstdio>      // FEATURE 8: for std::remove (deleting the save file)
#include <fstream>
#include <iostream>
#include <string>

const unsigned WINDOW_WIDTH = 600;
const unsigned WINDOW_HEIGHT = 700;
const float HUD_HEIGHT = 50.f;

const float PADDLE_WIDTH = 100.f;
const float PADDLE_HEIGHT = 14.f;
const float PADDLE_START_X = 250.f;
const float PADDLE_Y = 650.f;
const float PADDLE_SPEED = 8.f;

const float BALL_RADIUS = 6.f;
const float BALL_SIZE = 12.f;          

const int   BRICK_ROWS = 8;
const int   BRICK_COLS = 10;
const float BRICK_W = 60.f;
const float BRICK_H = 25.f;
const float BRICKS_START_Y = 100.f;

// state
float paddleX = PADDLE_START_X;
float ballX = 0.f, ballY = 0.f;
float ballDX = 0.f, ballDY = 0.f;
bool  ballLaunched = false;

int bricks[BRICK_ROWS][BRICK_COLS];

bool loadLevel(const std::string& fileName)
{
    std::ifstream fin(fileName);
    if (!fin)
        return false;

    int rows, cols;
    fin >> rows >> cols;
    if (rows != BRICK_ROWS || cols != BRICK_COLS)
        return false;

    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            fin >> bricks[r][c];

    return !fin.fail();
}

// ball on paddle again
void resetBall()
{
    ballLaunched = false;
    ballX = paddleX + 44.f;
    ballY = 638.f;
}

void launchBall()
{
    ballDX = (std::rand() % 2 == 0) ? 3.f : -3.f;
    ballDY = -5.f;
    ballLaunched = true;
}

// =====================================================================
//  FEATURE 7 (menu + game states)  and  FEATURE 8 (save + continue)
// =====================================================================

// The game is always in exactly ONE of these states.
enum GameState { MENU, PLAYING, PAUSED, GAME_OVER, WON };
GameState gameState = MENU;

// Menu variables
const int MENU_OPTIONS = 3;       // New Game, Continue, Exit
int  menuChoice = 0;              // which option is highlighted
bool showNoSave = false;          // show "No saved game" message
bool showSaved = false;           // show "Game saved!" on the pause screen

sf::Font font;                    // loaded once in main()

// Score and lives.
// NOTE: if the teammate doing features 5-6 has already declared these two,
// DELETE these two lines here (keep hers) so they are not declared twice.
int score = 0;
int lives = 3;

const std::string SAVE_FILE = "save.txt";

bool saveExists()
{
    std::ifstream fin(SAVE_FILE);
    return fin.good();
}

// Write everything needed to continue later into save.txt
void saveGame()
{
    std::ofstream fout(SAVE_FILE);
    if (!fout)
        return;

    fout << score << " " << lives << "\n";
    fout << paddleX << " " << ballX << " " << ballY << " "
        << ballDX << " " << ballDY << " " << ballLaunched << "\n";

    for (int r = 0; r < BRICK_ROWS; r++)
    {
        for (int c = 0; c < BRICK_COLS; c++)
            fout << bricks[r][c] << " ";
        fout << "\n";
    }
}

// Read save.txt back. Returns false if there is no save or it is damaged.
bool loadSavedGame()
{
    std::ifstream fin(SAVE_FILE);
    if (!fin)
        return false;

    int s, l, launched;
    float px, bx, by, dx, dy;
    int temp[BRICK_ROWS][BRICK_COLS];

    fin >> s >> l >> px >> bx >> by >> dx >> dy >> launched;
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            fin >> temp[r][c];

    if (fin.fail())
        return false;               // file was incomplete, change nothing

    // everything was read correctly, now copy into the game
    score = s;
    lives = l;
    paddleX = px;
    ballX = bx;
    ballY = by;
    ballDX = dx;
    ballDY = dy;
    ballLaunched = (launched == 1);
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            bricks[r][c] = temp[r][c];

    return true;
}

// After a finished game there must be nothing to continue
void deleteSave()
{
    std::remove(SAVE_FILE.c_str());
}

// Fresh game: reload bricks, reset score, lives, paddle and ball
void startNewGame()
{
    loadLevel("level.txt");
    score = 0;
    lives = 3;
    paddleX = PADDLE_START_X;
    resetBall();
    gameState = PLAYING;
}

// One key was pressed. What it does depends on the current state.
void handleKeyPress(sf::RenderWindow& window, sf::Keyboard::Key key)
{
    if (gameState == MENU)
    {
        if (key == sf::Keyboard::Key::Up)
        {
            menuChoice = (menuChoice + MENU_OPTIONS - 1) % MENU_OPTIONS;
            showNoSave = false;
        }
        else if (key == sf::Keyboard::Key::Down)
        {
            menuChoice = (menuChoice + 1) % MENU_OPTIONS;
            showNoSave = false;
        }
        else if (key == sf::Keyboard::Key::Enter)
        {
            if (menuChoice == 0)                 // New Game
            {
                showNoSave = false;
                startNewGame();
            }
            else if (menuChoice == 1)            // Continue
            {
                if (loadSavedGame())
                {
                    showNoSave = false;
                    gameState = PLAYING;
                }
                else
                    showNoSave = true;
            }
            else                                 // Exit
                window.close();
        }
    }
    else if (gameState == PLAYING)
    {
        if (key == sf::Keyboard::Key::Escape)
        {
            showSaved = false;
            gameState = PAUSED;
        }
    }
    else if (gameState == PAUSED)
    {
        if (key == sf::Keyboard::Key::Escape)
            gameState = PLAYING;                 // resume
        else if (key == sf::Keyboard::Key::S)
        {
            saveGame();
            showSaved = true;
        }
        else if (key == sf::Keyboard::Key::M)
        {
            menuChoice = 0;
            showNoSave = false;
            gameState = MENU;
        }
    }
    else    // GAME_OVER or WON
    {
        if (key == sf::Keyboard::Key::Enter)
        {
            deleteSave();
            menuChoice = 0;
            showNoSave = false;
            gameState = MENU;
        }
    }
}

// =====================================================================

void handleInput(sf::RenderWindow& window)//input
{
    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            // closing the window in the middle of a game saves it automatically
            if (gameState == PLAYING || gameState == PAUSED)
                saveGame();
            window.close();
        }

        // FEATURE 7: single key presses (menu, pause, etc.)
        if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            handleKeyPress(window, key->code);
    }

    // paddle and ball keys only work while actually playing
    if (gameState != PLAYING)
        return;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
        paddleX -= PADDLE_SPEED;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
        paddleX += PADDLE_SPEED;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && !ballLaunched)
        launchBall();
}

void updateGame()
{
    // Paddle inside the window
    if (paddleX < 0.f)
        paddleX = 0.f;
    if (paddleX > WINDOW_WIDTH - PADDLE_WIDTH)
        paddleX = WINDOW_WIDTH - PADDLE_WIDTH;

    // Before launch
    if (!ballLaunched)
    {
        resetBall();
        return;
    }

    //undo and reverse it will move in x-direction
    ballX += ballDX;
    if (ballX < 0.f || ballX + BALL_SIZE > WINDOW_WIDTH)
    {
        ballX -= ballDX;
        ballDX = -ballDX;
    }

    // undo and reverse it will move in y-direction
    ballY += ballDY;
    if (ballY < HUD_HEIGHT)
    {
        ballY -= ballDY;
        ballDY = -ballDY;
    }

    // Paddle
    if (ballDY > 0.f &&
        ballX < paddleX + PADDLE_WIDTH && paddleX < ballX + BALL_SIZE &&
        ballY < PADDLE_Y + PADDLE_HEIGHT && PADDLE_Y < ballY + BALL_SIZE)
    {
        ballY = 638.f;          // just on top of the paddle
        ballDY = -5.f;

        // 4 equal parts
        float dxByPart[4] = { -6.f, -3.f, 3.f, 6.f };
        int part = (int)((ballX + BALL_RADIUS - paddleX) * 4.f / PADDLE_WIDTH);
        if (part < 0)
            part = 0;
        if (part > 3)
            part = 3;
        ballDX = dxByPart[part];
    }

    //  ball lost
    if (ballY > WINDOW_HEIGHT)
        resetBall();
}

// graphics wil start form here
void drawBricks(sf::RenderWindow& window)
{
    for (int r = 0; r < BRICK_ROWS; r++)
    {
        for (int c = 0; c < BRICK_COLS; c++)
        {
            int hits = bricks[r][c];
            if (hits == 0)
                continue;                            // no brick here

            sf::RectangleShape brick({ BRICK_W - 2.f, BRICK_H - 2.f });   // small gap
            brick.setPosition({ c * BRICK_W, BRICKS_START_Y + r * BRICK_H });

            if (hits == 1)
                brick.setFillColor(sf::Color::Green);
            else if (hits == 2)
                brick.setFillColor(sf::Color::Yellow);
            else
                brick.setFillColor(sf::Color::Red);

            window.draw(brick);
        }
    }
}

// NOTE: window.clear() and window.display() were moved out of this function
// into drawScreen() below, so menus/overlays can be drawn on top.
void drawGame(sf::RenderWindow& window)
{
    sf::RectangleShape hud({ (float)WINDOW_WIDTH, HUD_HEIGHT });
    hud.setFillColor(sf::Color(40, 40, 40));
    window.draw(hud);

    drawBricks(window);

    sf::RectangleShape paddle({ PADDLE_WIDTH, PADDLE_HEIGHT });
    paddle.setPosition({ paddleX, PADDLE_Y });
    paddle.setFillColor(sf::Color::Cyan);
    window.draw(paddle);

    sf::CircleShape ball(BALL_RADIUS);
    ball.setPosition({ ballX, ballY });
    ball.setFillColor(sf::Color::White);
    window.draw(ball);
}

// =====================================================================
//  FEATURE 7: drawing the menu, pause screen and end screens
// =====================================================================

// Draw one line of text in the middle of the window, at height y
void drawTextCentered(sf::RenderWindow& window, const std::string& str,
    float y, unsigned size, sf::Color color)
{
    sf::Text text(font, str, size);
    text.setFillColor(color);
    sf::FloatRect box = text.getLocalBounds();
    text.setPosition({ ((float)WINDOW_WIDTH - box.size.x) / 2.f, y });
    window.draw(text);
}

void drawMenu(sf::RenderWindow& window)
{
    drawTextCentered(window, "BLOCK BUSTER", 140.f, 54, sf::Color::Cyan);

    std::string names[MENU_OPTIONS] = { "New Game", "Continue", "Exit" };

    for (int i = 0; i < MENU_OPTIONS; i++)
    {
        float y = 280.f + i * 70.f;

        if (i == menuChoice)
            drawTextCentered(window, names[i], y, 38, sf::Color::Yellow);
        else if (i == 1 && !saveExists())
            drawTextCentered(window, names[i], y, 30, sf::Color(90, 90, 90));  // greyed out
        else
            drawTextCentered(window, names[i], y, 30, sf::Color::White);
    }

    if (showNoSave)
        drawTextCentered(window, "No saved game found", 520.f, 22, sf::Color::Red);

    drawTextCentered(window, "Up / Down = move     Enter = select", 640.f, 18,
        sf::Color(170, 170, 170));
}

void drawPauseScreen(sf::RenderWindow& window)
{
    // dark see-through layer over the game
    sf::RectangleShape shade({ (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT });
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(shade);

    drawTextCentered(window, "PAUSED", 220.f, 50, sf::Color::Yellow);
    drawTextCentered(window, "Esc  -  resume", 320.f, 24, sf::Color::White);
    drawTextCentered(window, "S  -  save game", 360.f, 24, sf::Color::White);
    drawTextCentered(window, "M  -  main menu", 400.f, 24, sf::Color::White);

    if (showSaved)
        drawTextCentered(window, "Game saved!", 470.f, 26, sf::Color::Green);
}

void drawEndScreen(sf::RenderWindow& window)
{
    sf::RectangleShape shade({ (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT });
    shade.setFillColor(sf::Color(0, 0, 0, 200));
    window.draw(shade);

    if (gameState == WON)
        drawTextCentered(window, "YOU WIN!", 230.f, 56, sf::Color::Green);
    else
        drawTextCentered(window, "GAME OVER", 230.f, 56, sf::Color::Red);

    drawTextCentered(window, "Score: " + std::to_string(score), 330.f, 30, sf::Color::White);
    drawTextCentered(window, "Press Enter for the menu", 420.f, 22, sf::Color::Yellow);
}

// Decides what to draw for the current state
void drawScreen(sf::RenderWindow& window)
{
    window.clear(sf::Color::Black);

    if (gameState == MENU)
    {
        drawMenu(window);
    }
    else
    {
        drawGame(window);                   // the game is visible behind everything else

        if (gameState == PAUSED)
            drawPauseScreen(window);
        else if (gameState == GAME_OVER || gameState == WON)
            drawEndScreen(window);
    }

    window.display();
}

int main()
{
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    if (!loadLevel("level.txt"))
    {
        std::cout << "Error: could not load level.txt. "
            << "Make sure it is in the project folder and has an 8 10 header." << std::endl;
        return 1;
    }

    // FEATURE 7: font for the menu text (arial.ttf is in the project folder)
    if (!font.openFromFile("arial.ttf"))
    {
        std::cout << "Error: could not load arial.ttf. "
            << "Make sure it is in the project folder." << std::endl;
        return 1;
    }

    sf::RenderWindow window(sf::VideoMode({ WINDOW_WIDTH, WINDOW_HEIGHT }), "Block Buster");
    window.setFramerateLimit(60);

    resetBall();

    while (window.isOpen())
    {
        handleInput(window);

        if (gameState == PLAYING)       // the ball only moves while playing
            updateGame();

        drawScreen(window);
    }

    return 0;
}
