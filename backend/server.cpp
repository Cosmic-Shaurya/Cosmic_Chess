#include <iostream>

#include "httplib.h"

using namespace httplib;
using namespace std;

constexpr char STARTING_BOARD[64] = {
    'r','n','b','q','k','b','n','r',
    'p','p','p','p','p','p','p','p',
    '-','-','-','-','-','-','-','-',
    '-','-','-','-','-','-','-','-',
    '-','-','-','-','-','-','-','-',
    '-','-','-','-','-','-','-','-',
    'P','P','P','P','P','P','P','P',
    'R','N','B','Q','K','B','N','R'
};
constexpr int ROWS = 8;
constexpr int COLUMNS = 8;
constexpr int BOARD_SIZE = 64;

constexpr uint64_t bit = 1;

/*
piece convention:
    0-5: dark pieces (order -> pawn, knight, bishop, rook, queen, king)
    6: all dark pieces

    7: empty space

    8-13: light pieces (order -> pawn, knight, bishop, rook, queen, king)
    14: all light pieces

    15: all pieces
*/

// translate piece character to piece number based on aforementioned convention
int translatePieceToNumber(char c) {
    // black pieces
    if (c == 'p') return 0;
    if (c == 'n') return 1;
    if (c == 'b') return 2;
    if (c == 'r') return 3;
    if (c == 'q') return 4;
    if (c == 'k') return 5;

    // white pieces
    if (c == 'P') return 8;
    if (c == 'N') return 9;
    if (c == 'B') return 10;
    if (c == 'R') return 11;
    if (c == 'Q') return 12;
    if (c == 'K') return 13;
    
    // empty space
    return 7;
}

// translate piece number to piece character based on aforementioned convention
char translateNumberToPiece(int i) {
    if (i == 0) return 'p';
    if (i == 1) return 'n';
    if (i == 2) return 'b';
    if (i == 3) return 'r';
    if (i == 4) return 'q';
    if (i == 5) return 'k';
    if (i == 8) return 'P';
    if (i == 9) return 'N';
    if (i == 10) return 'B';
    if (i == 11) return 'R';
    if (i == 12) return 'Q';
    if (i == 13) return 'K';
    return '-';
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
    return (i == 7);
}

// the game struct stores most of the information about the game's current state
struct Game {
public:
    uint8_t board[64];
    uint64_t bitboards[16];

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
            bitboards[i] = 0;

        for (int i = 0; i < ROWS * COLUMNS; i++) {
            board[i] = translatePieceToNumber(STARTING_BOARD[i]);

            // set piece bitboard
            bitboards[board[i]] |= (bit << i);

            if (isBlack(board[i])) { // dark pieces
                bitboards[6]  |= (bit << i); // black occupancy
                bitboards[15] |= (bit << i); // all pieces
            }
            else if (isWhite(board[i])) { // light pieces
                bitboards[14] |= (bit << i); // white occupancy
                bitboards[15] |= (bit << i); // all pieces
            }
        }
    }
};

// changes the board for a move from position 1 to position 2. It does NOT check if the move is valid
void updateBoard(Game& game, int from, int to) {
    int piece = game.board[from];

    // updating all white, all black, and all piece bitboards
    if (isWhite(piece)) {
        game.bitboards[14] &= ~(bit << from);
        game.bitboards[14] |= (bit << to);

        game.bitboards[15] &= ~(bit << from);
        game.bitboards[15] |= (bit << to);
    }
    else if (isBlack(piece)) {
        game.bitboards[6] &= ~(bit << from);
        game.bitboards[6] |= (bit << to);

        game.bitboards[15] &= ~(bit << from);
        game.bitboards[15] |= (bit << to);
    }

    // updating the piece bitboard
    game.bitboards[piece] &= ~(bit << from);
    game.bitboards[piece] |= (bit << to);

    // updating the empty bitboard
    game.bitboards[7] |= (bit << to);
    game.bitboards[7] &= ~(bit << from);

    // updating the normal board
    game.board[to] = game.board[from];
    game.board[from] = 7;
}

// check if suggested move is valid, as per already computed valid moves. note that this is called ONLY after updateValidMoves
bool validMove(Game& game, int to) {
    return (game.valid_moves & (bit << to));
}

// verify if suggested move is valid. if yes, then make said move
void checkAndMakeMove(Game& game, int from, int to) {
    if (!validMove(game, to)) {
        return;
    }

    updateBoard(game, from, to);
    game.is_white_turn = !game.is_white_turn;
    
    game.previous_moves = 0;
    game.previous_moves |= (bit << from);
    game.previous_moves |= (bit << to);
}

// convert bitboard to string for readability
string bitboardToString(uint64_t bitboard) {
    string s = "";
    for (int i = 0; i < BOARD_SIZE; i++) {
        if (bitboard & (bit << i)) s += "1";
        else s += "0";
    }
    return s;
}

