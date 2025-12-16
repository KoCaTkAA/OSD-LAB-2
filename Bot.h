#ifndef BOT_H
#define BOT_H
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <chrono>
#include <limits>
#include <memory>
#include <utility>
#include <algorithm>

#include "ArraySequence.h"
#include "GameEngine.h"
#include "Tree.h"

struct GameState {
    ArraySequence<char> board;
    int boardSize;
    char currentPlayer;
    int lastMove;
};

class Bot {
private:
    char botSymbol;
    char humanSymbol;
    int winLength;
    GameEngine::GameMode mode;

    bool IsOnEdge(const GameState& state, int index) const {
        int row = index / state.boardSize;
        int col = index % state.boardSize;
        return row == 0 || col == 0 || row == state.boardSize - 1 || col == state.boardSize - 1;
    }

    void ExpandState(GameState& state) const {
        int oldSize = state.boardSize;
        int newSize = oldSize + 2;
        ArraySequence<char> newBoard;
        newBoard.Resize(newSize * newSize);
        for (int i = 0; i < newBoard.GetLength(); ++i) {
            newBoard.Set(i, ' ');
        }
        for (int row = 0; row < oldSize; ++row) {
            for (int col = 0; col < oldSize; ++col) {
                int srcIdx = row * oldSize + col;
                int dstIdx = (row + 1) * newSize + (col + 1);
                newBoard.Set(dstIdx, state.board.Get(srcIdx));
            }
        }
        if (state.lastMove >= 0) {
            int r = state.lastMove / oldSize;
            int c = state.lastMove % oldSize;
            state.lastMove = (r + 1) * newSize + (c + 1);
        }
        state.boardSize = newSize;
        state.board = newBoard;
    }

    ArraySequence<int> AvailableMoves(const GameState& state) const {
        ArraySequence<int> moves;
        for (int i = 0; i < state.board.GetLength(); ++i) {
            if (state.board.Get(i) == ' ') moves.Append(i);
        }
        return moves;
    }

    bool Contains(const ArraySequence<int>& list, int value) const {
        for (int i = 0; i < list.GetLength(); ++i) {
            if (list.Get(i) == value) return true;
        }
        return false;
    }

    ArraySequence<int> CandidateMoves(const GameState& state) const {
        if (mode == GameEngine::GameMode::Classic) {
            return AvailableMoves(state);
        }

        ArraySequence<int> candidates;
        bool hasAny = false;
        int size = state.boardSize;

        for (int idx = 0; idx < state.board.GetLength(); ++idx) {
            if (state.board.Get(idx) != ' ') {
                hasAny = true;
                int row = idx / size;
                int col = idx % size;
                for (int dr = -1; dr <= 1; ++dr) {
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (dr == 0 && dc == 0) continue;
                        int nr = row + dr;
                        int nc = col + dc;
                        if (nr < 0 || nc < 0 || nr >= size || nc >= size) continue;
                        int nIdx = nr * size + nc;
                        if (state.board.Get(nIdx) == ' ' && !Contains(candidates, nIdx)) {
                            candidates.Append(nIdx);
                        }
                    }
                }
            }
        }

        if (!hasAny) {
            int center = (size / 2) * size + (size / 2);
            candidates.Append(center);
        }

