#include <iostream>
#include <vector>
#include <unordered_map>
#include "json.hpp"
#include "httplib.h"

using json = nlohmann::json;
using namespace httplib;
using namespace std;

// --------------------- CONSTANTS ---------------------

/* piece convention is described below, changing it may result in some problems */

#define BLACK_PAWN 0
#define BLACK_KNIGHT 1
#define BLACK_BISHOP 2
#define BLACK_ROOK 3
#define BLACK_QUEEN 4
#define BLACK_KING 5

#define WHITE_PAWN 6
#define WHITE_KNIGHT 7
#define WHITE_BISHOP 8
#define WHITE_ROOK 9
#define WHITE_QUEEN 10
#define WHITE_KING 11

#define EMPTY 12

const char STARTING_BOARD[64] = {
    'r','n','b','q','k','b','n','r',
    'p','p','p','p','p','p','p','p',
    '-','-','-','-','-','-','-','-',
    '-','-','-','-','-','-','-','-',
    '-','-','-','-','-','-','-','-',
    '-','-','-','-','-','-','-','-',
    'P','P','P','P','P','P','P','P',
    'R','N','B','Q','K','B','N','R'
};

// --------------------- UTILITY FUNCTIONS  ---------------------

// translate piece character to piece number based on aforementioned convention
int translatePieceToNumber(char c) {
    // black pieces
    if (c == 'p') return BLACK_PAWN;
    if (c == 'n') return BLACK_KNIGHT;
    if (c == 'b') return BLACK_BISHOP;
    if (c == 'r') return BLACK_ROOK;
    if (c == 'q') return BLACK_QUEEN;
    if (c == 'k') return BLACK_KING;

    // white pieces
    if (c == 'P') return WHITE_PAWN;
    if (c == 'N') return WHITE_KNIGHT;
    if (c == 'B') return WHITE_BISHOP;
    if (c == 'R') return WHITE_ROOK;
    if (c == 'Q') return WHITE_QUEEN;
    if (c == 'K') return WHITE_KING;
    
    // empty space
    return EMPTY;
}

// translate piece number to piece character based on aforementioned convention
string translateNumberToPiece(int i) {
    if (i == BLACK_PAWN) return "p";
    if (i == BLACK_KNIGHT) return "n";
    if (i == BLACK_BISHOP) return "b";
    if (i == BLACK_ROOK) return "r";
    if (i == BLACK_QUEEN) return "q";
    if (i == BLACK_KING) return "k";

    if (i == WHITE_PAWN) return "P";
    if (i == WHITE_KNIGHT) return "N";
    if (i == WHITE_BISHOP) return "B";
    if (i == WHITE_ROOK) return "R";
    if (i == WHITE_QUEEN) return "Q";
    if (i == WHITE_KING) return "K";

    return "-";
}

// get bitboard mask for a given square
uint64_t getCellmask(int square) {
    assert(square >= 0);
    assert(square < 64);
    uint64_t bit = 1;
    return bit << square;
}

// get bitboard mask for a given square, but with x and y coordinates instead
uint64_t getCellmask(int x, int y) {
    uint64_t bit = 1;
    return bit << (x + y * 8);
}

// packs (from, to) pairs into a single integer
int encodeCoordinates(int from, int to) {
    return (from * 64 + to);
}

// check if given piece belongs to white
bool isWhite(int i) {
    return i >= WHITE_PAWN && i <= WHITE_KING;
}

// check if given piece belongs to black
bool isBlack(int i) {
    return i >= BLACK_PAWN && i <= BLACK_KING;
}

// check if given piece corresponds to an empty space
bool isEmpty(int i) {
    return i == EMPTY;
}

// print bitboard
void printBitboard(uint64_t bitboard) {
    for (int j = 0; j < 8; j++) {
        for (int i = 0; i < 8; i++) {
            if (bitboard & getCellmask(i, j)) {
                cout << "1 ";
            } else {
                cout << "0 ";
            }
        }
        cout << endl;
    }    
}

// --------------------- MOVE MASK GENERATORS ---------------------

