#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <map>
#include <optional>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include <iomanip>
#include <sstream>

// --- CONFIGURATION ---
const float TILE_SIZE = 100.0f;
const int BOARD_WIDTH = 800;
const int UI_WIDTH = 300;
const float TIME_LIMIT = 600.0f; // 10 Minutes

enum Piece
{
    EMPTY = 0,
    W_PAWN = 1,
    W_KNIGHT = 2,
    W_BISHOP = 3,
    W_ROOK = 4,
    W_QUEEN = 5,
    W_KING = 6,
    B_PAWN = -1,
    B_KNIGHT = -2,
    B_BISHOP = -3,
    B_ROOK = -4,
    B_QUEEN = -5,
    B_KING = -6
};

// --- GLOBALS ---
int board[64];
std::map<int, sf::Texture> textures;
sf::Font font;
bool fontLoaded = false;

// Game State
bool isWhiteTurn = true;
bool isGameOver = false;
std::string statusMessage = "Your Turn";
std::string endMessage = "";

// Timers
float whiteTime = TIME_LIMIT;
float blackTime = TIME_LIMIT;

// Castling Flags (MUST BE DEFINED HERE)
bool wKingMoved = false;
bool bKingMoved = false;
bool wRookLMoved = false; // A1
bool wRookRMoved = false; // H1
bool bRookLMoved = false; // A8
bool bRookRMoved = false; // H8

// Highlights
int checkSquare = -1;
int lastMoveStart = -1;
int lastMoveEnd = -1;

// --- EVALUATION TABLES ---
int pawnTable[64] = {0, 0, 0, 0, 0, 0, 0, 0, 50, 50, 50, 50, 50, 50, 50, 50, 10, 10, 20, 30, 30, 20, 10, 10, 5, 5, 10, 25, 25, 10, 5, 5, 0, 0, 0, 20, 20, 0, 0, 0, 5, -5, -10, 0, 0, -10, -5, 5, 5, 10, 10, -20, -20, 10, 10, 5, 0, 0, 0, 0, 0, 0, 0, 0};
int knightTable[64] = {-50, -40, -30, -30, -30, -30, -40, -50, -40, -20, 0, 0, 0, 0, -20, -40, -30, 0, 10, 15, 15, 10, 0, -30, -30, 5, 15, 20, 20, 15, 5, -30, -30, 0, 15, 20, 20, 15, 0, -30, -30, 5, 10, 15, 15, 10, 5, -30, -40, -20, 0, 5, 5, 0, -20, -40, -50, -40, -30, -30, -30, -30, -40, -50};

// --- HELPER FUNCTIONS ---
void initBoard()
{
    int startPos[64] = {
        B_ROOK, B_KNIGHT, B_BISHOP, B_QUEEN, B_KING, B_BISHOP, B_KNIGHT, B_ROOK,
        B_PAWN, B_PAWN, B_PAWN, B_PAWN, B_PAWN, B_PAWN, B_PAWN, B_PAWN,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        W_PAWN, W_PAWN, W_PAWN, W_PAWN, W_PAWN, W_PAWN, W_PAWN, W_PAWN,
        W_ROOK, W_KNIGHT, W_BISHOP, W_QUEEN, W_KING, W_BISHOP, W_KNIGHT, W_ROOK};
    for (int i = 0; i < 64; ++i)
        board[i] = startPos[i];

    // Reset flags
    wKingMoved = false;
    wRookLMoved = false;
    wRookRMoved = false;
    bKingMoved = false;
    bRookLMoved = false;
    bRookRMoved = false;
}

void loadAssets()
{
    textures[W_PAWN].loadFromFile("images/w_pawn.png");
    textures[W_ROOK].loadFromFile("images/w_rook.png");
    textures[W_KNIGHT].loadFromFile("images/w_knight.png");
    textures[W_BISHOP].loadFromFile("images/w_bishop.png");
    textures[W_QUEEN].loadFromFile("images/w_queen.png");
    textures[W_KING].loadFromFile("images/w_king.png");
    textures[B_PAWN].loadFromFile("images/b_pawn.png");
    textures[B_ROOK].loadFromFile("images/b_rook.png");
    textures[B_KNIGHT].loadFromFile("images/b_knight.png");
    textures[B_BISHOP].loadFromFile("images/b_bishop.png");
    textures[B_QUEEN].loadFromFile("images/b_queen.png");
    textures[B_KING].loadFromFile("images/b_king.png");

    if (font.openFromFile("C:/Windows/Fonts/arial.ttf"))
        fontLoaded = true;
    else if (font.openFromFile("arial.ttf"))
        fontLoaded = true;
    else
        fontLoaded = false;
}

