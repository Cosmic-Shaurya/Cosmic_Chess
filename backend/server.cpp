#include <iostream>
#include "httplib.h"

using namespace httplib;
using namespace std;

// --------------------- CONSTANTS ---------------------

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

/* piece convention is described below 
   ensure that EMPTY = 7, black pieces are below and 7 and white pieces are above 7 (always) */
const int BLACK_PAWN = 0;
const int BLACK_KNIGHT = 1;
const int BLACK_BISHOP = 2;
const int BLACK_ROOK = 3;
const int BLACK_QUEEN = 4;
const int BLACK_KING = 5;
const int BLACK = 6;

const int EMPTY = 7;

const int WHITE_PAWN = 8;
const int WHITE_KNIGHT = 9;
const int WHITE_BISHOP = 10;
const int WHITE_ROOK = 11;
const int WHITE_QUEEN = 12;
const int WHITE_KING = 13;
const int WHITE = 14;

const int ALL_PIECES = 15;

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

uint64_t getCellmask(int square) {
    uint64_t bit = 1;
    return bit << square;
}

uint64_t getCellmask(int x, int y) {
    uint64_t bit = 1;
    return bit << (x + y * 8);
}

// convert square from chess notation to integer (0 - 63)
int stringToIndex(string s) {
    int file = s[0] - 'a'; // a -> 0 b -> 1 ...
    int rank = s[1] - '1'; // 1 -> 0 2 ->1 ...
    return (7 - rank) * 8 + file;
}

// convert bitboard to string for readability
string bitboardToString(uint64_t bitboard) {
    string s = "";
    for (int i = 0; i < 64; i++) {
        if (bitboard & getCellmask(i)) s += "1";
        else s += "0";
    }
    return s;
}

// check if given piece belongs to white
bool isWhite(int i) {
    return i >= 8;
}

// check if given piece belongs to black
bool isBlack(int i) {
    return i <= 6;
}

// check if given piece corresponds to an empty space
bool isEmpty(int i) {
    return i == EMPTY;
}

// ----------- BOARD STRUCT AND DEBUGGING FUNCTIONS ----------

// the board struct contains all the information about the current position
struct Board {
public:
    uint8_t pieces[64];
    uint64_t bitboards[16];

    Board(uint8_t raw_piece_board[64]) { //public general constructor
        uint8_t pieces[64];
        uint64_t bitboards[16];

        // initializing bitboards
        for (int i = 0; i < 16; i++)
            bitboards[i] = 0;
        
        for (int i = 0; i < 64; i++) {
            pieces[i] = raw_piece_board[i];

            // set piece bitboard
            bitboards[pieces[i]] |= getCellmask(i);

            if (isBlack(pieces[i])) { // dark pieces
                bitboards[BLACK]  |= getCellmask(i); // black occupancy
                bitboards[ALL_PIECES] |= getCellmask(i); // all pieces
            }
            else if (isWhite(pieces[i])) { // light pieces
                bitboards[WHITE] |= getCellmask(i); // white occupancy
                bitboards[ALL_PIECES] |= getCellmask(i); // all pieces
            }
        }

        bitboards[EMPTY] = ~(bitboards[ALL_PIECES]);
    }

private:
    //private constructor to directly set pieces and bitboards
    Board(uint8_t pieces[64], uint64_t bitboards[16]) { 
        for (int i = 0; i < 64; i++) this->pieces[i] = pieces[i];
        for (int i = 0; i < 16; i++) this->bitboards[i] = bitboards[i];
    }

    //creates a new board derived from this one based on a move (essentially an update in position)
    Board newBoard(Board& prev_board, int from, int to, bool is_special_move) {
        if (is_special_move) {
            // TO-DO ONCE SPECIAL MOVES HAVE BEEN ADDED (Castling, promotion, en passant)
            return Board(prev_board.pieces, prev_board.bitboards);
        }

        else {
            // pieces
            uint8_t pieces_copy[64];
            for (int i = 0; i < 64; i++) pieces_copy[i] = prev_board.pieces[i];
            pieces_copy[from] = EMPTY;
            pieces_copy[to] = prev_board.pieces[from];

            // bitboards
            int moved_piece = prev_board.pieces[from];
            int killed_piece = prev_board.pieces[to];

            uint64_t bitboards_copy[16];
            for (int i = 0; i < 16; i++) bitboards_copy[i] = prev_board.bitboards[i];

            bitboards_copy[EMPTY] &= ~getCellmask(from);
            bitboards_copy[EMPTY] |= getCellmask(to);

            bitboards_copy[moved_piece] &= ~getCellmask(from);
            bitboards_copy[moved_piece] |= getCellmask(to);
            bitboards_copy[killed_piece] &= ~getCellmask(to);

            if (isWhite(moved_piece)) bitboards_copy[WHITE] |= getCellmask(from);
            if (isBlack(moved_piece)) bitboards_copy[BLACK] |= getCellmask(from);
            if (isWhite(killed_piece)) bitboards_copy[WHITE] &= ~getCellmask(to);
            if (isBlack(killed_piece)) bitboards_copy[BLACK] &= ~getCellmask(to);

            bitboards_copy[ALL_PIECES] |= getCellmask(to);
            bitboards_copy[ALL_PIECES] &= ~getCellmask(from);

            return Board(pieces_copy, bitboards_copy);
        }
    }
};