// return pawn move mask (pseudo-legal, ignores check detection)
uint64_t pawnMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask, uint64_t not_moved_mask, bool is_white) {
    int x = from % 8;
    int y = from / 8;

    uint64_t occupied = enemy_mask | friendly_mask;
    int delta = is_white ? -1 : 1;

    uint64_t move_mask = 0;

    if ((y + delta < 8 && y + delta >= 0) && !(occupied & getCellmask(x, y + delta))) { // no piece in front
        move_mask |= getCellmask(x, y + delta);
    }

    if (y + delta >= 0 && y + delta < 8) {
        if (x > 0 && (enemy_mask & getCellmask(x - 1, y + delta))) { // attack left
            move_mask |= getCellmask(x - 1, y + delta);
        }
        if (x < 7 && (enemy_mask & getCellmask(x + 1, y + delta))) { // attack right
            move_mask |= getCellmask(x + 1, y + delta);
        }
    }

    return move_mask;
}

// return knight move mask (pseudo-legal, ignores check detection)
uint64_t knightMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask) {
    uint64_t move_mask = 0;

    // all L moves
    int moves[8][2] = {
        {-1, -2}, {1, -2},
        {-2, -1}, {2, -1},
        {-2, 1}, {2, 1},
        {-1, 2}, {1, 2}
    };

    int curr_x = from % 8;
    int curr_y = from / 8;

    for (int i = 0; i < 8; i++) {
        int x = curr_x + moves[i][0];
        int y = curr_y + moves[i][1];

        if (x >= 0 && x < 8 && y >= 0 && y < 8) {
            uint64_t cell_mask = getCellmask(x, y);

            if (!(friendly_mask & cell_mask)) {
                move_mask |= cell_mask;
            }
        }
    }

    return move_mask;
}

// return bishop move mask (pseudo-legal, ignores check detection)
uint64_t bishopMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask) {
    uint64_t move_mask = 0;

    int curr_x = from % 8;
    int curr_y = from / 8;

    // all diagonal directions
    int directions[4][2] = {
        {1, -1},
        {-1, -1},
        {1, 1},
        {-1, 1}
    };

    for (int d = 0; d < 4; d++) {
        int dx = directions[d][0];
        int dy = directions[d][1];

        int x = curr_x + dx;
        int y = curr_y + dy;

        while (x >= 0 && x < 8 && y >= 0 && y < 8) {
            uint64_t cell_mask = getCellmask(x, y);

            if (friendly_mask & cell_mask) {
                break; // blocked by own piece
            }

            move_mask |= cell_mask;

            if (enemy_mask & cell_mask) {
                break; // capture and stop
            }

            x += dx;
            y += dy;
        }
    }

    return move_mask;
}

// return rook move mask (pseudo-legal, ignores check detection)
uint64_t rookMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask) {
    uint64_t move_mask = 0;

    int curr_x = from % 8;
    int curr_y = from / 8;

    // all straight directions
    int directions[4][2] = {
        {0, -1},
        {0, 1},
        {-1, 0},
        {1, 0}
    };

    for (int d = 0; d < 4; d++) {
        int dx = directions[d][0];
        int dy = directions[d][1];

        int x = curr_x + dx;
        int y = curr_y + dy;

        while (x >= 0 && x < 8 && y >= 0 && y < 8) {
            uint64_t cell_mask = getCellmask(x, y);

            if (friendly_mask & cell_mask) {
                break;  // blocked by own piece
            }

            move_mask |= cell_mask;

            if (enemy_mask & cell_mask) {
                break;  // capture and stop
            }

            x += dx;
            y += dy;
        }
    }

    return move_mask;
}

// return queen move mask (pseudo-legal, ignores check detection)
uint64_t queenMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask) {
    uint64_t move_mask = 0;

    move_mask |= bishopMoveMask(from, friendly_mask, enemy_mask);
    move_mask |= rookMoveMask(from, friendly_mask, enemy_mask);

    return move_mask;
}