int getSquare(int x, int y)
{
    if (x >= BOARD_WIDTH)
        return -1;
    int col = x / TILE_SIZE;
    int row = y / TILE_SIZE;
    if (col < 0 || col > 7 || row < 0 || row > 7)
        return -1;
    return row * 8 + col;
}

bool isSameTeam(int p1, int p2)
{
    if (p1 == 0 || p2 == 0)
        return false;
    return (p1 > 0 && p2 > 0) || (p1 < 0 && p2 < 0);
}

// --- LOGIC ---

// CASTLING CHECK
bool canCastle(int side)
{
    if (wKingMoved)
        return false;
    if (side == 1)
    { // King Side
        if (wRookRMoved)
            return false;
        if (board[5] == EMPTY && board[6] == EMPTY)
            return true;
    }
    else
    { // Queen Side
        if (wRookLMoved)
            return false;
        if (board[1] == EMPTY && board[2] == EMPTY && board[3] == EMPTY)
            return true;
    }
    return false;
}

bool isPseudoLegal(int start, int end, int piece, int targetPiece)
{
    if (isSameTeam(piece, targetPiece))
        return false;
    int type = std::abs(piece);
    int startX = start % 8, startY = start / 8;
    int endX = end % 8, endY = end / 8;
    int dx = std::abs(endX - startX), dy = std::abs(endY - startY);
    int dir = (piece > 0) ? -1 : 1;

    if (type == W_PAWN)
    {
        if (startX == endX && targetPiece == EMPTY)
        {
            if (endY - startY == dir)
                return true;
            if (startY == ((piece > 0) ? 6 : 1) && endY - startY == 2 * dir && board[startY * 8 + 8 * dir + startX] == EMPTY)
                return true;
        }
        if (dx == 1 && endY - startY == dir && targetPiece != EMPTY)
            return true;
        return false;
    }
    if (type == W_KNIGHT)
        return (dx == 1 && dy == 2) || (dx == 2 && dy == 1);

    // KING LOGIC + CASTLING
    if (type == W_KING)
    {
        if (dx <= 1 && dy <= 1)
            return true;
        if (start == 4 && dy == 0)
        { // Only if moving horizontally
            if (end == 6 && canCastle(1))
                return true; // G1
            if (end == 2 && canCastle(0))
                return true; // C1
        }
        return false;
    }

    if (type == W_ROOK && (dx != 0 && dy != 0))
        return false;
    if (type == W_BISHOP && (dx != dy))
        return false;
    if (type == W_QUEEN && (dx != 0 && dy != 0) && (dx != dy))
        return false;

    int stepX = (dx == 0) ? 0 : (endX > startX ? 1 : -1);
    int stepY = (dy == 0) ? 0 : (endY > startY ? 1 : -1);
    int currX = startX + stepX, currY = startY + stepY;
    while (currX != endX || currY != endY)
    {
        if (board[currY * 8 + currX] != EMPTY)
            return false;
        currX += stepX;
        currY += stepY;
    }
    return true;
}

bool isSquareAttacked(int square, int attackerSide)
{
    for (int i = 0; i < 64; i++)
    {
        int p = board[i];
        if (p == 0)
            continue;
        if ((attackerSide == 1 && p > 0) || (attackerSide == -1 && p < 0))
        {
            if (isPseudoLegal(i, square, p, board[square]))
                return true;
        }
    }
    return false;
}

bool isStrictlyLegal(int start, int end)
{
    int piece = board[start];
    int target = board[end];
    board[end] = piece;
    board[start] = EMPTY;

    int myKingVal = (piece > 0) ? W_KING : B_KING;
    int kingPos = -1;
    for (int i = 0; i < 64; i++)
        if (board[i] == myKingVal)
        {
            kingPos = i;
            break;
        }

    bool kingSafe = true;
    if (kingPos != -1 && isSquareAttacked(kingPos, (piece > 0) ? -1 : 1))
        kingSafe = false;

    board[start] = piece;
    board[end] = target;
    return kingSafe;
}