        return candidates;
    }

    int LineScore(int len) const {
        if (len >= winLength) return 100000;
        if (len == winLength - 1) return 5000;
        if (len == winLength - 2) return 1000;
        if (len == winLength - 3) return 200;
        if (len == 3) return 50;
        if (len == 2) return 10;
        return 1;
    }

    int ScoreLinesForPlayer(const GameState& state, char player) const {
        int score = 0;
        const ArraySequence<char>& b = state.board;
        int size = state.boardSize;
        const std::pair<int, int> dirs[4] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};

        for (int row = 0; row < size; ++row) {
            for (int col = 0; col < size; ++col) {
                if (b.Get(row * size + col) != player) continue;
                for (auto dir : dirs) {
                    int dr = dir.first;
                    int dc = dir.second;
                    int prevR = row - dr;
                    int prevC = col - dc;
                    if (prevR >= 0 && prevR < size && prevC >= 0 && prevC < size &&
                        b.Get(prevR * size + prevC) == player) {
                        continue;
                    }
                    int length = 0;
                    int r = row;
                    int c = col;
                    while (r >= 0 && r < size && c >= 0 && c < size && b.Get(r * size + c) == player) {
                        ++length;
                        r += dr;
                        c += dc;
                    }
                    score += LineScore(length);
                }
            }
        }
        return score;
    }

    char LocalWinner(const GameState& state) const {
        if (state.lastMove < 0) {
            return GameEngine::CheckWinnerForBoard(state.board, state.boardSize, winLength);
        }
        int size = state.boardSize;
        int row = state.lastMove / size;
        int col = state.lastMove % size;
        char player = state.board.Get(state.lastMove);
        if (player == ' ') return ' ';

        const int dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
        for (auto& d : dirs) {
            int dr = d[0], dc = d[1];
            int count = 1;
            int r = row + dr, c = col + dc;
            while (r >= 0 && r < size && c >= 0 && c < size && state.board.Get(r * size + c) == player) {
                ++count;
                r += dr;
                c += dc;
            }
            r = row - dr;
            c = col - dc;
            while (r >= 0 && r < size && c >= 0 && c < size && state.board.Get(r * size + c) == player) {
                ++count;
                r -= dr;
                c -= dc;
            }
            if (count >= winLength) return player;
        }
        return ' ';
    }

    int Evaluate(const GameState& state) const {
        char winner = LocalWinner(state);
        if (winner == botSymbol) return 100000;
        if (winner == humanSymbol) return -100000;
        int botScore = ScoreLinesForPlayer(state, botSymbol);
        int humanScore = ScoreLinesForPlayer(state, humanSymbol);
        return botScore - humanScore;
    }

    int Minimax(Tree<GameState>* node, bool maximizing, int depth, int maxDepth, int alpha, int beta) {
        const GameState& current = node->GetValue();
        int score = Evaluate(current);
        if (score >= 100000 || score <= -100000 || depth == maxDepth) return score;

        auto moves = CandidateMoves(current);
        if (moves.GetLength() == 0) return 0;

        if (maximizing) {
            int best = (std::numeric_limits<int>::min)();
            for (int i = 0; i < moves.GetLength(); ++i) {
                int mv = moves.Get(i);
                GameState next = current;
                next.board.Set(mv, current.currentPlayer);
                next.lastMove = mv;
                if (mode == GameEngine::GameMode::Infinite && IsOnEdge(current, mv)) {
                    ExpandState(next);
                }
                next.currentPlayer = (current.currentPlayer == botSymbol) ? humanSymbol : botSymbol;
                Tree<GameState>* child = node->AddChild(next);
                best = (std::max)(best, Minimax(child, false, depth + 1, maxDepth, alpha, beta));
                alpha = (std::max)(alpha, best);
                if (beta <= alpha) break;
            }
            return best;
        } else {
            int best = (std::numeric_limits<int>::max)();
            for (int i = 0; i < moves.GetLength(); ++i) {
                int mv = moves.Get(i);
                GameState next = current;
                next.board.Set(mv, current.currentPlayer);
                next.lastMove = mv;
                if (mode == GameEngine::GameMode::Infinite && IsOnEdge(current, mv)) {
                    ExpandState(next);
                }
                next.currentPlayer = (current.currentPlayer == botSymbol) ? humanSymbol : botSymbol;
                Tree<GameState>* child = node->AddChild(next);
                best = (std::min)(best, Minimax(child, true, depth + 1, maxDepth, alpha, beta));
                beta = (std::min)(beta, best);
                if (beta <= alpha) break;
            }
            return best;
        }
    }

public:
    Bot(char botSymbol = 'O', char humanSymbol = 'X', int winLength = 3, GameEngine::GameMode mode = GameEngine::GameMode::Classic)
        : botSymbol(botSymbol), humanSymbol(humanSymbol), winLength(winLength), mode(mode) {}

    int ChooseMove(const GameEngine& engine, char currentPlayer, int maxDepth = 6) {
        winLength = engine.GetWinCondition();
        mode = engine.GetMode();

        GameState rootState{*engine.GetBoard(), engine.GetBoardSize(), currentPlayer};
        rootState.lastMove = -1;
        auto* root = new Tree<GameState>(rootState);

        int bestValue = (std::numeric_limits<int>::min)();
        int bestMove = -1;

        auto moves = CandidateMoves(rootState);
        for (int i = 0; i < moves.GetLength(); ++i) {
            int mv = moves.Get(i);
            GameState next = rootState;
            next.board.Set(mv, currentPlayer);
            next.lastMove = mv;
            if (mode == GameEngine::GameMode::Infinite && IsOnEdge(rootState, mv)) {
                ExpandState(next);
            }
            next.currentPlayer = (currentPlayer == botSymbol) ? humanSymbol : botSymbol;
            Tree<GameState>* child = root->AddChild(next);
            int moveVal = Minimax(child, false, 1, maxDepth, (std::numeric_limits<int>::min)(), (std::numeric_limits<int>::max)());
            if (moveVal > bestValue) {
                bestValue = moveVal;
                bestMove = mv;
            }
        }

        delete root;
        return bestMove;
    }

    long long MeasureMillis(const GameEngine& engine, char currentPlayer, int maxDepth = 6) {
        auto start = std::chrono::steady_clock::now();
        ChooseMove(engine, currentPlayer, maxDepth);
        auto end = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    }
};

#endif
