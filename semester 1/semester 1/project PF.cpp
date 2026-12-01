#include <SFML/Graphics.hpp>
#include <optional>
#include <cstdlib>
#include <ctime>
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
int lives = 3;
bool gameOver = false;
sf::Font font;
// state
float paddleX = PADDLE_START_X;
float ballX = 0.f, ballY = 0.f;
float ballDX = 0.f, ballDY = 0.f;
bool  ballLaunched = false;
int score = 0;
bool gameWon = false;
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
bool allBricksCleared()
{
    for (int r = 0; r < BRICK_ROWS; r++)
        for (int c = 0; c < BRICK_COLS; c++)
            if (bricks[r][c] > 0)
                return false;
    return true;
}
void checkBrickCollision()
{
    for (int r = 0; r < BRICK_ROWS; r++)
    {
        for (int c = 0; c < BRICK_COLS; c++)
        {
            if (bricks[r][c] <= 0)
                continue;

            float bx = c * BRICK_W;
            float by = BRICKS_START_Y + r * BRICK_H;

            bool hit = ballX < bx + BRICK_W && ballX + BALL_SIZE > bx && ballY < by + BRICK_H && ballY + BALL_SIZE > by;
            if (!hit)
                continue;

            float fromLeft = ballX + BALL_SIZE - bx;
            float fromRight = bx + BRICK_W - ballX;
            float fromTop = ballY + BALL_SIZE - by;
            float fromBottom = by + BRICK_H - ballY;

            float overlapX = (fromLeft < fromRight) ? fromLeft : fromRight;
            float overlapY = (fromTop < fromBottom) ? fromTop : fromBottom;

            if (overlapX < overlapY)
                ballDX = -ballDX;
            else
                ballDY = -ballDY;

            bricks[r][c]--;
            score += 10;
            if (allBricksCleared())
                gameWon = true;
            return;
        }
    }
}
void handleInput(sf::RenderWindow& window)//input
{
    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            window.close();
    }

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

    if (gameWon || gameOver)
        return;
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
    if (ballDY > 0.f && ballX < paddleX + PADDLE_WIDTH && paddleX < ballX + BALL_SIZE && ballY < PADDLE_Y + PADDLE_HEIGHT && PADDLE_Y < ballY + BALL_SIZE)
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
    checkBrickCollision();
    //  ball lost
    if (ballY > WINDOW_HEIGHT)
    {
        lives--;
        if (lives <= 0)
            gameOver = true;
        resetBall();
    }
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

            sf::RectangleShape brick({ BRICK_W - 2.f, BRICK_H - 2.f });  // small gap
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

void drawGame(sf::RenderWindow& window)
{
    window.clear(sf::Color::Black);

    sf::RectangleShape hud({ (float)WINDOW_WIDTH, HUD_HEIGHT });
    hud.setFillColor(sf::Color(40, 40, 40));
    window.draw(hud);
    sf::Text scoreText(font, "Score: " + std::to_string(score), 22);
    scoreText.setPosition({ 10.f, 12.f });
    window.draw(scoreText);

    sf::Text livesText(font, "Lives: " + std::to_string(lives), 22);
    livesText.setPosition({ (float)WINDOW_WIDTH - 120.f, 12.f });
    window.draw(livesText);
    drawBricks(window);

    sf::RectangleShape paddle({ PADDLE_WIDTH, PADDLE_HEIGHT });
    paddle.setPosition({ paddleX, PADDLE_Y });
    paddle.setFillColor(sf::Color::Cyan);
    window.draw(paddle);

    sf::CircleShape ball(BALL_RADIUS);
    ball.setPosition({ ballX, ballY });
    ball.setFillColor(sf::Color::White);
    window.draw(ball);
    if (gameWon || gameOver)
    {
        sf::Text msg(font, gameWon ? "YOU WIN!" : "GAME OVER", 48);
        msg.setFillColor(gameWon ? sf::Color::Green : sf::Color::Red);
        msg.setPosition({ 150.f, 320.f });
        window.draw(msg);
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
    if (!font.openFromFile("arial.ttf"))
    {
        std::cout << "Error: could not load arial.ttf" << std::endl;
        return 1;
    }
        sf::RenderWindow window(sf::VideoMode({ WINDOW_WIDTH, WINDOW_HEIGHT }), "Block Buster");
        window.setFramerateLimit(60);

        resetBall();

        while (window.isOpen())
        {
            handleInput(window);
            updateGame();
            drawGame(window);
        }

        return 0;
    }
