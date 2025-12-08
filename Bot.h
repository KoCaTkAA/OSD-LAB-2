#ifndef BOT_H
#define BOT_H
#define NOMINMAX

#include "GameEngine.h"
#include "Tree.h"
#include <algorithm>
#include <chrono>
#include <limits>
#include <vector>

/**
 * Представление состояния игры для построения дерева решений.
 * moveIndex хранит клетку, которая привела к этому состоянию (-1 для корня).
 */
struct GameState {
    std::vector<char> board;
    char currentPlayer;
    int moveIndex;
};

/**
 * Бот, использующий алгоритм минимакс с построением дерева всех ходов.
 */
class Bot {
private:
    char botSymbol;
    char humanSymbol;
    int boardSize;

    std::vector<int> AvailableMoves(const GameState& state) const {
        std::vector<int> moves;
        for (int i = 0; i < static_cast<int>(state.board.size()); ++i) {
            if (state.board[i] == ' ') moves.push_back(i);
        }
        return moves;
    }

    /**
     * Оценка терминального состояния.
     */
    int Evaluate(const GameState& state) const {
        char winner = GameEngine::CheckWinnerForBoard(state.board, boardSize);
        if (winner == botSymbol) return 10;
        if (winner == humanSymbol) return -10;
        return 0;
    }

    /**
     * Рекурсивный минимакс. Дерево строится через класс Tree<T>.
     */
    int Minimax(Tree<GameState>* node, bool maximizing) {
        const GameState& current = node->GetValue();
        int score = Evaluate(current);
        if (score == 10 || score == -10) return score;

        auto moves = AvailableMoves(current);
        if (moves.empty()) return 0; // ничья

        if (maximizing) {
            int best = (std::numeric_limits<int>::min)();
            for (int mv : moves) {
                GameState next = current;
                next.board[mv] = current.currentPlayer;
                next.currentPlayer = humanSymbol;
                next.moveIndex = mv;
                Tree<GameState>* child = node->AddChild(next);
                best = (std::max)(best, Minimax(child, false));
            }
            return best;
        } else {
            int best = (std::numeric_limits<int>::max)();
            for (int mv : moves) {
                GameState next = current;
                next.board[mv] = current.currentPlayer;
                next.currentPlayer = botSymbol;
                next.moveIndex = mv;
                Tree<GameState>* child = node->AddChild(next);
                best = (std::min)(best, Minimax(child, true));
            }
            return best;
        }
    }

public:
    Bot(char botSymbol = 'O', char humanSymbol = 'X', int size = 3)
        : botSymbol(botSymbol), humanSymbol(humanSymbol), boardSize(size) {}

    /**
     * Выбор лучшего хода для текущего игрока (ожидается ход бота).
     */
    int ChooseMove(const GameEngine& engine, char currentPlayer) {
        GameState rootState{engine.GetBoard(), currentPlayer, -1};
        Tree<GameState>* root = new Tree<GameState>(rootState);

        int bestValue = (std::numeric_limits<int>::min)();
        int bestMove = -1;

        for (int mv : AvailableMoves(rootState)) {
            GameState next = rootState;
            next.board[mv] = currentPlayer;
            next.currentPlayer = humanSymbol;
            next.moveIndex = mv;
            Tree<GameState>* child = root->AddChild(next);
            int moveVal = Minimax(child, false);
            if (moveVal > bestValue) {
                bestValue = moveVal;
                bestMove = mv;
            }
        }

        delete root;
        return bestMove;
    }

    /**
     * Замер времени вычисления лучшего хода.
     */
    long long MeasureMillis(const GameEngine& engine, char currentPlayer) {
        auto start = std::chrono::steady_clock::now();
        ChooseMove(engine, currentPlayer);
        auto end = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    }
};

#endif