// the game struct stores the board along with some other information. useful for interaction with UI
struct Game {
public:
    Board board;

    bool square_selected = false;
    int selected_square = -1;
    bool is_white_turn = true;

    uint64_t selected = 0;
    uint64_t valid_moves = 0;
    uint64_t capture_moves = 0;
    uint64_t previous_moves = 0;

    Game() {
        // initializing bitboards
        for (int i = 0; i < 16; i++)
            board.bitboards[i] = 0;

        for (int i = 0; i < 64; i++) {
            board.updateSquare(i, translatePieceToNumber(STARTING_BOARD[i]));

            // set piece bitboard
            board.bitboards[board.getPiece(i)] |= getCellmask(i);

            if (isBlack(board.getPiece(i))) { // dark pieces
                board.bitboards[BLACK]  |= getCellmask(i); // black occupancy
                board.bitboards[ALL_PIECES] |= getCellmask(i); // all pieces
            }
            else if (isWhite(board.getPiece(i))) { // light pieces
                board.bitboards[WHITE] |= getCellmask(i); // white occupancy
                board.bitboards[ALL_PIECES] |= getCellmask(i); // all pieces
            }
        }

        board.bitboards[EMPTY] = ~(board.bitboards[ALL_PIECES]);
    }
};

// ----------- BOARD UPDATE FUNCTIONS ----------

// removes a piece from the board
void killPiece(Game& game, int square) {
    int piece = game.board.getPiece(square);
    game.board.updateSquare(square, EMPTY);
    game.board.bitboards[piece] &= ~getCellmask(square);
    game.board.bitboards[ALL_PIECES] &= ~getCellmask(square);
    if (isWhite(piece)) game.board.bitboards[WHITE] &= ~getCellmask(square);
    if (isBlack(piece)) game.board.bitboards[BLACK] &= ~getCellmask(square);
    game.board.bitboards[EMPTY] |= getCellmask(square);
}

// changes the board for a move from position 1 to position 2. It does NOT check if the move is valid
void updateBoard(Game& game, int from, int to) {
    int piece = game.board.getPiece(from);

    int target_piece = game.board.getPiece(to);
    if (!isEmpty(target_piece)) {
        killPiece(game, to);
    }

    // updating all white, all black, and all piece bitboards
    if (isWhite(piece)) {
        game.board.bitboards[WHITE] &= ~getCellmask(from);
        game.board.bitboards[WHITE] |= getCellmask(to);

        game.board.bitboards[ALL_PIECES] &= ~getCellmask(from);
        game.board.bitboards[ALL_PIECES] |= getCellmask(to);
    }
    else if (isBlack(piece)) {
        game.board.bitboards[BLACK] &= ~getCellmask(from);
        game.board.bitboards[BLACK] |= getCellmask(to);

        game.board.bitboards[ALL_PIECES] &= ~getCellmask(from);
        game.board.bitboards[ALL_PIECES] |= getCellmask(to);
    }

    // updating the piece bitboard
    game.board.bitboards[piece] &= ~getCellmask(from);
    game.board.bitboards[piece] |= getCellmask(to);

    // updating the empty bitboard
    game.board.bitboards[EMPTY] |= getCellmask(to);
    game.board.bitboards[EMPTY] &= ~getCellmask(from);

    // updating the normal board
    game.board.updateSquare(to, game.board.getPiece(from));
    game.board.updateSquare(from, EMPTY);
}

