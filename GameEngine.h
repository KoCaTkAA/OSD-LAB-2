#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <fstream>
#include <memory>
#include <string>

#include "ArraySequence.h"

class GameEngine {
public:
    enum class GameMode { Classic, Infinite };

private:
    int boardSize;
    int initialSize;
    int winCondition;
    GameMode mode;
    std::shared_ptr<ArraySequence<char>> board; // Owned board storage

    bool IsOnEdge(int row, int col) const {
        return row == 0 || col == 0 || row == boardSize - 1 || col == boardSize - 1;
    }

    void FillBoard(char value) {
        for (int i = 0; i < board->GetLength(); ++i) {
            board->Set(i, value);
        }
    }

    void ExpandBoard() {
        int newSize = boardSize + 2;
        auto newBoard = std::make_shared<ArraySequence<char>>();
        newBoard->Resize(newSize * newSize);
        for (int i = 0; i < newBoard->GetLength(); ++i) {
            newBoard->Set(i, ' ');
        }
        for (int row = 0; row < boardSize; ++row) {
            for (int col = 0; col < boardSize; ++col) {
                int srcIdx = row * boardSize + col;
                int dstIdx = (row + 1) * newSize + (col + 1);
                newBoard->Set(dstIdx, board->Get(srcIdx));
            }
        }
        boardSize = newSize;
        board = newBoard;
    }

public:
    explicit GameEngine(int size = 3, GameMode mode = GameMode::Classic)
        : boardSize(size),
          initialSize(size),
          winCondition(mode == GameMode::Classic ? 3 : 5),
          mode(mode),
          board(std::make_shared<ArraySequence<char>>()) {
        board->Resize(boardSize * boardSize);
        FillBoard(' ');
    }

    void Reset() {
        boardSize = initialSize;
        board = std::make_shared<ArraySequence<char>>();
        board->Resize(boardSize * boardSize);
        FillBoard(' ');
    }

    int GetBoardSize() const {
        return boardSize;
    }

    int GetWinCondition() const {
        return winCondition;
    }

    GameMode GetMode() const {
        return mode;
    }

    std::shared_ptr<ArraySequence<char>> GetBoard() const {
        return board;
    }

    char GetCell(int index) const {
        return board->Get(index);
    }

    bool IsValidMove(int index) const {
        return index >= 0 && index < boardSize * boardSize && board->Get(index) == ' ';
    }

    bool MakeMove(int index, char player) {
        if (!IsValidMove(index)) return false;
        board->Set(index, player);
        if (mode == GameMode::Infinite) {
            int row = index / boardSize;
            int col = index % boardSize;
            if (IsOnEdge(row, col)) {
                ExpandBoard();
            }
        }
        return true;
    }

    ArraySequence<int> AvailableMoves() const {
        ArraySequence<int> moves;
        for (int i = 0; i < board->GetLength(); ++i) {
            if (board->Get(i) == ' ') {
                moves.Append(i);
            }
        }
        return moves;
    }

    char CheckWinner() const {
        return CheckWinnerForBoard(*board, boardSize, winCondition);
    }

    bool IsDraw() const {
        return CheckWinner() == ' ' && AvailableMoves().GetLength() == 0;
    }

    static char CheckWinnerForBoard(const ArraySequence<char>& boardState, int size, int winLength) {
        if (size <= 0 || boardState.GetLength() < size * size) return ' ';

        auto checkDirection = [&](int row, int col, int dRow, int dCol, char player) {
            for (int step = 1; step < winLength; ++step) {
                int r = row + step * dRow;
                int c = col + step * dCol;
                if (r < 0 || c < 0 || r >= size || c >= size) return false;
                if (boardState.Get(r * size + c) != player) return false;
            }
            return true;
        };

        for (int row = 0; row < size; ++row) {
            for (int col = 0; col < size; ++col) {
                char current = boardState.Get(row * size + col);
                if (current == ' ') continue;

                if (col + winLength <= size && checkDirection(row, col, 0, 1, current)) return current;
                if (row + winLength <= size && checkDirection(row, col, 1, 0, current)) return current;
                if (row + winLength <= size && col + winLength <= size && checkDirection(row, col, 1, 1, current)) return current;
                if (row + winLength <= size && col - winLength + 1 >= 0 && checkDirection(row, col, 1, -1, current)) return current;
            }
        }

        return ' ';
    }

    void SaveGame(std::string filename) const {
        std::ofstream out(filename + ".sav");
        if (!out) return;
        out << boardSize << " " << (mode == GameMode::Classic ? 0 : 1) << "\n";
        for (int i = 0; i < board->GetLength(); ++i) {
            char cell = board->Get(i);
            out << (cell == ' ' ? '_' : cell);
        }
        out << "\n";
    }

    bool LoadGame(std::string filename) {
        std::ifstream in(filename + ".sav");
        if (!in) {
            return false;
        }

        int size = 0;
        int modeValue = 0;
        std::string cells;

        if (!(in >> size)) return false;
        if (!(in >> modeValue)) {
            modeValue = static_cast<int>(mode);
            in.clear();
        }
        in >> std::ws;
        if (!(in >> cells)) return false;

        mode = modeValue == 1 ? GameMode::Infinite : GameMode::Classic;
        boardSize = size;
        initialSize = (mode == GameMode::Infinite ? 3 : size);
        winCondition = mode == GameMode::Classic ? 3 : 5;

        board = std::make_shared<ArraySequence<char>>();
        board->Resize(boardSize * boardSize);
        FillBoard(' ');
        for (int i = 0; i < board->GetLength() && i < static_cast<int>(cells.size()); ++i) {
            char cell = (cells[i] == '_') ? ' ' : cells[i];
            board->Set(i, cell);
        }
        return true;
    }
};

#endif