// return king move mask (pseudo-legal, ignores check detection)
uint64_t kingMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask) {
    uint64_t move_mask = 0;

    int curr_x = from % 8;
    int curr_y = from / 8;

    // all 8 directions
    int moves[8][2] = {
        {-1, -1}, {-1, 0}, {-1, 1},
        {0, -1}, {0, 1},
        {1, -1}, {1, 0}, {1, 1}
    };

    for (int i = 0; i < 8; i++) {
        int x = curr_x + moves[i][0];
        int y = curr_y + moves[i][1];

        if (x >= 0 && x < 8 && y >= 0 && y < 8) {
            uint64_t cell_mask = getCellmask(x, y);

            if (!(friendly_mask & cell_mask)) {
                move_mask |= cell_mask;
            }
        }
    }

    return move_mask;
}

// --------------------- CLASSES AND STRUCTS ---------------------

// the move struct contains all details of a move being made on a given board, though it does not contain the board itself
struct Move {
public:
    int from;
    int to;
    int moving_piece;
    int captured_piece;
    int move_type;

    Move(int from, int to, int moving_piece, int captured_piece, int move_type) {
        this->from = from;
        this->to = to;
        this->moving_piece = moving_piece;
        this->captured_piece = captured_piece;
        this->move_type = move_type; 
        /*
         0 = normal move
         1 = kingside castling, 2 = queenside castling
         3 = pawn initial jump, 4 = en passant
        */
    }
};

// the board struct contains all the information about the current position
struct Board {
public:
    int pieces[64];
    uint64_t bitboards[12]; // bitboards indexed from 0 to 11, using convention specified at top

    uint64_t black_bitboard;
    uint64_t white_bitboard;
    uint64_t not_moved_bitboard;

    bool is_white_turn;
    int white_king_pos;
    int black_king_pos;

    int en_passant_square; // if not -1, this square is vulnerable for en passant for 1 ply

    // default constructor
    Board(const char raw_starting_board[64]) {
        // white goes first
        is_white_turn = true;

        // initializing bitboards
        for (int i = 0; i < 12; i++) bitboards[i] = 0;
        black_bitboard = 0;
        white_bitboard = 0;
        not_moved_bitboard = 0;

        for (int i = 0; i < 64; i++) {
            pieces[i] = translatePieceToNumber(raw_starting_board[i]); 

            // set piece bitboard
            if (pieces[i] != EMPTY) bitboards[pieces[i]] |= getCellmask(i);

            // black and white bitboards
            if (isBlack(pieces[i])) {
                black_bitboard |= getCellmask(i);
            }
            else if (isWhite(pieces[i])) { 
                white_bitboard |= getCellmask(i); 
            }

            // at start piece has not moved
            not_moved_bitboard |= getCellmask(i);
        }

        // initialize king positions
        for (int i = 0; i < 64; i++) {
            if (pieces[i] == WHITE_KING) white_king_pos = i;
            if (pieces[i] == BLACK_KING) black_king_pos = i;
        }

        en_passant_square = -1;
    }

    // specialized constructor to directly set values
    Board(int pieces[64], uint64_t bitboards[12], uint64_t black_bitboard, uint64_t white_bitboard, uint64_t not_moved_bitboard,
        bool is_white_turn, int white_king_pos, int black_king_pos, int en_passant_square) {

        for (int i = 0; i < 64; i++) this->pieces[i] = pieces[i];
        for (int i = 0; i < 12; i++) this->bitboards[i] = bitboards[i];

        this->black_bitboard = black_bitboard;
        this->white_bitboard = white_bitboard;
        this->not_moved_bitboard = not_moved_bitboard;

        this->is_white_turn = is_white_turn;
        this->white_king_pos = white_king_pos;
        this->black_king_pos = black_king_pos;

        this->en_passant_square = en_passant_square;
    }