// forcefully inserts a given piece at a given square. useful for making temporary updates
void forceBoardPush(Game& game, int piece, int to) {
    int removed_piece = game.board.getPiece(to);
    if (piece == removed_piece) return;

    game.board.updateSquare(to, piece);

    if (removed_piece == EMPTY) {
        game.board.bitboards[EMPTY] &= ~getCellmask(to);
    }
    else {
        game.board.bitboards[removed_piece] &= ~getCellmask(to);
        game.board.bitboards[ALL_PIECES] &= ~getCellmask(to);
        if (isWhite(removed_piece)) game.board.bitboards[WHITE] &= ~getCellmask(to);
        if (isBlack(removed_piece)) game.board.bitboards[BLACK] &= ~getCellmask(to);
    }

    if (piece == EMPTY) {
        game.board.bitboards[EMPTY] |= getCellmask(to);
    }
    else {
        game.board.bitboards[piece] |= getCellmask(to);
        game.board.bitboards[ALL_PIECES] |= getCellmask(to);
        if (isWhite(piece)) game.board.bitboards[WHITE] |= getCellmask(to);
        if (isBlack(piece)) game.board.bitboards[BLACK] |= getCellmask(to);
    }
}

// ----------- LEGAL MOVE CHECKING FUNCTIONS ----------

// given an array of candidate move displacements, eliminate all those outside bounds. is_blocking is for sliding pieces
uint64_t movesWithinBounds(Game& game, int change[][2], int move_count, int curr_cell, bool is_white, bool is_blocking = false) {
    uint64_t moves = 0;
    int curr_x = curr_cell % 8;
    int curr_y = curr_cell / 8;

    int enemy_color = is_white ? BLACK : WHITE;
    int same_color = is_white ? WHITE : BLACK;

    for (int i = 0; i < move_count; i++) {
        int x = change[i][0] + curr_x;
        int y = change[i][1] + curr_y;

        if (x >= 0 && x < 8 && y >= 0 && y < 8) {
            uint64_t cell_mask = getCellmask(x, y);

            if (is_blocking) {
                if (game.board.bitboards[ALL_PIECES] & cell_mask) {
                    if (game.board.bitboards[enemy_color] & cell_mask) {
                        moves |= cell_mask;
                    }
                    break;
                }
            }
            
            if (!(game.board.bitboards[same_color] & cell_mask)) {
                moves |= cell_mask; 
            }
        }
    }

    return moves;
}

// return valid pawn moves bitboard, does not account for check detection
uint64_t validPawnMoves(Game& game, int from, bool is_white) {
    // because of the relatively complex ruleset of pawns, we will not be using the movesWithinBounds function
    int x = from % 8;
    int y = from / 8;

    int delta = is_white ? -1 : 1;
    int enemy_color = is_white ? BLACK : WHITE;
    int not_moved_y = is_white ? 6 : 1;

    uint64_t valid_moves = 0;

    if (!(game.board.bitboards[ALL_PIECES] & getCellmask(x, y + delta))) { // no piece in front
        valid_moves |= getCellmask(x, y + delta);
        if (y == not_moved_y && !(game.board.bitboards[ALL_PIECES] & getCellmask(x, y + 2 * delta))) { // 2 space jump, only allowed on first move
            valid_moves |= getCellmask(x, y + 2 * delta);
        }
    }

    if (x > 0 && (game.board.bitboards[enemy_color] & getCellmask(x - 1, y + delta))) { // attack left
        valid_moves |= getCellmask(x - 1, y + delta);
    }
    if (x < 7 && (game.board.bitboards[enemy_color] & getCellmask(x + 1, y + delta))) { // attack right
        valid_moves |= getCellmask(x + 1, y + delta);
    }

    return valid_moves;
}

// return valid knight moves bitboard, does not account for check detection
uint64_t validKnightMoves(Game& game, int from, bool is_white) {
    int moves[8][2] = {{-1, -2}, {1, -2}, {-2, -1}, {2, -1}, {-2, 1}, {2, 1}, {-1, 2}, {1, 2}};
    uint64_t valid_moves = movesWithinBounds(game, moves, 8, from, is_white);
    return valid_moves;
}

// return valid bishop moves bitboard, does not account for check detection
uint64_t validBishopMoves(Game& game, int from, bool is_white) {
    int up_right_moves[7][2] = {{1, -1}, {2, -2}, {3, -3}, {4, -4}, {5, -5}, {6, -6}, {7, -7}};
    int up_left_moves[7][2] = {{-1, -1}, {-2, -2}, {-3, -3}, {-4, -4}, {-5, -5}, {-6, -6}, {-7, -7}};
    int down_right_moves[7][2] = {{1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6}, {7, 7}};
    int down_left_moves[7][2] = {{-1, 1}, {-2, 2}, {-3, 3}, {-4, 4}, {-5, 5}, {-6, 6}, {-7, 7}};

    uint64_t valid_moves = 0;
    valid_moves |= movesWithinBounds(game, up_right_moves, 7, from, is_white, true);
    valid_moves |= movesWithinBounds(game, up_left_moves, 7, from, is_white, true);
    valid_moves |= movesWithinBounds(game, down_right_moves, 7, from, is_white, true);
    valid_moves |= movesWithinBounds(game, down_left_moves, 7, from, is_white, true);

    return valid_moves;
}