bool hasAnyMoves(int side)
{
    for (int start = 0; start < 64; start++)
    {
        int p = board[start];
        if (p == 0)
            continue;
        if ((side == 1 && p > 0) || (side == -1 && p < 0))
        {
            for (int end = 0; end < 64; end++)
            {
                if (isPseudoLegal(start, end, p, board[end]) && isStrictlyLegal(start, end))
                    return true;
            }
        }
    }
    return false;
}

// --- AI ---
int getPieceValue(int p)
{
    int t = std::abs(p);
    if (t == 1)
        return 10;
    if (t == 2)
        return 30;
    if (t == 3)
        return 30;
    if (t == 4)
        return 50;
    if (t == 5)
        return 90;
    if (t == 6)
        return 900;
    return 0;
}

int evaluateBoard()
{
    int score = 0;
    for (int i = 0; i < 64; ++i)
    {
        if (board[i] == 0)
            continue;
        int p = board[i];
        int val = getPieceValue(p);
        int idx = (p > 0) ? i : (63 - i);
        int pos = 0;
        if (std::abs(p) == 1)
            pos = pawnTable[idx];
        if (std::abs(p) == 2)
            pos = knightTable[idx];
        if (p > 0)
            score += (val + pos);
        else
            score -= (val + pos);
    }
    return score;
}

int minimax(int depth, bool isMax, int alpha, int beta)
{
    if (depth == 0)
        return evaluateBoard();
    if (isMax)
    {
        int maxEval = -99999;
        for (int i = 0; i < 64; i++)
        {
            if (board[i] > 0)
            {
                for (int j = 0; j < 64; j++)
                {
                    if (isPseudoLegal(i, j, board[i], board[j]) && isStrictlyLegal(i, j))
                    {
                        int tmp = board[j];
                        board[j] = board[i];
                        board[i] = 0;
                        int eval = minimax(depth - 1, false, alpha, beta);
                        board[i] = board[j];
                        board[j] = tmp;
                        maxEval = std::max(maxEval, eval);
                        alpha = std::max(alpha, eval);
                        if (beta <= alpha)
                            return maxEval;
                    }
                }
            }
        }
        return maxEval;
    }
    else
    {
        int minEval = 99999;
        for (int i = 0; i < 64; i++)
        {
            if (board[i] < 0)
            {
                for (int j = 0; j < 64; j++)
                {
                    if (isPseudoLegal(i, j, board[i], board[j]) && isStrictlyLegal(i, j))
                    {
                        int tmp = board[j];
                        board[j] = board[i];
                        board[i] = 0;
                        int eval = minimax(depth - 1, true, alpha, beta);
                        board[i] = board[j];
                        board[j] = tmp;
                        minEval = std::min(minEval, eval);
                        beta = std::min(beta, eval);
                        if (beta <= alpha)
                            return minEval;
                    }
                }
            }
        }
        return minEval;
    }
}

void makeBotMove()
{
    statusMessage = "Bot thinking...";
    int bestVal = 99999;
    int bestStart = -1, bestEnd = -1;

    for (int i = 0; i < 64; i++)
    {
        if (board[i] < 0)
        {
            for (int j = 0; j < 64; j++)
            {
                if (isPseudoLegal(i, j, board[i], board[j]) && isStrictlyLegal(i, j))
                {
                    int tmp = board[j];
                    board[j] = board[i];
                    board[i] = 0;
                    int val = minimax(2, true, -99999, 99999);
                    board[i] = board[j];
                    board[j] = tmp;
                    if (val < bestVal)
                    {
                        bestVal = val;
                        bestStart = i;
                        bestEnd = j;
                    }
                }
            }
        }
    }

    if (bestStart != -1)
    {
        board[bestEnd] = board[bestStart];
        board[bestStart] = EMPTY;
        lastMoveStart = bestStart;
        lastMoveEnd = bestEnd;
        isWhiteTurn = true;
        statusMessage = "Your Turn";

        int wKingPos = -1;
        for (int k = 0; k < 64; k++)
            if (board[k] == W_KING)
                wKingPos = k;
        if (isSquareAttacked(wKingPos, -1))
        {
            checkSquare = wKingPos;
            statusMessage = "CHECK!";
            if (!hasAnyMoves(1))
            {
                isGameOver = true;
                endMessage = "CHECKMATE! You Lost.";
            }
        }
        else
        {
            checkSquare = -1;
        }
    }
    else
    {
        isGameOver = true;
        endMessage = "Stalemate! You Win!";
    }
}