    // creates a new board derived from this one based on a move (essentially an update in position)
    Board boardAfterMove(Move move) const {
        // normal moves
        if (move.move_type == 0 || move.move_type == 3) {
            // pieces
            int new_pieces[64];
            for (int i = 0; i < 64; i++) new_pieces[i] = pieces[i];
            new_pieces[move.from] = EMPTY;
            new_pieces[move.to] = pieces[move.from];

            int new_white_king_pos;
            int new_black_king_pos;
            for (int i = 0; i < 64; i++) {
                if (new_pieces[i] == WHITE_KING) new_white_king_pos = i;
                if (new_pieces[i] == BLACK_KING) new_black_king_pos = i;
            }

            // bitboards
            int moved_piece = pieces[move.from];
            int killed_piece = pieces[move.to];

            uint64_t new_bitboards[12];
            for (int i = 0; i < 12; i++) new_bitboards[i] = bitboards[i];
            uint64_t new_black_bitboard = black_bitboard;
            uint64_t new_white_bitboard = white_bitboard;
            uint64_t new_not_moved_bitboard = not_moved_bitboard;

            new_bitboards[moved_piece] &= ~getCellmask(move.from);
            new_bitboards[moved_piece] |= getCellmask(move.to);
            if (killed_piece != EMPTY) new_bitboards[killed_piece] &= ~getCellmask(move.to);

            if (isBlack(moved_piece)) {
                new_black_bitboard &= ~getCellmask(move.from);
                new_black_bitboard |= getCellmask(move.to);
            }

            if (isWhite(moved_piece)) {
                new_white_bitboard &= ~getCellmask(move.from);
                new_white_bitboard |= getCellmask(move.to);
            }

            if (isBlack(killed_piece)) {
                new_black_bitboard &= ~getCellmask(move.to);
            }  

            if (isWhite(killed_piece)) {
                new_white_bitboard &= ~getCellmask(move.to);
            }

            new_not_moved_bitboard &= ~getCellmask(move.from);
            new_not_moved_bitboard &= ~getCellmask(move.to);

            int new_en_passant_square;
            if (move.move_type == 3) {
                if (is_white_turn) new_en_passant_square = move.to + 8;
                else new_en_passant_square = move.to - 8;
            }
            else {
                new_en_passant_square = -1;
            }

            return Board(new_pieces, new_bitboards, new_black_bitboard, new_white_bitboard, new_not_moved_bitboard, 
                !is_white_turn, new_white_king_pos, new_black_king_pos, new_en_passant_square);
        }

        // castling
        else if (move.move_type == 1 || move.move_type == 2) {
            int curr_king_square = is_white_turn ? white_king_pos : black_king_pos;
            int target_king_square = move.to;

            int curr_rook_square = (move.move_type == 1) ? curr_king_square + 3 : curr_king_square - 4;
            int target_rook_square = (move.move_type == 1) ? target_king_square - 1 : target_king_square + 1;

            int new_pieces[64];
            for (int i = 0; i < 64; i++) new_pieces[i] = pieces[i];
            new_pieces[curr_king_square] = EMPTY;
            new_pieces[target_king_square] = is_white_turn ? WHITE_KING : BLACK_KING;
            new_pieces[curr_rook_square] = EMPTY;
            new_pieces[target_rook_square] = is_white_turn ? WHITE_ROOK : BLACK_ROOK;

            int new_white_king_pos;
            int new_black_king_pos;
            if (is_white_turn) {
                new_white_king_pos = target_king_square;
                new_black_king_pos = black_king_pos;
            }
            else {
                new_white_king_pos = white_king_pos;
                new_black_king_pos = target_king_square;
            }

            uint64_t new_bitboards[12];
            for (int i = 0; i < 12; i++) new_bitboards[i] = bitboards[i];
            new_bitboards[is_white_turn ? WHITE_KING : BLACK_KING] &= ~getCellmask(curr_king_square);
            new_bitboards[is_white_turn ? WHITE_KING : BLACK_KING] |= getCellmask(target_king_square);
            new_bitboards[is_white_turn ? WHITE_ROOK : BLACK_ROOK] &= ~getCellmask(curr_rook_square);
            new_bitboards[is_white_turn ? WHITE_ROOK : BLACK_ROOK] |= getCellmask(target_rook_square);

            uint64_t new_black_bitboard = black_bitboard;
            uint64_t new_white_bitboard = white_bitboard;

            if (is_white_turn) {
                new_white_bitboard &= ~getCellmask(curr_king_square);
                new_white_bitboard |= getCellmask(target_king_square);
                new_white_bitboard &= ~getCellmask(curr_rook_square);
                new_white_bitboard |= getCellmask(target_rook_square);
            }
            else {
                new_black_bitboard &= ~getCellmask(curr_king_square);
                new_black_bitboard |= getCellmask(target_king_square);
                new_black_bitboard &= ~getCellmask(curr_rook_square);
                new_black_bitboard |= getCellmask(target_rook_square);
            }

            uint64_t new_not_moved_bitboard = not_moved_bitboard;
            new_not_moved_bitboard &= ~getCellmask(curr_king_square);
            new_not_moved_bitboard &= ~getCellmask(curr_rook_square);

            int new_en_passant_square = -1;

            return Board(new_pieces, new_bitboards, new_black_bitboard, new_white_bitboard, new_not_moved_bitboard, 
                !is_white_turn, new_white_king_pos, new_black_king_pos, new_en_passant_square);
        }

        // en passant

        else if (move.move_type == 4) {
            int killed_pawn_square = move.to + (is_white_turn ? 8 : -8);

            int new_pieces[64];
            for (int i = 0; i < 64; i++) new_pieces[i] = pieces[i];
            new_pieces[killed_pawn_square] = EMPTY;
            new_pieces[move.to] = is_white_turn ? WHITE_PAWN : BLACK_PAWN;
            new_pieces[move.from] = EMPTY;

            uint64_t new_bitboards[12];
            for (int i = 0; i < 12; i++) new_bitboards[i] = bitboards[i];
            new_bitboards[is_white_turn ? WHITE_PAWN : BLACK_PAWN] &= ~getCellmask(move.from);
            new_bitboards[is_white_turn ? WHITE_PAWN : BLACK_PAWN] |= getCellmask(move.to);
            new_bitboards[is_white_turn ? BLACK_PAWN : WHITE_PAWN] &= ~getCellmask(killed_pawn_square);

            uint64_t new_black_bitboard = black_bitboard;
            uint64_t new_white_bitboard = white_bitboard;
            if (is_white_turn) {
                new_white_bitboard &= ~getCellmask(move.from);
                new_white_bitboard |= getCellmask(move.to);
                new_black_bitboard &= ~getCellmask(killed_pawn_square);
            }
            else {
                new_black_bitboard &= ~getCellmask(move.from);
                new_black_bitboard |= getCellmask(move.to);
                new_white_bitboard &= ~getCellmask(killed_pawn_square);
            }

            uint64_t new_not_moved_bitboard = not_moved_bitboard;
            new_not_moved_bitboard &= ~getCellmask(move.from);
            new_not_moved_bitboard &= ~getCellmask(killed_pawn_square);

            int new_white_king_pos = white_king_pos;
            int new_black_king_pos = black_king_pos;
            int new_en_passant_square = -1;

            return Board(new_pieces, new_bitboards, new_black_bitboard, new_white_bitboard, new_not_moved_bitboard, 
                !is_white_turn, new_white_king_pos, new_black_king_pos, new_en_passant_square);
        }

        // to be added later
        else { 
            return Board(STARTING_BOARD);
        }
    }

