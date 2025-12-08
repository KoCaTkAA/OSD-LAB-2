#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <vector>

/**
 * Логика игры «Крестики-нолики». Хранит поле и проверяет победы/ничьи.
 */
class GameEngine {
private:
    int boardSize;
    std::vector<char> board; // 'X', 'O' или ' '

public:
    explicit GameEngine(int size = 3) : boardSize(size), board(size * size, ' ') {}

    /**
     * Сброс поля до пустого состояния.
     */
    void Reset() {
        std::fill(board.begin(), board.end(), ' ');
    }

    /**
     * Возвращает текущее поле.
     */
    const std::vector<char>& GetBoard() const {
        return board;
    }

    /**
     * Размер стороны поля.
     */
    int GetBoardSize() const {
        return boardSize;
    }

    /**
     * Печатает поле в консоль в привычном формате.
     */
    void PrintBoard() const {
        for (int row = 0; row < boardSize; ++row) {
            for (int col = 0; col < boardSize; ++col) {
                int idx = row * boardSize + col;
                std::cout << (board[idx] == ' ' ? '.' : board[idx]);
                if (col != boardSize - 1) std::cout << " | ";
            }
            std::cout << "\n";
            if (row != boardSize - 1) {
                for (int col = 0; col < boardSize; ++col) {
                    std::cout << "---";
                    if (col != boardSize - 1) std::cout << "+";
                }
                std::cout << "\n";
            }
        }
    }

    /**
     * Проверяет корректность хода и записывает его.
     */
    bool MakeMove(int index, char player) {
        if (!IsValidMove(index)) return false;
        board[index] = player;
        return true;
    }

    /**
     * Свободна ли клетка и принадлежит ли индекс полю.
     */
    bool IsValidMove(int index) const {
        return index >= 0 && index < boardSize * boardSize && board[index] == ' ';
    }

    /**
     * Возвращает все возможные ходы.
     */
    std::vector<int> AvailableMoves() const {
        std::vector<int> moves;
        for (int i = 0; i < boardSize * boardSize; ++i) {
            if (board[i] == ' ') moves.push_back(i);
        }
        return moves;
    }

    /**
     * Проверка победителя: возвращает 'X', 'O' или ' ' если победы нет.
     */
    char CheckWinner() const {
        return CheckWinnerForBoard(board, boardSize);
    }

    /**
     * Проверка ничьей: нет победителя и нет пустых клеток.
     */
    bool IsDraw() const {
        return CheckWinner() == ' ' && AvailableMoves().empty();
    }

    /**
     * Статическая функция проверки победы по произвольной доске (нужна для бота).
     */
    static char CheckWinnerForBoard(const std::vector<char>& boardState, int size) {
        // Строки
        for (int row = 0; row < size; ++row) {
            char first = boardState[row * size];
            if (first == ' ') continue;
            bool ok = true;
            for (int col = 1; col < size; ++col) {
                if (boardState[row * size + col] != first) {
                    ok = false;
                    break;
                }
            }
            if (ok) return first;
        }

        // Столбцы
        for (int col = 0; col < size; ++col) {
            char first = boardState[col];
            if (first == ' ') continue;
            bool ok = true;
            for (int row = 1; row < size; ++row) {
                if (boardState[row * size + col] != first) {
                    ok = false;
                    break;
                }
            }
            if (ok) return first;
        }

        // Главная диагональ
        char mainDiag = boardState[0];
        if (mainDiag != ' ') {
            bool ok = true;
            for (int i = 1; i < size; ++i) {
                if (boardState[i * size + i] != mainDiag) {
                    ok = false;
                    break;
                }
            }
            if (ok) return mainDiag;
        }

        // Побочная диагональ
        char secDiag = boardState[size - 1];
        if (secDiag != ' ') {
            bool ok = true;
            for (int i = 1; i < size; ++i) {
                if (boardState[i * size + (size - 1 - i)] != secDiag) {
                    ok = false;
                    break;
                }
            }
            if (ok) return secDiag;
        }

        return ' ';
    }
};

#endif