std::string formatTime(float t)
{
    int m = (int)t / 60;
    int s = (int)t % 60;
    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << m << ":" << std::setw(2) << s;
    return ss.str();
}

void drawSidebar(sf::RenderWindow &window)
{
    sf::RectangleShape bg({(float)UI_WIDTH, 800});
    bg.setPosition({(float)BOARD_WIDTH, 0});
    bg.setFillColor(sf::Color(35, 35, 40));
    window.draw(bg);

    if (fontLoaded)
    {
        sf::Text tBot(font);
        tBot.setString("Bot: " + formatTime(blackTime));
        tBot.setCharacterSize(30);
        tBot.setPosition({820, 50});
        tBot.setFillColor(isWhiteTurn ? sf::Color(150, 150, 150) : sf::Color::White);
        window.draw(tBot);

        sf::Text tStatus(font);
        tStatus.setString(isGameOver ? endMessage : statusMessage);
        tStatus.setCharacterSize(22);
        tStatus.setPosition({820, 300});
        tStatus.setFillColor(isGameOver ? sf::Color::Red : sf::Color::Yellow);
        window.draw(tStatus);

        sf::Text tScore(font);
        int s = evaluateBoard();
        std::string sign = (s > 0) ? "+" : "";
        tScore.setString("Eval: " + sign + std::to_string(s));
        tScore.setCharacterSize(20);
        tScore.setPosition({820, 350});
        window.draw(tScore);

        sf::Text tPlayer(font);
        tPlayer.setString("You: " + formatTime(whiteTime));
        tPlayer.setCharacterSize(30);
        tPlayer.setPosition({820, 700});
        tPlayer.setFillColor(isWhiteTurn ? sf::Color::White : sf::Color(150, 150, 150));
        window.draw(tPlayer);
    }
    else
    {
        // Fallback lights if font missing
        sf::RectangleShape botLight({260, 50});
        botLight.setPosition({820, 50});
        botLight.setFillColor(!isWhiteTurn ? sf::Color::Green : sf::Color(100, 100, 100));
        window.draw(botLight);

        sf::RectangleShape playerLight({260, 50});
        playerLight.setPosition({820, 700});
        playerLight.setFillColor(isWhiteTurn ? sf::Color::Green : sf::Color(100, 100, 100));
        window.draw(playerLight);
    }
}

