#include "chess.hpp"
#include "json_moves.hpp"

// the Game class stores the board, valid moves along with future possible boards and is responsible for switching to the next board position
class Game {
protected:
    Board board;
    unordered_map<int, MoveResult> possible_moves; // maps keys to future board positions. keys represent a unique combination of from and to

public:
    Game() 
        :board(STARTING_BOARD) {
            regeneratePossibleMoves();
        }

    // returns vector of possible MoveResults after a legal move from a piece on 'square'
    vector<MoveResult> possibleMovesFromSquare(int square) const {
        vector<MoveResult> possible_moves;
        int piece = board.pieces[square];
        if (isEmpty(piece) || (isWhite(piece) != board.is_white_turn)) return possible_moves;

        // basic moves

        uint64_t move_mask = 0;
        uint64_t friendly_mask = board.is_white_turn ? board.white_bitboard : board.black_bitboard;
        uint64_t enemy_mask = board.is_white_turn ? board.black_bitboard : board.white_bitboard;
        uint64_t occupied_mask = friendly_mask | enemy_mask;

        int king_pos = board.is_white_turn ? board.white_king_pos : board.black_king_pos;

        if (piece == WHITE_PAWN || piece == BLACK_PAWN) move_mask = pawnMoveMask(square, friendly_mask, enemy_mask, board.not_moved_bitboard, board.is_white_turn);
        if (piece == WHITE_KNIGHT || piece == BLACK_KNIGHT) move_mask = knightMoveMask(square, friendly_mask, enemy_mask);
        if (piece == WHITE_BISHOP || piece == BLACK_BISHOP) move_mask = bishopMoveMask(square, friendly_mask, enemy_mask);
        if (piece == WHITE_ROOK || piece == BLACK_ROOK) move_mask = rookMoveMask(square, friendly_mask, enemy_mask);
        if (piece == WHITE_QUEEN || piece == BLACK_QUEEN) move_mask = queenMoveMask(square, friendly_mask, enemy_mask);
        if (piece == WHITE_KING || piece == BLACK_KING) move_mask = kingMoveMask(square, friendly_mask, enemy_mask);

        for (int i = 0; i < 64; i++) {
            if (move_mask & getCellmask(i)) {
                Move move = Move(square, i, board.pieces[square], board.pieces[i], 0);
                Board new_board = board.boardAfterMove(move);
                
                int enemy_king_pos = new_board.is_white_turn ? new_board.black_king_pos : new_board.white_king_pos;
                if (!new_board.isSquareSafe(enemy_king_pos, true)) continue;

                MoveResult move_result = MoveResult(new_board, move);
                possible_moves.push_back(move_result);
            }
        }

        // castling

        if (piece == WHITE_KING || piece == BLACK_KING) {
            int king_home_square = board.is_white_turn ? 60 : 4;
            int kingside_rook_square = board.is_white_turn ? 63 : 7;
            int queenside_rook_square = board.is_white_turn ? 56 : 0;
            
            if (board.not_moved_bitboard & getCellmask(king_home_square)) { // king loses castling rights if moved

                if (board.not_moved_bitboard & getCellmask(kingside_rook_square)) { // kingside castling
                    if (!(occupied_mask & (getCellmask(king_home_square + 1) | getCellmask(king_home_square + 2)))) {
                        if (board.isSquareSafe(king_home_square) && board.isSquareSafe(king_home_square + 1) && board.isSquareSafe(king_home_square + 2)) {

                            Move castling_move = Move(king_home_square, king_home_square + 2, board.pieces[king_home_square], board.pieces[king_home_square + 2], 1);
                            MoveResult move_result = MoveResult(board.boardAfterMove(castling_move), castling_move);
                            possible_moves.push_back(move_result);
                        }
                    }
                }

                if (board.not_moved_bitboard & getCellmask(queenside_rook_square)) { // queenside castling
                    if (!(occupied_mask & (getCellmask(king_home_square - 1) | getCellmask(king_home_square - 2)))) {
                        if (board.isSquareSafe(king_home_square) && board.isSquareSafe(king_home_square - 1) && board.isSquareSafe(king_home_square - 2)) {
                            
                            Move castling_move = Move(king_home_square, king_home_square - 2, board.pieces[king_home_square], board.pieces[king_home_square - 2], 2);
                            MoveResult move_result = MoveResult(board.boardAfterMove(castling_move), castling_move);
                            possible_moves.push_back(move_result);
                        }
                    }
                }
            }
        }

        // pawn initial jump

        if (piece == WHITE_PAWN || piece == BLACK_PAWN) {
            int delta = board.is_white_turn ? -8 : 8;

            if (board.not_moved_bitboard & getCellmask(square)) {
                if (!(occupied_mask & (getCellmask(square + delta) | getCellmask(square + 2*delta)))) {

                    Move move = Move(square, square + 2*delta, board.pieces[square], board.pieces[square + 2*delta], 3);
                    Board new_board = board.boardAfterMove(move);

                    if (new_board.isSquareSafe(king_pos, true)) {
                        MoveResult move_result = MoveResult(new_board, move);
                        possible_moves.push_back(move_result);  
                    }               
                }
            }   
        }
    

        // en passant

        if (piece == WHITE_PAWN || piece == BLACK_PAWN) {
            int delta = board.is_white_turn ? -8 : 8;
            int x = square % 8;

            if (x > 0) { // look left
                if (square + delta - 1 == board.en_passant_square) {
                    Move move = Move(square, square + delta - 1, board.pieces[square], board.pieces[board.en_passant_square - delta], 4);
                    Board new_board = board.boardAfterMove(move);

                    if (new_board.isSquareSafe(king_pos, true)) {
                        MoveResult move_result = MoveResult(new_board, move);
                        possible_moves.push_back(move_result);
                    }
                }
            }

            if (x < 7) { // look right
                if (square + delta + 1 == board.en_passant_square) {
                    Move move = Move(square, square + delta + 1, board.pieces[square], board.pieces[board.en_passant_square - delta], 4);
                    Board new_board = board.boardAfterMove(move);

                    if (new_board.isSquareSafe(king_pos, true)) {
                        MoveResult move_result = MoveResult(new_board, move);
                        possible_moves.push_back(move_result);
                    }
                }
            }
        }

        return possible_moves;
    }

    void regeneratePossibleMoves() {
        possible_moves.clear();
        for (int i = 0; i < 64; i++) {
            vector<MoveResult> move_results = possibleMovesFromSquare(i);
            for (MoveResult move_result : move_results) {
                int key = encodeCoordinates(move_result.move.from, move_result.move.to);
                possible_moves.emplace(key, move_result);
            }
        }
    }
    
    // return false if move is illegal. return json of move result if move is legal, else return empty string
    json makeMove(int from, int to) { 
        int key = encodeCoordinates(from, to);

        auto iterator = possible_moves.find(key);
        if (iterator == possible_moves.end()) return "";

        MoveResult move_result = iterator->second;
        board = move_result.board;
        regeneratePossibleMoves();
        
        return move_result.getResultJSON();
    }
    
    vector<MoveResult> getAllMoves() {
        vector<MoveResult> move_results;
        for (auto iterator = possible_moves.begin(); iterator != possible_moves.end(); iterator++) {
            move_results.push_back(iterator->second);
        }
        return move_results;
    }

    const Board& getBoard() const {
        return board;
    }
};