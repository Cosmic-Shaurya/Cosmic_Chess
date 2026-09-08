#include "game.hpp"

class CLI_Game : public Game {
public:
    void displayBoard() {
        cout << "      a    b    c    d    e    f    g    h" << endl;
        cout << "   ==========================================" << endl;
        for (int i = 0; i < 8; i++) {
            cout << 8 - i << "  || ";
            for (int j = 0; j < 8; j++) {
                cout << translateNumberToPiece(board.pieces[i*8 + j]) << " || ";
            }
            cout << endl << "   ==========================================" << endl;
        }
        cout << endl;
    }

    bool valid_square(string& s) {
        if (s.length() != 2) return false;
        if (s[0] < 'a' || s[0] > 'h') return false;
        if (s[1] < '1' || s[1] > '8') return false;
        return true;
    }

    int notation_to_square(string& s) {
        return (7 - (s[1] - '1')) * 8 + (s[0] - 'a');
    }

    bool inputMove() {
        string from_str, to_str;

        cout << "From: ";
        cin >> from_str;
        if (!valid_square(from_str)) {
            cout << "Invalid square" << endl;
            return false;
        }

        cout << "To: ";
        cin >> to_str;
        if (!valid_square(to_str)) {
            cout << "Invalid square" << endl;
            return false;
        }

        string s = makeMove(notation_to_square(from_str), notation_to_square(to_str)).dump();
        if (s == "\"\"") {
            cout << "Illegal move" << endl;
            return false;
        }

        return true;
    }

    void run() {
        while (true) {
            regeneratePossibleMoves();
            displayBoard();
            inputMove();
            cout << endl;
        }
    }
};

int main() {
    CLI_Game game;
    game.run();
    return 0;
}