int main() {
    sf::RenderWindow window(sf::VideoMode({ BOARD_WIDTH + UI_WIDTH, 800 }), "Chess Pro");
    window.setFramerateLimit(60);
    initBoard(); loadAssets(); srand(time(0));

    bool isDragging = false;
    int draggedPiece = 0;
    int sourceSquare = -1;
    sf::Vector2f offset;
    std::vector<int> validMoves;
    sf::Clock dtClock;

    while (window.isOpen()) {
        float dt = dtClock.restart().asSeconds();
        if (!isGameOver) {
            if (isWhiteTurn) whiteTime -= dt; else blackTime -= dt;
            if (whiteTime <= 0) { isGameOver = true; endMessage = "Time Up! Bot Wins."; }
        }

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            // RIGHT CLICK CANCEL
            if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseEvent->button == sf::Mouse::Button::Right && isDragging) {
                    board[sourceSquare] = draggedPiece;
                    isDragging = false; validMoves.clear();
                    std::cout << "Cancelled by Right Click\n";
                }
            }

            if (!isGameOver && isWhiteTurn) {
                if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mouseEvent->button == sf::Mouse::Button::Left) {
                        // 1. Map raw pixels to window coordinates to fix the shift
                        sf::Vector2f mPos = window.mapPixelToCoords(mouseEvent->position);
                        int sq = getSquare((int)mPos.x, (int)mPos.y);

                        if (sq != -1 && board[sq] > 0) {
                            isDragging = true;
                            sourceSquare = sq;
                            draggedPiece = board[sq];
                            
                            // 2. Generate valid moves BEFORE clearing the board square
                            validMoves.clear();
                            for (int i = 0; i < 64; i++) {
                                if (isPseudoLegal(sourceSquare, i, draggedPiece, board[i]) && isStrictlyLegal(sourceSquare, i)) {
                                    validMoves.push_back(i);
                                }
                            }

                            board[sq] = EMPTY;
                            offset = { mPos.x - (sq % 8) * TILE_SIZE, mPos.y - (sq / 8) * TILE_SIZE };
                        }
                    }
                }

                if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonReleased>()) {
                    if (mouseEvent->button == sf::Mouse::Button::Left && isDragging) {
                        // 3. Map release coordinates
                        sf::Vector2f mPos = window.mapPixelToCoords(mouseEvent->position);
                        int target = getSquare((int)mPos.x, (int)mPos.y);

                        if (target == sourceSquare || target == -1) {
                            board[sourceSquare] = draggedPiece;
                            isDragging = false; validMoves.clear();
                        }
                        else {
                            bool valid = false;
                            for (int m : validMoves) if (m == target) valid = true;

                            if (valid) {
                                board[target] = draggedPiece;
                                lastMoveStart = sourceSquare; lastMoveEnd = target;

                                // CASTLING EXECUTION
                                if (draggedPiece == W_KING) {
                                    wKingMoved = true;
                                    if (target - sourceSquare == 2) { // Kingside
                                        // 4. Use correct White backrank indices (61 & 63, not 5 & 7)
                                        board[61] = board[63]; board[63] = EMPTY; 
                                    }
                                    if (target - sourceSquare == -2) { // Queenside
                                        // Use correct White backrank indices (59 & 56, not 3 & 0)
                                        board[59] = board[56]; board[56] = EMPTY; 
                                    }
                                }
                                if (draggedPiece == W_ROOK) {
                                    // Use correct White Rook indices (56 & 63, not 0 & 7)
                                    if (sourceSquare == 56) wRookLMoved = true; // White A1
                                    if (sourceSquare == 63) wRookRMoved = true; // White H1
                                }

                                isWhiteTurn = false;
                                isDragging = false; validMoves.clear();
                                window.clear();
                            }
                            else {
                                board[sourceSquare] = draggedPiece;
                                isDragging = false; validMoves.clear();
                            }
                        }
                    }
                }
            }
        }

        if (!isWhiteTurn && !isGameOver) {
            window.clear(sf::Color(30, 30, 30));
            sf::sleep(sf::milliseconds(50));
            makeBotMove();
        }

        window.clear();
        for (int y = 0; y < 8; y++) {
            for (int x = 0; x < 8; x++) {
                sf::RectangleShape tile({ TILE_SIZE, TILE_SIZE });
                tile.setPosition({ x * TILE_SIZE, y * TILE_SIZE });
                tile.setFillColor(((x + y) % 2 == 0) ? sf::Color(238, 238, 210) : sf::Color(118, 150, 86));
                window.draw(tile);

                int idx = y * 8 + x;
                if (idx == lastMoveStart || idx == lastMoveEnd) {
                    sf::RectangleShape hl({ TILE_SIZE, TILE_SIZE });
                    hl.setPosition({ x * TILE_SIZE, y * TILE_SIZE });
                    hl.setFillColor(sf::Color(255, 255, 0, 100));
                    window.draw(hl);
                }
                if (idx == checkSquare) {
                    sf::CircleShape alert(40);
                    alert.setPosition({ x * TILE_SIZE + 10, y * TILE_SIZE + 10 });
                    alert.setFillColor(sf::Color(255, 0, 0, 200));
                    window.draw(alert);
                }
                if (board[idx] != EMPTY) {
                    sf::Sprite p(textures[board[idx]]);
                    sf::Vector2u size = textures[board[idx]].getSize();
                    p.setScale({ TILE_SIZE / size.x, TILE_SIZE / size.y });
                    p.setPosition({ x * TILE_SIZE, y * TILE_SIZE });
                    window.draw(p);
                }
            }
        }
        if (isDragging) {
            for (int m : validMoves) {
                sf::RectangleShape hl({ TILE_SIZE, TILE_SIZE });
                hl.setPosition({ (float)(m % 8) * TILE_SIZE, (float)(m / 8) * TILE_SIZE });
                hl.setFillColor(board[m] != EMPTY ? sf::Color(255, 0, 0, 100) : sf::Color(100, 100, 100, 100));
                window.draw(hl);
            }
            sf::Sprite p(textures[draggedPiece]);
            sf::Vector2u size = textures[draggedPiece].getSize();
            p.setScale({ TILE_SIZE / size.x, TILE_SIZE / size.y });
            
            // 5. Map live dragging coordinates so the piece attaches precisely to the cursor
            sf::Vector2f mPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            p.setPosition({ mPos.x - offset.x, mPos.y - offset.y });
            
            window.draw(p);
        }
        drawSidebar(window);
        window.display();
    }
    return 0;
}