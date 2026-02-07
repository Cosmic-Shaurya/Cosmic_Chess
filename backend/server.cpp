#include <iostream>
#include <vector>
#include "httplib.h"

using namespace httplib;
using namespace std;

// --------------------- CONSTANTS ---------------------

/* piece convention is described below 
   ensure that EMPTY = 7, black pieces are below and 7 and white pieces are above 7 (always) */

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

// ----------- UTILITY FUNCTIONS FOR DECODING AND ENCODING DATA ----------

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
char translateNumberToPiece(int i) {
    if (i == BLACK_PAWN) return 'p';
    if (i == BLACK_KNIGHT) return 'n';
    if (i == BLACK_BISHOP) return 'b';
    if (i == BLACK_ROOK) return 'r';
    if (i == BLACK_QUEEN) return 'q';
    if (i == BLACK_KING) return 'k';

    if (i == WHITE_PAWN) return 'P';
    if (i == WHITE_KNIGHT) return 'N';
    if (i == WHITE_BISHOP) return 'B';
    if (i == WHITE_ROOK) return 'R';
    if (i == WHITE_QUEEN) return 'Q';
    if (i == WHITE_KING) return 'K';
    
    return '-';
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

// ----------- MOVE MASK GENERATORS -----------

// return pawn move mask (pseudo-legal, ignores check detection)
uint64_t pawnMoveMask(int from, uint64_t friendly_mask, uint64_t enemy_mask, uint64_t not_moved_mask, bool is_white) {
    int x = from % 8;
    int y = from / 8;

    uint64_t occupied = enemy_mask | friendly_mask;
    int delta = is_white ? -1 : 1;

    uint64_t move_mask = 0;

    if ((y + delta < 8 && y + delta >= 0) 
        && !(occupied & getCellmask(x, y + delta))) { // no piece in front

        move_mask |= getCellmask(x, y + delta);
        
        if ((y + 2 * delta < 8 && y + 2 * delta >= 0) && (not_moved_mask & getCellmask(x, y)) 
        && !(occupied & getCellmask(x, y + 2 * delta))) { // 2 space jump, only allowed if pawn hasnt already moved

            move_mask |= getCellmask(x, y + 2 * delta);
        }
    }

    if (x > 0 && (enemy_mask & getCellmask(x - 1, y + delta))) { // attack left
        move_mask |= getCellmask(x - 1, y + delta);
    }
    if (x < 7 && (enemy_mask & getCellmask(x + 1, y + delta))) { // attack right
        move_mask |= getCellmask(x + 1, y + delta);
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

// return king move mask (pseudo-legal, ignores check detection and castling)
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

// ----------- CLASSES AND STRUCTS ----------

// the move struct contains all details of a move being made on a given board, though it does not contain the board itself
struct Move {
public:
    int from;
    int to;
    int moving_piece;
    int captured_piece;
    int move_type; // 0 = normal move, rest undecided, to be added later...

    Move(int from, int to, int moving_piece, int captured_piece, int move_type) {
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
    int pieces[64];
    uint64_t bitboards[12]; // bitboards indexed from 0 to 11, using convention specified at top

    uint64_t black_bitboard;
    uint64_t white_bitboard;
    uint64_t not_moved_bitboard;

    bool is_white_turn;
    int white_king_pos;
    int black_king_pos;

    // default constructor
    Board() { 
        // white goes first
        is_white_turn = true;

        // initializing bitboards
        for (int i = 0; i < 12; i++) bitboards[i] = 0;
        black_bitboard = 0;
        white_bitboard = 0;
        not_moved_bitboard = 0;
        
        for (int i = 0; i < 64; i++) {
            pieces[i] = translatePieceToNumber(STARTING_BOARD[i]); 

            // set piece bitboard
            bitboards[pieces[i]] |= getCellmask(i);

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
    }

    // specialzied constructor to directly set values
    Board(int pieces[64], uint64_t bitboards[12], uint64_t black_bitboard, uint64_t white_bitboard, uint64_t not_moved_bitboard,
        bool is_white_turn, int white_king_pos, int black_king_pos) {

        for (int i = 0; i < 64; i++) this->pieces[i] = pieces[i];
        for (int i = 0; i < 12; i++) this->bitboards[i] = bitboards[i];

        this->black_bitboard = black_bitboard;
        this->white_bitboard = white_bitboard;
        this->not_moved_bitboard = not_moved_bitboard;

        this->is_white_turn = is_white_turn;
        this->white_king_pos = white_king_pos;
        this->black_king_pos = black_king_pos;
    }

    // creates a new board derived from this one based on a move (essentially an update in position)
    Board boardAfterMove(Board& prev_board, Move move) const {
        if (move.move_type != 0) {
            // TO-DO ONCE SPECIAL MOVES HAVE BEEN ADDED (Castling, promotion, en passant)
            return Board();
        }

        else {
            // pieces
            int new_pieces[64];
            for (int i = 0; i < 64; i++) new_pieces[i] = prev_board.pieces[i];
            new_pieces[move.from] = EMPTY;
            new_pieces[move.to] = prev_board.pieces[move.from];

            int new_white_king_pos;
            int new_black_king_pos;
            for (int i = 0; i < 64; i++) {
                if (new_pieces[i] == WHITE_KING) new_white_king_pos = i;
                if (new_pieces[i] == BLACK_KING) new_black_king_pos = i;
            }

            // bitboards
            int moved_piece = prev_board.pieces[move.from];
            int killed_piece = prev_board.pieces[move.to];

            uint64_t new_bitboards[12];
            for (int i = 0; i < 12; i++) new_bitboards[i] = prev_board.bitboards[i];
            uint64_t new_black_bitboard = prev_board.black_bitboard;
            uint64_t new_white_bitboard = prev_board.white_bitboard;
            uint64_t new_not_moved_bitboard = prev_board.not_moved_bitboard;

            new_bitboards[moved_piece] &= ~getCellmask(move.from);
            new_bitboards[moved_piece] |= getCellmask(move.to);
            new_bitboards[killed_piece] &= ~getCellmask(move.to);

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

            return Board(new_pieces, new_bitboards, new_black_bitboard, new_white_bitboard, new_not_moved_bitboard, 
                !prev_board.is_white_turn, new_white_king_pos, new_black_king_pos);
        }
    }

    bool isKingSafe() {
        uint64_t friendly_mask = is_white_turn ? white_bitboard : black_bitboard;
        uint64_t enemy_mask = is_white_turn ? black_bitboard : white_bitboard;

        int king_square = is_white_turn ? white_king_pos : black_king_pos;
        int enemy_base = is_white_turn ? BLACK_PAWN : WHITE_PAWN;

        /* King pretends to be X piece and see if he sees another X piece from the enemy side.
        if no-> this move is legal.
        if yes-> king must be getting attacked by X piece. this move is not valid. */

        if (pawnMoveMask(king_square, friendly_mask, enemy_mask, not_moved_bitboard, is_white_turn) & bitboards[enemy_base + 0]) return false;
        if (knightMoveMask(king_square, friendly_mask, enemy_mask) & bitboards[enemy_base + 1]) return false;
        if (bishopMoveMask(king_square, friendly_mask, enemy_mask) & bitboards[enemy_base + 2]) return false;
        if (rookMoveMask(king_square, friendly_mask, enemy_mask) & bitboards[enemy_base + 3]) return false;
        if (queenMoveMask(king_square, friendly_mask, enemy_mask) & bitboards[enemy_base + 4]) return false;
        if (kingMoveMask(king_square, friendly_mask, enemy_mask) & bitboards[enemy_base + 5]) return false;

        return true;
    }
};

// this struct stores a board along with a move. it assumes that the given move is valid on said board
struct MoveResult {
public:
    Board board;
    Move move;

    MoveResult(Board board, Move move) {
        this->board = board;
        this->move = move;
    }

    // move notation method and disambiguation to be added later
};

// the Game class stores the board, valid moves along with future possible boards and is responsible for switching to the next board position
class Game {
private:
    Board board;

    bool square_selected = false;
    int selected_square = -1;
    bool is_white_turn = true;

    uint64_t selected = 0;
    uint64_t valid_moves = 0;
    uint64_t capture_moves = 0;
    uint64_t previous_moves = 0;
};

// ----------- LEGAL MOVE FINDING FUNCTIONS ----------

// checks whether a single move puts the king in danger or not, with updated board from kingSafeMoves function
uint64_t kingSafeMove(Board& board, int king_square, bool is_white) {
    int enemy_base = is_white ? BLACK_PAWN : WHITE_PAWN;

    if (validPawnMoves(board, king_square, is_white) & board.bitboards[enemy_base]) return false; 
    if (validKnightMoves(board, king_square, is_white) & board.bitboards[enemy_base + 1]) return false;
    if (validBishopMoves(board, king_square, is_white) & board.bitboards[enemy_base + 2]) return false;
    if (validRookMoves(board, king_square, is_white) & board.bitboards[enemy_base + 3]) return false;
    if (validQueenMoves(board, king_square, is_white) & board.bitboards[enemy_base + 4]) return false;
    if (validKingMoves(board, king_square, is_white) & board.bitboards[enemy_base + 5]) return false;

    return true;
}

// given a bitmask of valid moves, removes those that put the king in danger.
// note that the board is temporarily updated, and reverted to its original state if move is invalid
uint64_t kingSafeMoves(Board& board, int from, uint64_t valid_moves, bool is_white) {
    int enemy_color = is_white ? BLACK : WHITE;
    int same_color = is_white ? WHITE : BLACK;

    int from_piece = board.pieces[from];

    int curr_king_square = 0;
    while (!(board.bitboards[same_color-1] & getCellmask(curr_king_square))) curr_king_square ++;
    int new_king_square;

    for (int move_idx = 0; move_idx < 64; move_idx++) {
        if (valid_moves & getCellmask(move_idx)) {
            int target_piece = board.pieces[move_idx];

            forceBoardPush(board, from_piece, move_idx);
            forceBoardPush(board, EMPTY, from);

            if (from_piece == BLACK_KING || from_piece == WHITE_KING) new_king_square = move_idx;
            else new_king_square = curr_king_square;

            if (!(kingSafeMove(board, new_king_square, is_white))) {
                valid_moves &= ~getCellmask(move_idx);
            }   

            forceBoardPush(board, target_piece, move_idx);
            forceBoardPush(board, from_piece, from);
        }
    }
    
    return valid_moves;
}

// check if suggested move is valid, as per already computed valid moves. note that this is called ONLY after updateValidMoves
bool validMove(Game& game, int to) {
    return (game.valid_moves & getCellmask(to));
}

// ----------- NON-BOARD RELATED GAME UPDATES ----------

// verify if suggested move is valid. if yes, then make said move
void checkAndMakeMove(Game& game, int from, int to) {
    if (!validMove(game, to)) {
        return;
    }

    updateBoard(game, from, to);
    game.is_white_turn = !game.is_white_turn;
    
    game.previous_moves = 0;
    game.previous_moves |= getCellmask(from);
    game.previous_moves |= getCellmask(to);
}

// updates the valid moves bitboard as well as the capture moves bitboard. must be called only after square is selected
void updateValidMoves(Game& game, int to) {
    int from = game.selected_square;
    int piece = game.board.getPiece(from);

    char p = translateNumberToPiece(piece);
    bool is_white = isWhite(piece);
    uint64_t valid_moves_bitmask_without_check_detection;

    if (p == 'p' || p == 'P') valid_moves_bitmask_without_check_detection = validPawnMoves(game, from, is_white);
    if (p == 'n' || p == 'N') valid_moves_bitmask_without_check_detection = validKnightMoves(game, from, is_white);
    if (p == 'b' || p == 'B') valid_moves_bitmask_without_check_detection = validBishopMoves(game, from, is_white);
    if (p == 'r' || p == 'R') valid_moves_bitmask_without_check_detection = validRookMoves(game, from, is_white);
    if (p == 'q' || p == 'Q') valid_moves_bitmask_without_check_detection = validQueenMoves(game, from, is_white);
    if (p == 'k' || p == 'K') valid_moves_bitmask_without_check_detection = validKingMoves(game, from, is_white);

    uint64_t valid_moves_bitmask = kingSafeMoves(game, from, valid_moves_bitmask_without_check_detection, is_white);
    game.valid_moves = valid_moves_bitmask;
    game.capture_moves = valid_moves_bitmask & game.board.bitboards[is_white ? BLACK : WHITE];
}

// ----------- UI-HANDLING FUNCTIONS ----------

// returns true if the square is within the user's control
bool validSelection(Game& game, int square) {
    int piece = game.board.getPiece(square);
    return ((isWhite(piece) && game.is_white_turn) || (isBlack(piece) && !game.is_white_turn));
}

// convert highlight information to string, to be sent to client
string encodeBoardHighlights(Game& game) {
    string message = "";

    message += bitboardToString(game.selected) + "/";
    message += bitboardToString(game.valid_moves) + "/";
    message += bitboardToString(game.capture_moves) + "/";
    message += bitboardToString(game.previous_moves) + "/";

    return message;
}

// responds to clicks on squares from ui. updates valid moves and selected bitboards
void clickSquare(Game&game, string s) {
    int square = stringToIndex(s);

    if (game.square_selected) {
        checkAndMakeMove(game, game.selected_square, square);
        game.valid_moves = 0;
        game.capture_moves = 0;

        game.selected = 0;
        game.selected_square = -1;
        game.square_selected = false;
    }

    else if (validSelection(game, square)) {
        game.selected |= getCellmask(square);
        game.selected_square = square;
        game.square_selected = true;

        updateValidMoves(game, square);
    }
}

// ----------- MAIN FUNCTION; HOSTS A SERVER ----------

int main() {
    Server server;
    Game game;   

    // provide board state
    server.Get("/board", [&game](const Request&, Response& res) {
        string s;
        const int* piece_array = game.board.pieces;
        for (int i = 0; i < 64; i++) {s += translateNumberToPiece(piece_array[i]);}
        res.set_content(s, "text/plain");
        res.set_header("Access-Control-Allow-Origin", "*");
    });

    // provide instructions for highlights
    server.Get("/highlights", [&game](const Request&, Response& res) {
        string message = encodeBoardHighlights(game);
        res.set_content(message, "text/plain");
        res.set_header("Access-Control-Allow-Origin", "*");
    });

    // respond to player click
    server.Post("/click", [&game](const Request& req, Response& res) {
        string square = req.body.substr(0, 2);

        clickSquare(game, square);

        res.set_content("OK", "text/plain");
        res.set_header("Access-Control-Allow-Origin", "*");
    });

    cout << "Server running at http://localhost:8080\n";
    server.listen("0.0.0.0", 8080);
}