    // check if a given square is under enemy attack (enemy with respect to OUR turn)
    bool isSquareSafe (int square, bool invert_turn = false) const {
        bool turn = invert_turn ? !is_white_turn : is_white_turn;

        uint64_t friendly_mask = turn ? white_bitboard : black_bitboard;
        uint64_t enemy_mask = turn ? black_bitboard : white_bitboard;

        int enemy_base = turn ? BLACK_PAWN : WHITE_PAWN;

        /* pretend that piece is at square and see if it sees another X piece from the other side.
        if no-> all good.
        if yes-> square be getting attacked by X piece. */

        if (pawnMoveMask(square, friendly_mask, enemy_mask, not_moved_bitboard, turn) & bitboards[enemy_base + 0]) return false;
        if (knightMoveMask(square, friendly_mask, enemy_mask) & bitboards[enemy_base + 1]) return false;
        if (bishopMoveMask(square, friendly_mask, enemy_mask) & bitboards[enemy_base + 2]) return false;
        if (rookMoveMask(square, friendly_mask, enemy_mask) & bitboards[enemy_base + 3]) return false;
        if (queenMoveMask(square, friendly_mask, enemy_mask) & bitboards[enemy_base + 4]) return false;
        if (kingMoveMask(square, friendly_mask, enemy_mask) & bitboards[enemy_base + 5]) return false;

        return true;
    }
};

