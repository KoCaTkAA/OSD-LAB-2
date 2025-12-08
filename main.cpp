#include <cassert>
#include <clocale>
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#endif
#include <iostream>
#include <limits>
#include <vector>

#include "ArraySequence.h"
#include "Bot.h"
#include "GameEngine.h"
#include "Tree.h"

/**
 * Простые автотесты для дерева: проверка количества детей и порядка обхода pre-order.
 */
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

/**
 * Диагностика времени работы бота на пустом и непустом поле.
 */
void MeasureBotTime() {
    GameEngine emptyBoard(3);
    Bot bot('O', 'X', 3);
    long long msEmpty = bot.MeasureMillis(emptyBoard, 'O');
    std::cout << "First move (empty board) time: " << msEmpty << " ms\n";

    GameEngine midGame(3);
    midGame.MakeMove(0, 'X');
    midGame.MakeMove(4, 'O');
    midGame.MakeMove(1, 'X');
    midGame.MakeMove(3, 'O');
    long long msMid = bot.MeasureMillis(midGame, 'O');
    std::cout << "Mid-game move time: " << msMid << " ms\n";
}

/**
 * Полноценная игра человек против компьютера.
 */
void PlayGame() {
    GameEngine game(3);
    Bot bot('O', 'X', 3);
    char human = 'X';
    char ai = 'O';

    std::cout << "Who goes first? (1 - human, 2 - computer): ";
    int first = 1;
    std::cin >> first;
    bool humanTurn = first == 1;

    while (true) {
        game.PrintBoard();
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
            int cell = -1;
            std::cout << "Your move (1-9): ";
            std::cin >> cell;
            if (std::cin.fail()) {
                std::cin.clear();
                std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
                std::cout << "Invalid input.\n";
                continue;
            }
            int index = cell - 1;
            if (!game.MakeMove(index, human)) {
                std::cout << "Invalid move, try again.\n";
                continue;
            }
        } else {
            std::cout << "Computer is thinking...\n";
            auto start = std::chrono::steady_clock::now();
            int move = bot.ChooseMove(game, ai);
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
    // Настройка локали/кодировки для корректного вывода русского текста.
    std::setlocale(LC_ALL, "Russian");
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // В выводе используем только ASCII, чтобы избежать проблем с кодировкой консоли.
    while (true) {
        std::cout << "\nMenu:\n";
        std::cout << "1. Play\n";
        std::cout << "2. Run tree tests\n";
        std::cout << "3. Measure bot time\n";
        std::cout << "4. Exit\n";
        std::cout << "Choose option: ";

        int choice = 0;
        std::cin >> choice;

        if (choice == 1) {
            PlayGame();
        } else if (choice == 2) {
            RunTreeTests();
        } else if (choice == 3) {
            MeasureBotTime();
        } else if (choice == 4) {
            std::cout << "Exit.\n";
            break;
        } else {
            std::cout << "Unknown option.\n";
        }
    }
    return 0;
}