// return valid rook moves bitboard, does not account for check detection
uint64_t validRookMoves(Game& game, int from, bool is_white) {
    int up_moves[7][2] = {{0, -1}, {0, -2}, {0, -3}, {0, -4}, {0, -5}, {0, -6}, {0, -7}};
    int down_moves[7][2] = {{0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {0, 7}};
    int left_moves[7][2] = {{-1, 0}, {-2, 0}, {-3, 0}, {-4, 0}, {-5, 0}, {-6, 0}, {-7, 0}};
    int right_moves[7][2] = {{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}};

    uint64_t valid_moves = 0;
    valid_moves |= movesWithinBounds(game, up_moves, 7, from, is_white, true);
    valid_moves |= movesWithinBounds(game, down_moves, 7, from, is_white, true);
    valid_moves |= movesWithinBounds(game, left_moves, 7, from, is_white, true);
    valid_moves |= movesWithinBounds(game, right_moves, 7, from, is_white, true);

    return valid_moves;
}

// return valid queen moves bitboard, does not account for check detection
uint64_t validQueenMoves(Game& game, int from, bool is_white) {
    uint64_t diagonal_moves = validBishopMoves(game, from, is_white);
    uint64_t straight_moves = validRookMoves(game, from, is_white);
    uint64_t valid_moves = diagonal_moves | straight_moves;
    return valid_moves;
}

// return valid king moves bitboard, does not account for check detection
uint64_t validKingMoves(Game& game, int from, bool is_white) {
    int moves[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
    uint64_t valid_moves = movesWithinBounds(game, moves, 8, from, is_white);
    return valid_moves;
}

// checks whether a single move puts the king in danger or not, with updated board from kingSafeMoves function
uint64_t kingSafeMove(Game& game, int king_square, bool is_white) {
    int enemy_base = is_white ? BLACK_PAWN : WHITE_PAWN;

    if (validPawnMoves(game, king_square, is_white) & game.board.bitboards[enemy_base]) return false; 
    #warning "This line will likely fail once en passant is added"

    if (validKnightMoves(game, king_square, is_white) & game.board.bitboards[enemy_base + 1]) return false;
    if (validBishopMoves(game, king_square, is_white) & game.board.bitboards[enemy_base + 2]) return false;
    if (validRookMoves(game, king_square, is_white) & game.board.bitboards[enemy_base + 3]) return false;
    if (validQueenMoves(game, king_square, is_white) & game.board.bitboards[enemy_base + 4]) return false;
    if (validKingMoves(game, king_square, is_white) & game.board.bitboards[enemy_base + 5]) return false;

    return true;
}

// given a bitmask of valid moves, removes those that put the king in danger.
// note that the board is temporarily updated, and reverted to its original state if move is invalid
uint64_t kingSafeMoves(Game& game, int from, uint64_t valid_moves, bool is_white) {
    int enemy_color = is_white ? BLACK : WHITE;
    int same_color = is_white ? WHITE : BLACK;

    int from_piece = game.board.getPiece(from);

    int curr_king_square = 0;
    while (!(game.board.bitboards[same_color-1] & getCellmask(curr_king_square))) curr_king_square ++;
    int new_king_square;

    for (int move_idx = 0; move_idx < 64; move_idx++) {
        if (valid_moves & getCellmask(move_idx)) {
            int target_piece = game.board.getPiece(move_idx);

            forceBoardPush(game, from_piece, move_idx);
            forceBoardPush(game, EMPTY, from);

            if (from_piece == BLACK_KING || from_piece == WHITE_KING) new_king_square = move_idx;
            else new_king_square = curr_king_square;

            if (!(kingSafeMove(game, new_king_square, is_white))) {
                valid_moves &= ~getCellmask(move_idx);
            }   

            forceBoardPush(game, target_piece, move_idx);
            forceBoardPush(game, from_piece, from);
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
        const uint8_t* piece_array = game.board.getPiecesArray();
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