// debug function - board state
void printBoard(Game& game) {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLUMNS; j++) {
            cout << translateNumberToPiece(game.board[i * COLUMNS + j]);
        }
        cout << endl;
    }
}

// debug function - highlights
void printHighlights(Game& game) {
    cout << bitboardToString(game.selected) << endl;
    cout << bitboardToString(game.valid_moves) << endl;
    cout << bitboardToString(game.capture_moves) << endl;
    cout << bitboardToString(game.previous_moves) << endl;
}

// debug function
void debugGame(Game& game) {
    static int state_count = 0;
    printBoard(game);
    printHighlights(game);
    cout << "State count: " << state_count << endl;
    state_count ++;
}

// convert square from chess notation to integer (0 - 63)
int stringToIndex(string s) {
    int file = s[0] - 'a'; // a -> 0 b -> 1 ...
    int rank = s[1] - '1'; // 1 -> 0 2 ->1 ...
    return (7 - rank) * 8 + file;
}

// given an array of candidate move displacements, eliminate all those outside bounds
uint64_t movesWithinBounds(int change[][2], int move_count, int curr_cell) {
    uint64_t moves = 0;
    int curr_x = curr_cell % 8;
    int curr_y = curr_cell / 8;

    for (int i = 0; i < move_count; i++) {
        int x = change[i][0] + curr_x;
        int y = change[i][1] + curr_y;
        if (x >= 0 && x < COLUMNS && y >= 0 && y < ROWS) {
            moves |= (bit << (y * COLUMNS + x));
        }
    }

    return moves;
}

// return valid pawn moves bitboard
uint64_t validPawnMoves(Game& game, int from, bool is_white) {
    return 0;
}

// return valid knight moves bitboard
uint64_t validKnightMoves(Game& game, int from, bool is_white) {
    int moves[8][2] = {{-1, -2}, {1, -2}, {-2, -1}, {2, -1}, {-2, 1}, {2, 1}, {-1, 2}, {1, 2}};
    uint64_t valid_moves = movesWithinBounds(moves, 8, from);
    return valid_moves;
}

// return valid bishop moves bitboard
uint64_t validBishopMoves(Game& game, int from, bool is_white) {
    return 0;
}

// return valid rook moves bitboard
uint64_t validRookMoves(Game& game, int from, bool is_white) {
    return 0;
}

// return valid queen moves bitboard
uint64_t validQueenMoves(Game& game, int from, bool is_white) {
    return 0;
}

// return valid king moves bitboard
uint64_t validKingMoves(Game& game, int from, bool is_white) {
    int moves[8][2] = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}};
    uint64_t valid_moves = movesWithinBounds(moves, 8, from);
    return valid_moves;
}

// updates the valid moves bitboard. must be called only after square is selected
void updateValidMoves(Game& game, int to) {
    int from = game.selected_square;
    int piece = game.board[from];

    char p = translateNumberToPiece(piece);
    bool is_white = isWhite(piece);
    uint64_t valid_moves_bitmask;

    if (p == 'p' || p == 'P') valid_moves_bitmask = validPawnMoves(game, from, is_white);
    if (p == 'n' || p == 'N') valid_moves_bitmask = validKnightMoves(game, from, is_white);
    if (p == 'b' || p == 'B') valid_moves_bitmask = validBishopMoves(game, from, is_white);
    if (p == 'r' || p == 'R') valid_moves_bitmask = validRookMoves(game, from, is_white);
    if (p == 'q' || p == 'Q') valid_moves_bitmask = validQueenMoves(game, from, is_white);
    if (p == 'k' || p == 'K') valid_moves_bitmask = validKingMoves(game, from, is_white);

    game.valid_moves = valid_moves_bitmask;
}

// returns true if the square is within the user's control
bool validSelection(Game& game, int square) {
    int piece = game.board[square];
    return ((isWhite(piece) && game.is_white_turn) || (isBlack(piece) && !game.is_white_turn));
}

// responds to clicks on squares from ui. updates valid moves and selected bitboards
void clickSquare(Game&game, string s) {
    int square = stringToIndex(s);

    if (game.square_selected) {
        checkAndMakeMove(game, game.selected_square, square);
        game.valid_moves = 0;

        game.selected = 0;
        game.selected_square = -1;
        game.square_selected = false;
    }

    else if (validSelection(game, square)) {
        game.selected |= (bit << square);
        game.selected_square = square;
        game.square_selected = true;   

        updateValidMoves(game, square);
    }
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

int main() {
    Server server;
    Game game;   

    // provide board state
    server.Get("/board", [&game](const Request&, Response& res) {
        string s;
        for (uint64_t i: game.board) {s += translateNumberToPiece(i);}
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