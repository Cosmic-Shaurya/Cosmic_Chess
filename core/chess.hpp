#pragma once

#include <iostream>
#include <vector>
#include <unordered_map>
#include <cstdint>

using namespace std;

// --------------------- CONSTANTS ---------------------

/*
 piece convention is described below
black must be 0-5 and white must be 6-11
if you want to change this, change isWhite and isBlack functions as well
*/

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

// convention for move types is described below

#define NORMAL_MOVE 0
#define KINGSIDE_CASTLING 1
#define QUEENSIDE_CASTLING 2
#define PAWN_JUMP 3
#define EN_PASSANT 4
#define PROMOTION 5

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
uint8_t translatePieceToNumber(char c) {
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
string translateNumberToPiece(uint8_t i) {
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
bool isWhite(uint8_t i) {
    return i >= WHITE_PAWN && i <= WHITE_KING;
}

// check if given piece belongs to black
bool isBlack(uint8_t i) {
    return i >= BLACK_PAWN && i <= BLACK_KING;
}

// check if given piece corresponds to an empty space
bool isEmpty(uint8_t i) {
    return i == EMPTY;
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
    uint8_t moving_piece;
    uint8_t captured_piece;
    uint8_t move_type;

    Move(int from, int to, uint8_t moving_piece, uint8_t captured_piece, uint8_t move_type) {
        this->from = from;
        this->to = to;
        this->moving_piece = moving_piece;
        this->captured_piece = captured_piece;
        this->move_type = move_type; 
    }
};

// the board struct contains all the information about the current position
struct Board {
public:
    uint8_t pieces[64];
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
    Board(uint8_t pieces[64], uint64_t bitboards[12], uint64_t black_bitboard, uint64_t white_bitboard, uint64_t not_moved_bitboard,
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
        if (move.move_type == NORMAL_MOVE || move.move_type == PAWN_JUMP) {
            // pieces
            uint8_t new_pieces[64];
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
            uint8_t moved_piece = pieces[move.from];
            uint8_t killed_piece = pieces[move.to];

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
            if (move.move_type == PAWN_JUMP) {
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
        else if (move.move_type == KINGSIDE_CASTLING || move.move_type == QUEENSIDE_CASTLING) {
            int curr_king_square = is_white_turn ? white_king_pos : black_king_pos;
            int target_king_square = move.to;

            int curr_rook_square = (move.move_type == KINGSIDE_CASTLING) ? curr_king_square + 3 : curr_king_square - 4;
            int target_rook_square = (move.move_type == KINGSIDE_CASTLING) ? target_king_square - 1 : target_king_square + 1;

            uint8_t new_pieces[64];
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

        else if (move.move_type == EN_PASSANT) {
            int killed_pawn_square = move.to + (is_white_turn ? 8 : -8);

            uint8_t new_pieces[64];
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
        
        else if (move.move_type == PROMOTION) {
            // to be added later
            return Board(STARTING_BOARD);
        }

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