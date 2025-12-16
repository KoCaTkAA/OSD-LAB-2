#include <cassert>
#include <clocale>
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#endif
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "ArraySequence.h"
#include "Bot.h"
#include "GameEngine.h"
#include "Tree.h"

void PrintBoard(const GameEngine& game) {
    int size = game.GetBoardSize();
    auto board = game.GetBoard();
    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            int idx = row * size + col;
            char cell = board->Get(idx);
            std::cout << (cell == ' ' ? '.' : cell);
            if (col != size - 1) std::cout << " | ";
        }
        std::cout << "\n";
        if (row != size - 1) {
            for (int col = 0; col < size; ++col) {
                std::cout << "---";
                if (col != size - 1) std::cout << "+";
            }
            std::cout << "\n";
        }
    }
}

// Тесты для дерева: проверка количества детей и порядка обхода pre-order
void RunTreeTests() {
    Tree<int> root(1);
    Tree<int>* left = root.AddChild(2);
    Tree<int>* right = root.AddChild(3);
    left->AddChild(4);
    left->AddChild(5);

    assert(root.ChildrenCount() == 2);
    assert(left->ChildrenCount() == 2);
    assert(right->ChildrenCount() == 0);

    std::vector<int> order;
    for (auto it = root.begin(); it != root.end(); ++it) {
        order.push_back(*it);
    }
    std::vector<int> expected{1, 2, 4, 5, 3};
    assert(order == expected);

    std::cout << "Tree tests passed.\n";
}

// Диагностика времени работы бота на пустом и непустом поле.
void MeasureBotTime() {
    GameEngine emptyBoard(3, GameEngine::GameMode::Classic);
    Bot bot('O', 'X', emptyBoard.GetWinCondition(), emptyBoard.GetMode());
    long long msEmpty = bot.MeasureMillis(emptyBoard, 'O', 6);
    std::cout << "First move (empty board) time: " << msEmpty << " ms\n";

    GameEngine midGame(3, GameEngine::GameMode::Classic);
    midGame.MakeMove(0, 'X');
    midGame.MakeMove(4, 'O');
    midGame.MakeMove(1, 'X');
    midGame.MakeMove(3, 'O');
    long long msMid = bot.MeasureMillis(midGame, 'O', 6);
    std::cout << "Mid-game move time: " << msMid << " ms\n";
}

void RunUnitTests() {
    GameEngine infiniteGame(3, GameEngine::GameMode::Infinite);
    int lastCell = infiniteGame.GetBoardSize() * infiniteGame.GetBoardSize() - 1;
    bool moveOk = infiniteGame.MakeMove(lastCell, 'X');
    assert(moveOk);
    assert(infiniteGame.GetBoardSize() == 5);

    GameEngine winGame(5, GameEngine::GameMode::Infinite);
    auto board = winGame.GetBoard();
    for (int i = 0; i < 5; ++i) {
        board->Set(i, 'X');
    }
    char winner = GameEngine::CheckWinnerForBoard(*board, winGame.GetBoardSize(), winGame.GetWinCondition());
    assert(winner == 'X');

    board->Set(6, 'O');
    assert(board->Get(6) == 'O');

    std::cout << "Unit tests passed.\n";
}


// Игра человек против компьютера
void PlayGame(GameEngine& game) {
    if (game.CheckWinner() != ' ' || game.IsDraw()) {
        game.Reset();
    }

    std::unique_ptr<Bot> bot = std::make_unique<Bot>('O', 'X', game.GetWinCondition(), game.GetMode());
    char human = 'X';
    char ai = 'O';

    std::cout << "Who goes first? (1 - human, 2 - computer): ";
    int first = 1;
    std::cin >> first;
    bool humanTurn = first == 1;

    while (true) {
        PrintBoard(game);
        char winner = game.CheckWinner();
        if (winner != ' ') {
            std::cout << "Winner: " << winner << "\n";
            break;
        }
        if (game.IsDraw()) {
            std::cout << "Draw!\n";
            break;
        }

        if (humanTurn) {
            std::string input;
            int maxCell = game.GetBoardSize() * game.GetBoardSize();
            std::cout << "Your move (1-" << maxCell << "), or type 'save' to save game: ";
            std::cin >> input;

            if (input == "save") {
                std::string filename;
                std::cout << "Enter filename to save: ";
                std::cin >> filename;
                game.SaveGame(filename);
                std::cout << "Game saved successfully.\n";
                continue; // Re-prompt for move after saving
            }

            try {
                int cell = std::stoi(input);
                int index = cell - 1;
                if (!game.MakeMove(index, human)) {
                    std::cout << "Invalid move, try again.\n";
                    continue;
                }
            } catch (const std::exception&) {
                std::cout << "Invalid input. Please enter a valid cell number or 'save'.\n";
                continue;
            }
        } else {
            std::cout << "Computer is thinking...\n";
            int depthLimit = (game.GetMode() == GameEngine::GameMode::Classic) ? 9 : 4;
            auto start = std::chrono::steady_clock::now();
            int move = bot->ChooseMove(game, ai, depthLimit);
            auto end = std::chrono::steady_clock::now();
            long long spent = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
            if (move >= 0) {
                game.MakeMove(move, ai);
                std::cout << "Computer moved to cell " << (move + 1) << " in " << spent << " ms\n";
            } else {
                std::cout << "No available moves.\n";
            }
        }

        humanTurn = !humanTurn;
    }
}

int main() {
    std::setlocale(LC_ALL, "Russian");
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    GameEngine game(3);

    // В выводе используем только ASCII, чтобы избежать проблем с кодировкой консоли.
    while (true) {
        std::cout << "\nMenu:\n";
        std::cout << "1. Play\n";
        std::cout << "2. Run tree tests\n";
        std::cout << "3. Measure bot time\n";
        std::cout << "4. Exit\n";
        std::cout << "5. Save game\n";
        std::cout << "6. Load game\n";
        std::cout << "7. Run unit tests\n";
        std::cout << "Choose option: ";

        int choice = 0;
        std::cin >> choice;

        if (choice == 1) {
            std::cout << "Select game mode:\n";
            std::cout << "1. Classic (3x3)\n";
            std::cout << "2. Infinite (Expanding)\n";
            std::cout << "Choice: ";
            int modeChoice = 1;
            std::cin >> modeChoice;
            GameEngine::GameMode mode = modeChoice == 2 ? GameEngine::GameMode::Infinite : GameEngine::GameMode::Classic;
            game = GameEngine(3, mode);
            PlayGame(game);
        } else if (choice == 2) {
            RunTreeTests();
        } else if (choice == 3) {
            MeasureBotTime();
        } else if (choice == 4) {
            std::cout << "Exit.\n";
            break;
        } else if (choice == 5) {
            std::string filename;
            std::cout << "Enter filename to save: ";
            std::cin >> filename;
            game.SaveGame(filename);
        } else if (choice == 6) {
            std::string filename;
            std::cout << "Enter filename to load: ";
            std::cin >> filename;
            if (game.LoadGame(filename)) {
                PlayGame(game);
            }
        } else if (choice == 7) {
            RunUnitTests();
        } else {
            std::cout << "Unknown option.\n";
        }
    }
    return 0;
}