// this struct stores a board along with a move. it assumes that the given move is valid on said board
struct MoveResult {
public:
    Board board;
    Move move;

    MoveResult(const Board& b, const Move& m) 
        :board(b), move(m) {}

    json getBoardJSON() {
        json message;
        message["pieces"] = json::array();
        for (int i = 0; i < 64; i++) message["pieces"].push_back(translateNumberToPiece(board.pieces[i]));
        int enemy_king_pos = board.is_white_turn ? board.black_king_pos : board.white_king_pos;
        message["is_check"] = !board.isSquareSafe(enemy_king_pos);
        return message;
    }

    json getMoveJSON() {
        json message;
        message["from"] = move.from;
        message["to"] = move.to;
        message["is_capture"] = move.captured_piece != EMPTY;
        message["move_type"] = move.move_type;
        return message;
    }

    json getResultJSON() {
        json message;
        message["board"] = getBoardJSON();
        message["move"] = getMoveJSON();
        return message;
    }

    // move notation method and disambiguation to be added later
};

// the Game class stores the board, valid moves along with future possible boards and is responsible for switching to the next board position
class Game {
private:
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

// --------------------- SERVER HOSTING AND CLIENT INTERACTION ---------------------

class GameManager {
public:
    Game game;
    Server server;

    GameManager(int port) {
        server.Get("/start", [this](const Request&, Response& res) {prepareStartResponse(res);});
        server.Get("/valid-moves", [this](const Request&, Response& res) {prepareMovesResponse(res);});
        server.Post("/move", [this](const Request& req, Response& res) {makeMoveAndPrepareResponse(res, req);});
        cout << "Server running at http://localhost:" << port << endl;
        server.listen("0.0.0.0", port);
    }

    // initialize the game and send starting board to client
    void prepareStartResponse(Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        json message;
        for (int i = 0; i < 64; i++) {
            message[i] = translateNumberToPiece(game.getBoard().pieces[i]);
        }
        res.set_content(message.dump(), "application/json");
    }

    // provide possible moves
    void prepareMovesResponse(Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");

        vector<MoveResult> move_results = game.getAllMoves();

        json message = json::array();
        for (int i = 0; i < 64; i++) message.push_back(json::array());
        for (MoveResult move_result : move_results) message[move_result.move.from].push_back(move_result.getMoveJSON());

        res.set_content(message.dump(), "application/json");
    }

    // validate move requests and return move result if made. input format: from,to where from and to are both 2 digits
    void makeMoveAndPrepareResponse(Response& res, Request req) {
        res.set_header("Access-Control-Allow-Origin", "*");

        string status;
        json message;

        // message format: from,to where from and to are 2 digit numbers
        if ((req.body.size() != 5 || req.body[2] != ',' || !isdigit(req.body[0]) || !isdigit(req.body[1]) || !isdigit(req.body[3]) || !isdigit(req.body[4]))) {
            status = "ERROR"; // format is incorrect. return error
        }
        
        else {
            int from = stoi(req.body.substr(0, 2));
            int to = stoi(req.body.substr(3, 2));

            if (from < 0 || from > 63 || to < 0 || to > 63) {
                status = "ERROR"; // coordinates are out of bounds. return error
            }

            else {
                json move_result_data = game.makeMove(from, to); // returns false if move is illegal
                if (move_result_data == "") status = "ILLEGAL";
                else {
                    status = "SUCCESS";
                    message["move_result_data"] = move_result_data.dump();
                }
            }
        }

        message["status"] = status;
        if (status != "SUCCESS") message["move_result_data"] = "";
        res.set_content(message.dump(), "application/json");
    };
};

int main() {
    GameManager game_manager(8080);
    return 0;
}